// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "FactoryGameState.generated.h"

class AFactoryGrid;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLocalSimAdvance, int32, NewTime);

UENUM(BlueprintType)
enum class ESimActionType : uint8
{
	None = 0,
	Ping
};


USTRUCT(BlueprintType)
struct FSimAction
{
	GENERATED_BODY();

	bool operator==(const FSimAction& Other)
	{
		return Timestamp == Other.Timestamp
			&& Type == Other.Type
			&& GridRow == Other.GridRow
			&& GridColumn == Other.GridColumn;
	}
	
	FString ToString() const
	{
		return FString::Printf(TEXT("[Action] Player=%d Timestep=%d | Type=%d | Row=%d Col=%d"), PlayerIndex, Timestamp, Type, GridRow, GridColumn);
	}

	// Owning player index
	UPROPERTY(BlueprintReadonly)
	int32 PlayerIndex = INDEX_NONE;

	// Local time that the user sent this action
	UPROPERTY(BlueprintReadonly)
	int32 Timestamp = 0;

	// Game contextual action
	UPROPERTY(BlueprintReadonly)
	ESimActionType Type = ESimActionType::None;

	// Row index of this target action
	UPROPERTY(BlueprintReadonly)
	int32 GridRow = 0;

	// Column index of this target action
	UPROPERTY(BlueprintReadonly)
	int32 GridColumn = 0;
};


USTRUCT()
struct FSimConfirmedFrame
{
	GENERATED_BODY()

	FString ToString() const
	{
		return FString::Printf(TEXT("[Frame] Time=%d | Actions=%d"), Timestamp, Actions.Num());
	}
	
	UPROPERTY()
	int32 Timestamp = 0;

	UPROPERTY()
	TArray<FSimAction> Actions;
};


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
	void RegisterGrid(AFactoryGrid* InGrid);

	static int32 GetLocalSimTime(AActor* Context);

	// Local sim tick (on server or remote clients) advance the simulation up to our lockstep
	void Local_SimTick();
	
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
	UPROPERTY(BlueprintReadOnly, Replicated)
	int32 Server_ReplicatedConfirmTime = 0;

	UPROPERTY(BlueprintAssignable)
	FOnLocalSimAdvance OnLocalSimAdvance;

	// Confirmed actions from the server. We much process these locally.
	TArray<FSimAction> ConfirmedActionQueue;

	// Queued actions, waiting ot be processed.
	TArray<FSimAction> ServerActionQueue;

	// Cached grid actor pointer, spawned from our initial GridClass.
	UPROPERTY()
	TObjectPtr<AFactoryGrid> Grid;
	
	FTimerHandle LocalSimTickHandle;
	FTimerHandle ServerProcessHandle;
};
