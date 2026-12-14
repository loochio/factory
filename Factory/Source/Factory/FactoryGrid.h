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
	
	AFactoryGridCell* GetCell(int32 Row, int32 Column);
	
	void DoAction(const FSimAction& InAction);
	
protected:

	UPROPERTY(EditAnywhere)
	int32 InitialRows = 5;

	UPROPERTY(EditAnywhere)
	int32 InitialColumns = 5;

	UPROPERTY(EditAnywhere)
	FVector CellPadding = FVector(100.f, 100.f, 0.f);
	
	UPROPERTY(EditAnywhere)
	TSoftClassPtr<AFactoryGridCell> CellClass = nullptr;

	UPROPERTY()
	TArray<AFactoryGridCell*> Cells; 
};
