// Fill out your copyright notice in the Description page of Project Settings.


#include "FactoryGameState.h"

#include "EngineUtils.h"
#include "FactoryGrid.h"
#include "FactoryPlayerController.h"
#include "FactorySettings.h"
#include "Engine/AssetManager.h"
#include "Net/UnrealNetwork.h"

static TAutoConsoleVariable<bool> CVarNetFastForward(
	TEXT("Factory.Net.FastForward"),
	true,
	TEXT("Enables fast forwarding the local sim to catchup to the latest confirmed server time (0/1)."),
	ECVF_Cheat);

AFactoryGameState::AFactoryGameState()
{
	PrimaryActorTick.bCanEverTick = true;
}

AFactoryGameState& AFactoryGameState::Get(const AActor* Context)
{
	if (ensure(IsValid(Context)))
	{
		if (AFactoryGameState* State = Context->GetWorld()->GetGameState<AFactoryGameState>())
		{
			return *State;
		}
	}

	//@TODO hitting this on startup for Client2
	ensureMsgf(false, TEXT("Invalid game state. This game state should always exist"));
	AFactoryGameState* State = GetMutableDefault<AFactoryGameState>();
	return *State;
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

void AFactoryGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Factory::GetLifetimeReplicatedProps);
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	//@TODO example macro for flagging properties we want to replcate
	//DOREPLIFETIME(AFactoryGameState, Server_ConfirmedTime);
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
	
	const UFactorySettings* Settings = GetDefault<UFactorySettings>();
	check(Settings);
	const float TickRateSetting = Settings->LocalSimTickPerSec;
	const float TimerRate = FMath::IsNearlyZero(TickRateSetting) ? 1.f : 1.f/TickRateSetting; // avoid a div-by-0
	
	UWorld* World = GetWorld();
	FTimerManager& TimerMgr = World->GetTimerManager();
	TimerMgr.SetTimer(LocalSimTickHandle, this, &AFactoryGameState::Local_SimTick, TimerRate, true);
}

void AFactoryGameState::Local_SimTick()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Factory::Local_SimTick); 
	
	if (!ensure(IsReadyForLocalSim()))
	{
		return;
	}

	bool bServer = HasAuthority();
	
	// Step 1. Wait for Server Update
	if (!bServer && Local_SimTime == Local_ConfirmedServerTime)
	{
		// Local sim is "locked".
		// ie the "lock" in our lockstep model.
		// During this part, the UI/UX should display some sort of status that we are waiting for the local sim to catchup.

		//@TODO might want to broadcast a delegate here
		// Likely that we need some frontend feedback during Lockstep
		
		return;
	}

	// Step 2. Process Action Server confirmed Queue
	check(IsValid(Grid));
	for (const FSimAction& Action : ConfirmedActionQueue)
	{
		// late action detected, we can't process this anymore
		ensure(Action.Timestamp >= Local_SimTime);
		
		if (Action.Timestamp == Local_SimTime)
		{
			TRACE_BOOKMARK(TEXT("[Local] Sim ACTION | Time=%d"), Local_SimTime);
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
	TRACE_BOOKMARK(TEXT("[Local] Sim TICK | Time=%d"), Local_SimTime);

	Server_ConfirmTime(Local_SimTime);

	// Local client sim still has to catchup, get us up to date quickly.
	if (CVarNetFastForward.GetValueOnGameThread())
	{
		if (!bServer && Local_SimTime < Local_ConfirmedServerTime)
		{
			Local_SimTick();

			//@TODO this is kind of hacky. We're fast forwarding the local sim for a more responsive client experience.
			// Without this catchup, remote clients that are behind by N frames, will continue to stay that far behind for the entire session.
			// This results in laggy client input response times.
			//
			//@TODO long term solutions will need to consider Late Joiners, and how we sync them to an existing longer session.
			//@TODO this likely needs a MAX_CATCHUP_COUNT to avoid big frame hitches.
		}
	}
}

int32 AFactoryGameState::GetLocalSimTime(AActor* Context)
{
	if (ensure(IsValid(Context)))
	{
		return Get(Context).Local_SimTime;
	}
	return 0;
}

void AFactoryGameState::Local_ConfirmFrame(const AActor* Context, const FSimConfirmedFrame& InFrame)
{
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

bool AFactoryGameState::IsValidAuthority(const AActor* Context)
{
	if (!IsValid(Context))
	{
		return false;
	}

	if (!Context->HasAuthority())
	{
		return false;
	}

	return true;
}

void AFactoryGameState::Server_QueueAction(const AActor* Context, const FSimAction& InAction)
{
	if (!IsValidAuthority(Context))
	{
		return;
	}

	AFactoryGameState& State = Get(Context);
	State.ServerActionQueue.Add(InAction);

	//@TODO design question: how do we want to sort incoming messages
	State.ServerActionQueue.Sort([](const FSimAction& A, const FSimAction& B)
	{
		return A.Timestamp < B.Timestamp;
	});
}

void AFactoryGameState::Server_ConfirmTime(int32 Time)
{
	if (!HasAuthority())
	{
		return;
	}

	FSimConfirmedFrame Frame;
	Frame.Timestamp = Time;

	for (FSimAction& Action : ServerActionQueue)
	{
		Action.Timestamp = Time;
		Frame.Actions.Add(Action);
	}
	ServerActionQueue.Empty();

	//@OPTIMIZE we can cache this AFactoryPlayerController somewhere instead of doing this each frame 
	UWorld* World = GetWorld();
	for (TActorIterator<AFactoryPlayerController> It(World); It; ++It)
	{
		AFactoryPlayerController* PC = *It;
		PC->Client_ConfirmFrame(Frame);
	}	
}

