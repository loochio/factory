#include "FactoryGameState.h"

#include "EngineUtils.h"
#include "Factory.h"
#include "FactoryGrid.h"
#include "FactoryPlayerController.h"
#include "FactorySettings.h"
#include "FactoryTypes.h"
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

	UE_LOG(LogFactory, Error, TEXT("Invalid game state."));
	AFactoryGameState* State = GetMutableDefault<AFactoryGameState>();
	return *State;
}

void AFactoryGameState::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		FTimerManager& TimerMgr = World->GetTimerManager();
		TimerMgr.ClearTimer(LocalSimTickHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void AFactoryGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	TRACE_CPUPROFILER_EVENT_SCOPE(Factory::GetLifetimeReplicatedProps);
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AFactoryGameState, Server_ReplicatedConfirmTime);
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

	float TickRateSetting = 1.f;
	const UFactorySettings* Settings = GetDefault<UFactorySettings>();
	if (ensure(Settings))
	{
		TickRateSetting = Settings->LocalSimTickPerSec;
	}
	
	const float TimerRate = FMath::IsNearlyZero(TickRateSetting) ? 1.f : 1.f / TickRateSetting; // avoid a div-by-0
	
	UWorld* World = GetWorld();
	FTimerManager& TimerMgr = World->GetTimerManager();
	TimerMgr.SetTimer(LocalSimTickHandle, this, &AFactoryGameState::Local_SimTick, TimerRate, true);
}

void AFactoryGameState::Local_SimTick()
{
	SimTick();
}

void AFactoryGameState::SimTick(int32 Iteration /*=0*/)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(AFactoryGameState::SimTick);

	const int32 SIMTICK_RECURSION_GUARD = 10;
	if (Iteration > SIMTICK_RECURSION_GUARD)
	{
		UE_LOG(LogFactory, Log, TEXT("SimTime=%d - Reached maximum recursive SimTicks for this step."), Local_SimTime);
		return;
	}
	
	if (!ensure(IsReadyForLocalSim()))
	{
		return;
	}

	bool bServer = HasAuthority();

	// "Lock" the local sim if we are caught up with the server 
	// ie the "lock" in our lockstep model.
	//@TODO we need a server buffer 
	if (!bServer && Local_SimTime == Local_ConfirmedServerTime)
	{
		//@TODO might want to broadcast a delegate here
		// During this part, the UI/UX should display some sort of status that we are waiting for the local sim to catchup.
		return;
	}

	// Process Action Server confirmed Queue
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
	Grid->DoStep(Local_SimTime);

	Server_ConfirmTime(Local_SimTime);

	// Local client sim still has to catchup, get us up to date quickly.
	if (CVarNetFastForward.GetValueOnGameThread())
	{
		if (!bServer && Local_SimTime < Local_ConfirmedServerTime)
		{
			SimTick(Iteration+1);

			//@TODO We're fast forwarding the local sim for a more responsive client experience.
			// Without this catchup, remote clients that are behind by N frames, will continue to stay that far behind for the entire session.
			// This results in laggy client input response times.
			//
			//@TODO long term solutions will need to consider Late Joiners, and how we sync them to an existing longer session.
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
	TRACE_CPUPROFILER_EVENT_SCOPE(AFactoryGameState::Local_ConfirmFrame);

	//@TODO there is a subtle bug here to fix.
	// RPCs can arrive out of order for the client, meaning we can receive frames [2, 1]
	// This code will process Frame 2 first and will skip+warning that Frame 1 was skipped.
	// This will create desyncs if the skipped from contained a Sim Action!
	//
	// We need to linearly process each confirmed time frame, in order.
	//@TODO the fix involves 
	//	1. buffering these entire confirmed frames
	//	2. Processing frames incrementally, 1 at a time (do not allow skipping from 0 -> 2)
	
	AFactoryGameState& State = Get(Context);
	int32 NewTime = InFrame.Timestamp;
	if (State.Local_ConfirmedServerTime < NewTime)
	{
		State.Local_ConfirmedServerTime = NewTime;
		for (const FSimAction& Action : InFrame.Actions)
		{
			ensure(Action.Timestamp == NewTime);
			ensure(Action.Timestamp == State.Local_ConfirmedServerTime); // kinda silly and redundant but I want to be thorough

			//@TODO better client response for server process
			State.ConfirmedActionQueue.Add(Action);
		}
	}
	else
	{
		int32 PlayerIndex = 0;
		UE_LOG(LogFactory, Warning, TEXT("[%d] Processing a late frame. ConfirmedTime=%d | NewTime=%d"), PlayerIndex, State.Local_ConfirmedServerTime, NewTime);
	}
}

void AFactoryGameState::Server_QueueAction(const AActor* Context, const FSimAction& InAction)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(AFactoryGameState::Server_QueueAction);
	
	if (!ensure(IsValid(Context)))
	{
		return;
	}
	
	AFactoryGameState& State = Get(Context);

	if (!ensure(State.HasAuthority()))
	{
		return;
	}
	
	State.ServerActionQueue.Add(InAction);

	//@TODO design question: how do we want to sort incoming messages
	// Current sorting is based on the locally perceived timestamp.
	State.ServerActionQueue.Sort([](const FSimAction& A, const FSimAction& B)
	{
		return A.Timestamp < B.Timestamp;
	});
}

void AFactoryGameState::Server_ConfirmTime(int32 Time)
{
	TRACE_CPUPROFILER_EVENT_SCOPE(AFactoryGameState::Server_ConfirmTime);
	
	if (!HasAuthority())
	{
		return;
	}

	UE_LOG(LogFactory, Verbose, TEXT("[SERVER] Confirmed Timestampe = %d"), Time);
	ensure(Server_ReplicatedConfirmTime < Time);
	Server_ReplicatedConfirmTime = Time;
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

