// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "FactoryGameState.generated.h"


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
		return LocalTimestamp == Other.LocalTimestamp
			&& Type == Other.Type
			&& GridRow == Other.GridRow
			&& GridColumn == Other.GridColumn;
	}
	
	FString ToString() const
	{
		return FString::Printf(TEXT("[Action] Player=%d Timestep=%d | Type=%d | Row=%d Col=%d"), PlayerIndex, LocalTimestamp, Type, GridRow, GridColumn);
	}

	// Owning player index
	UPROPERTY(BlueprintReadonly)
	int32 PlayerIndex = INDEX_NONE;
	
	// Local time that the user sent this action
	UPROPERTY(BlueprintReadonly)
	int32 LocalTimestamp = 0;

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
	
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;
	
	// Spawn our initial grid, we're expecting GridClass to already be loaded by the time we call this.
	void SpawnGrid();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	//@CLEAN remove?
	static int32 GetLocalSimTime(AActor* Context);

	void Local_SimTick();
	
	// Local sim is LOCKED, waiting to catchup with the server 
	UFUNCTION(BlueprintPure)
	bool IsLocalSimUpToDate();

	//@CLEAN
	// Queue the aciton locally once received from our server
	static void Local_QueueAction(const AActor* Context, const FSimAction& InAction);
	void Local_QueueAction(const FSimAction& InAction);

	//@CLEAN
	//void Local_ConfirmAction(const FSimAction& InAction);
	
protected:

	// Grid class to spawn, containing our primary grid class that spawns individual grid cells.
	UPROPERTY(EditAnywhere)
	TSoftClassPtr<AFactoryGrid> GridClass = nullptr;

	// Starting location for spawning our grid class.
	UPROPERTY(EditAnywhere)
	FVector GridSpawnLocation = FVector::ZeroVector;

	// Cached grid actor pointer, spawned from our initial GridClass.
	UPROPERTY()
	TObjectPtr<AFactoryGrid> Grid;

	UPROPERTY(EditAnywhere)
	float TimePerLocalSimTick = 1.0f;

	// Local sim time, not replicated. We advance this local sim time to our replicated target Server_TargetSimTime.
	UPROPERTY(BlueprintReadOnly)
	int32 Local_SimTime = 0;

	// Target sim time, confirmed by the server that the local sim should advance to
	UPROPERTY(BlueprintReadOnly, Replicated)
	int32 Server_ConfirmedTime = 0;

	UPROPERTY(BlueprintAssignable)
	FOnLocalSimAdvance OnLocalSimAdvance;

	// Confirmed actions from the server. We much process these locally.
	TArray<FSimAction> ConfirmedActionQueue;
	
	FTimerHandle LocalSimTickHandle;
	FTimerHandle ServerProcessHandle;
};
