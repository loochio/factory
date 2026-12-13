// Fill out your copyright notice in the Description page of Project Settings.


#include "FactoryGameState.h"

#include "EngineUtils.h"
#include "Factory.h"
#include "FactoryGrid.h"
#include "FactoryNetSubsystem.h"
#include "Engine/AssetManager.h"
#include "Net/UnrealNetwork.h"

AFactoryGameState::AFactoryGameState()
{
	PrimaryActorTick.bCanEverTick = true;
}

AFactoryGameState& AFactoryGameState::Get(const AActor* Context)
{
	if (ensure(IsValid(Context)))
	{
		//@TODO error on cast check here
		if (AFactoryGameState* State = Context->GetWorld()->GetGameState<AFactoryGameState>())
		{
			return *State;
		}
	}

	ensureMsgf(false, TEXT("Invalid game state. This game state should always exist"));
	AFactoryGameState* State = GetMutableDefault<AFactoryGameState>();
	return *State;
}

//@CLEAN
void AFactoryGameState::BeginPlay()
{
	Super::BeginPlay();
}

void AFactoryGameState::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerMgr = World->GetTimerManager();
		TimerMgr.ClearTimer(LocalSimTickHandle);
		TimerMgr.ClearTimer(ServerProcessHandle);
	}

	Super::EndPlay(EndPlayReason);
}

bool AFactoryGameState::IsReadyForLocalSim() const
{
	return IsValid(Grid);
}


void AFactoryGameState::RegisterGrid(AFactoryGrid* InGrid)
{
	ensure(!IsValid(Grid));
	ensure(IsValid(InGrid));
	Grid = InGrid;

	// Local sim is ready, start Ticking
	ensure(IsReadyForLocalSim());
	ensure(!LocalSimTickHandle.IsValid());
	UWorld* World = GetWorld();
	FTimerManager& TimerMgr = World->GetTimerManager();
	TimerMgr.SetTimer(LocalSimTickHandle, this, &AFactoryGameState::Local_SimTick, TimePerLocalSimTick, true);
}

void AFactoryGameState::Local_SimTick()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Factory::Local_SimTick); 
	
	if (!ensure(IsReadyForLocalSim()))
	{
		return;
	}
	
	//@CLEAN tidy up this comment block
	// 0. Wait for new Server_ConfirmedTime. 
	// 1. Advance Sim to Server_ConfirmedTime
	//		[SERVER] update Server_ConfirmedTime (replicated)
	// 2. Process Action Server confirmed Queue
	//		[SERVER] confirm action processed
	//		[SERVER] Send confirmed action to client
	// 3. repeat step 2 until we have no more Relevant action queues
	// 4. repeat step 1.

	// Step 1. Wait for Server Update
	if (!IsLocalSimUpToDate())
	{
		// Local sim is "locked".
		// ie the "lock" in our lockstep model.
		// During this part, the UI/UX should display some sort of status that we are waiting for the local sim to catchup.
		return;
	}

	ensure(HasAuthority() || Local_SimTime <= Local_ConfirmedServerTime);

	// Step 2. Process Action Server confirmed Queue
	check(IsValid(Grid));
	for (const FSimAction& Action : ConfirmedActionQueue)
	{
		// late action detected, we can't process this anymore
		ensure(Action.Timestamp >= Local_SimTime);
		
		if (Action.Timestamp == Local_SimTime)
		{
			//@TODO local simulation step
			Grid->DoAction(Action);
		}
	}

	// clear actions that have been processed
	for (int32 idx = ConfirmedActionQueue.Num()-1; idx >= 0; --idx)
	{
		const FSimAction& Action = ConfirmedActionQueue[idx];
		if (Action.Timestamp <= Local_SimTime)
		{
			ConfirmedActionQueue.RemoveAt(idx);
		}
	}

	// Step 3. Advance the local simulation to TargetTime
	Local_SimTime++;
	OnLocalSimAdvance.Broadcast(Local_SimTime);

	UFactoryNetSubsystem::Server_ConfirmTime(this, Local_SimTime);
}

void AFactoryGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Factory::GetLifetimeReplicatedProps);
	
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	//@CLEAN
	//DOREPLIFETIME(AFactoryGameState, Server_ConfirmedTime);
}

int32 AFactoryGameState::GetLocalSimTime(AActor* Context)
{
	if (ensure(IsValid(Context)))
	{
		return Get(Context).Local_SimTime;
	}
	return 0;
}

bool AFactoryGameState::IsLocalSimUpToDate()
{
	if (HasAuthority())
	{
		//@TODO need to do some sort of buffer to account for latency
		return true;	
	}
	else
	{
		return Local_SimTime < Local_ConfirmedServerTime;
	}
}

void AFactoryGameState::Local_ConfirmFrame(const AActor* Context, const FSimConfirmedFrame& InFrame)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Factory::Local_ConfirmFrame);
	
	AFactoryGameState& State = Get(Context);
	int32 NewTime = InFrame.Timestamp;
	if (ensure(State.Local_ConfirmedServerTime < NewTime))
	{
		State.Local_ConfirmedServerTime = NewTime;
		for (const FSimAction& Action : InFrame.Actions)
		{
			ensure(Action.Timestamp == NewTime);
			ensure(Action.Timestamp == State.Local_ConfirmedServerTime); // kinda silly and redundant but I want to be thorough
			State.ConfirmedActionQueue.Add(Action);
		}
	}
}
