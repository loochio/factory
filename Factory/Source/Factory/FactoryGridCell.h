// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FactoryGridCell.generated.h"

class AFactoryGrid;
struct FSimAction;

USTRUCT()
struct FFactoryCellParams
{
	GENERATED_BODY()

	int32 Row = 0;
	int32 Column = 0;
};

UENUM(BlueprintType)
enum class EFactoryCellState : uint8
{
	None = 0,
	Hovered,
	Selected
};

UCLASS()
class FACTORY_API AFactoryGridCell : public AActor
{
	GENERATED_BODY()

public:

	void Initialize(AFactoryGrid* InGrid, const FFactoryCellParams& InParams);

	UFUNCTION(BlueprintCallable)
	void SetCellState(EFactoryCellState InState);

	UFUNCTION(BlueprintPure)
	int32 GetRow() const { return CellParams.Row; };
	
	UFUNCTION(BlueprintPure)
	int32 GetColumn() const { return CellParams.Column; };

	UFUNCTION(BlueprintPure)
	bool IsOccupied() const { return IsValid(Occupant); };
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_DoPrediction(const FSimAction& InAction);
	
	UFUNCTION(BlueprintImplementableEvent)
	void BP_DoAction(const FSimAction& InAction);

	UFUNCTION(BlueprintCallable)
	void DoSpawn();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_DoSpawn();

	UFUNCTION(BlueprintImplementableEvent)
	void BP_DoStep(int32 Timestamp);
	
protected:

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AFactoryGrid> ParentGrid = nullptr;

	UPROPERTY(BlueprintReadOnly)
	EFactoryCellState State = EFactoryCellState::None;

	UPROPERTY(BlueprintReadWrite)
	AActor* Occupant = nullptr;

	FFactoryCellParams CellParams;
};
