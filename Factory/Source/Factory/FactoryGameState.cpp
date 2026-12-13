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
		AFactoryGameState* State = Context->GetWorld()->GetGameStateChecked<AFactoryGameState>();
		return *State;
	}

	ensureMsgf(false, TEXT("Invalid game state. This game state should always exist"));
	AFactoryGameState* State = GetMutableDefault<AFactoryGameState>();
	return *State;
}

void AFactoryGameState::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();

	FTimerManager& TimerMgr = World->GetTimerManager();
	TimerMgr.SetTimer(LocalSimTickHandle, this, &AFactoryGameState::Local_SimTick, TimePerLocalSimTick, true);

	// Grid Spwning Spawn if already loaded
	//@TODO move this somewhere else, where its not tangled with the network sim logic
	if (UClass* LoadedClass = GridClass.Get())
	{
		SpawnGrid();
	}
	else
	{
		// async load our class and spawn when ready
		auto PendingLoad = UAssetManager::GetStreamableManager().RequestAsyncLoad(
			{ GridClass.ToSoftObjectPath() },
			FStreamableDelegate::CreateUObject(this, &AFactoryGameState::SpawnGrid));
	}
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

void AFactoryGameState::Local_SimTick()
{
	// 0. Wait for new Server_ConfirmedTime. 
	// 1. Advance Sim to Server_ConfirmedTime
	//		[SERVER] update Server_ConfirmedTime (replicated)
	// 2. Process Action Server confirmed Queue
	//		[SERVER] confirm action processed
	//		[SERVER] Send confirmed action to client
	// 3. repeat step 2 until we have no more Relevant action queues
	// 4. repeat step 1.

	// Step 0. Wait for Server Update
	if (!IsLocalSimUpToDate())
	{
		// Local sim is "locked".
		// ie the "lock" in our lockstep model.
		// During this part, the UI/UX should display some sort of status that we are waiting for the local sim to catchup.
		return;
	}

	ensure(HasAuthority() || Local_SimTime <= Server_ConfirmedTime);

	// Step 2. Process Action Server confirmed Queue
	for (const FSimAction& Action : ConfirmedActionQueue)
	{
		// late action detected, we can't process this anymore
		ensure(Action.LocalTimestamp >= Local_SimTime);
		
		if (Action.LocalTimestamp == Local_SimTime)
		{
			check(IsValid(Grid));
			ensure(Action.LocalTimestamp == Local_SimTime);
			Grid->DoAction(Action);
		}
	}

	// clear actions that have been processed
	for (int32 idx = ConfirmedActionQueue.Num()-1; idx >= 0; --idx)
	{
		const FSimAction& Action = ConfirmedActionQueue[idx];
		if (Action.LocalTimestamp <= Local_SimTime)
		{
			ConfirmedActionQueue.RemoveAt(idx);
		}
	}

	// Step 1. Advance the local simulation to TargetTime
	Local_SimTime++;
	OnLocalSimAdvance.Broadcast(Local_SimTime);

	if (HasAuthority())
	{
		//@TODO might move this replicated state all to one place for UFactoryNetSubsystem to operate on
		Server_ConfirmedTime = Local_SimTime;

		UFactoryNetSubsystem::Server_ConfirmTime(this, Server_ConfirmedTime);
	}
}

void AFactoryGameState::SpawnGrid()
{
	UClass* GridClassLoaded = GridClass.Get();
	
	if (!ensureMsgf(IsValid(GridClassLoaded), TEXT("[%hs] Failed to spawn GRID, class was not loaded yet, %s"), __func__, *GetNameSafe(this)))
	{
		return;
	}

	ensure(!IsValid(Grid));
	FActorSpawnParameters Params;
	Params.Owner = this;
	Grid = GetWorld()->SpawnActor<AFactoryGrid>(GridClassLoaded, GridSpawnLocation, FRotator::ZeroRotator, Params);
	ensure(IsValid(Grid));
}

void AFactoryGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFactoryGameState, Server_ConfirmedTime);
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
		return Local_SimTime < Server_ConfirmedTime;
	}
}

void AFactoryGameState::Local_QueueAction(const AActor* Context, const FSimAction& InAction)
{
	Get(Context).Local_QueueAction(InAction);
}

void AFactoryGameState::Local_QueueAction(const FSimAction& InAction)
{
	//@TODO does this local queue need sorting?
	ConfirmedActionQueue.Add(InAction);
}

//@CLEAN
//void AFactoryGameState::Local_ConfirmAction(const FSimAction& InAction)
//{
//	check(IsValid(Grid));
//	ensure(InAction.LocalTimestamp == Local_SimTime);
//	Grid->DoAction(InAction);
//
//	UFactoryNetSubsystem::Server_ConfirmAction(this, InAction);
//}
