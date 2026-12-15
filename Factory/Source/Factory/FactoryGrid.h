// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FactoryGrid.generated.h"

class AFactoryGridCell;
struct FSimAction;

UCLASS()
class FACTORY_API AFactoryGrid : public AActor
{
	GENERATED_BODY()

public:

#if WITH_EDITOR
	EDataValidationResult IsDataValid(FDataValidationContext& Context) const;
#endif
	
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	void Initialize();

	UFUNCTION(BlueprintCallable, Category="Factory|Grid")
	AFactoryGridCell* GetCell(int32 Row, int32 Column);

	int32 GetSimTime() const { return GridSimTime; }
	
	void DoAction(const FSimAction& InAction);

	void DoStep(int32 NewSimTime);

	UFUNCTION(BlueprintImplementableEvent, Category="Factory|Grid")
	void BP_DoStep(int32 NewSimTime);
	
protected:

	UPROPERTY(EditAnywhere)
	int32 InitialRows = 5;

	UPROPERTY(EditAnywhere)
	int32 InitialColumns = 5;

	UPROPERTY(EditAnywhere)
	FVector CellPadding = FVector(100.f, 100.f, 0.f);
	
	UPROPERTY(EditAnywhere)
	TSoftClassPtr<AFactoryGridCell> CellClass = nullptr;

	UPROPERTY(BlueprintReadOnly)
	TArray<AFactoryGridCell*> Cells;

	// cached local sim time for validation
	UPROPERTY(BlueprintReadOnly)
	int32 GridSimTime = INDEX_NONE;
};
