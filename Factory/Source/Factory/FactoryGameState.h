// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "FactoryGameState.generated.h"


struct FSimConfirmedFrame;
struct FSimAction;


DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnLocalSimAdvance, int32, NewTime);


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

	bool IsReadyForLocalSim() const;
	void RegisterGrid(AFactoryGrid* InGrid);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	static int32 GetLocalSimTime(AActor* Context);

	void Local_SimTick();
	
	// Local sim is LOCKED, waiting to catchup with the server 
	UFUNCTION(BlueprintPure)
	bool IsLocalSimUpToDate();

	// Confirm our current time, along with any acitons that took place on this timestamp.
	static void Local_ConfirmFrame(const AActor* Context, const FSimConfirmedFrame& InFrame);

	
protected:

	// Starting location for spawning our grid class.
	UPROPERTY(EditAnywhere)
	FVector GridSpawnLocation = FVector::ZeroVector;
	
	UPROPERTY(EditAnywhere)
	float TimePerLocalSimTick = 1.0f;

	// Local sim time, not replicated. We advance this local sim time to our replicated target Server_TargetSimTime.
	UPROPERTY(BlueprintReadOnly)
	int32 Local_SimTime = 0;

	// Target sim time, confirmed by the server that the local sim should advance to
	UPROPERTY(BlueprintReadOnly)
	int32 Local_ConfirmedServerTime = 0;

	UPROPERTY(BlueprintAssignable)
	FOnLocalSimAdvance OnLocalSimAdvance;

	// Confirmed actions from the server. We much process these locally.
	TArray<FSimAction> ConfirmedActionQueue;

	// Cached grid actor pointer, spawned from our initial GridClass.
	UPROPERTY()
	TObjectPtr<AFactoryGrid> Grid;
	
	FTimerHandle LocalSimTickHandle;
	FTimerHandle ServerProcessHandle;
};
