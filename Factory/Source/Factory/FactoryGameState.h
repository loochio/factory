#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "FactoryGameState.generated.h"

class AFactoryGrid;
struct FSimConfirmedFrame;
struct FSimAction;


/**
 * FactoryGameState - primary game state class where we're housing our local sim logic 
 */
UCLASS()
class FACTORY_API AFactoryGameState : public AGameState
{
	GENERATED_BODY()

public:
	AFactoryGameState();
	
	static AFactoryGameState& Get(const AActor* Context);
	
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	
	bool IsReadyForLocalSim() const;

	// Initial grid registration for local simulation. Required before we start ticking our local sim.
	void RegisterGrid(AFactoryGrid* InGrid);

	// Local sim time held by this game state.
	UFUNCTION(BlueprintPure)
	static int32 GetLocalSimTime(AActor* Context);

	// Local sim tick (on server or remote clients) advance the simulation up to our lockstep
	void Local_SimTick();
	void SimTick(int32 Iteration = 0);
	
	// Confirm our current time, along with any acitons that took place on this timestamp.
	static void Local_ConfirmFrame(const AActor* Context, const FSimConfirmedFrame& InFrame);

	// Queue an action from a Server RPC sent from a connected player on the host server.
	static void Server_QueueAction(const AActor* Context, const FSimAction& InAction);

	// Confirm frame time with the server.
	void Server_ConfirmTime(int32 Time);
	
protected:

	// Local sim time, not replicated. We advance this local sim time to our replicated target Server_TargetSimTime.
	UPROPERTY(BlueprintReadOnly)
	int32 Local_SimTime = 0;

	// Target sim time, confirmed by the server that the local sim should advance to
	UPROPERTY(BlueprintReadOnly)
	int32 Local_ConfirmedServerTime = 0;

	// Example replication, server confirmed time replicated to the client
	// NOTE: This value is not used in our simulation. We're only implementing this for networking demo purposes. 
	UPROPERTY(BlueprintReadOnly, Replicated)
	int32 Server_ReplicatedConfirmTime = 0;

	// Confirmed actions from the server. We much process these locally.
	TArray<FSimAction> ConfirmedActionQueue;

	// Queued actions, waiting to be processed.
	TArray<FSimAction> ServerActionQueue;

	// Cached grid actor pointer, handles most of the local deterministic simulation
	UPROPERTY()
	TObjectPtr<AFactoryGrid> Grid;
	
	FTimerHandle LocalSimTickHandle;
};
