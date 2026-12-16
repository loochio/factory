// Fill out your copyright notice in the Description page of Project Settings.


#include "FactoryGrid.h"

#include "FactoryGameState.h"
#include "FactoryGridCell.h"
#include "FactoryTypes.h"
#include "Engine/AssetManager.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

#if WITH_EDITOR
EDataValidationResult AFactoryGrid::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = EDataValidationResult::Valid;

	if (CellClass.IsNull())
	{
		Context.AddError(FText::FromString(TEXT("invalid CellClass")));
		Result = CombineDataValidationResults(Result, EDataValidationResult::Invalid);
	}

	if (InitialRows <= 0)
	{
		Context.AddError(FText::FromString(TEXT("InitialRows must be > 0")));
		Result = CombineDataValidationResults(Result, EDataValidationResult::Invalid);
	}

	if (InitialColumns <= 0)
	{
		Context.AddError(FText::FromString(TEXT("InitialCols must be > 0")));
		Result = CombineDataValidationResults(Result, EDataValidationResult::Invalid);
	}

	return Result;
}
#endif

void AFactoryGrid::BeginPlay()
{
	Super::BeginPlay();

	// Spawn if already loaded
	if (CellClass.IsValid())
	{
		Initialize();
	}
	else
	{
		// async load our class and spawn when ready
		auto PendingLoad = UAssetManager::GetStreamableManager().RequestAsyncLoad(
			{ CellClass.ToSoftObjectPath() },
			FStreamableDelegate::CreateUObject(this, &AFactoryGrid::Initialize));
	}
}

void AFactoryGrid::Initialize()
{
	UClass* CellClassLoaded = CellClass.Get();
	
	if (!ensureMsgf(IsValid(CellClassLoaded), TEXT("[%hs] Failed to spawn grid cells, cell class was not loaded yet, Grid=%s"), __func__, *GetNameSafe(this)))
	{
		return;
	}

	ensure(Cells.IsEmpty());
	Cells.Reserve(InitialRows * InitialColumns);
	FVector RootLocation = GetActorLocation();
	UWorld* World = GetWorld();
	
	for (int32 row = 0; row < InitialRows; ++row)
	{
		for (int32 col = 0; col < InitialColumns; ++col)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;
			FVector Location = RootLocation;
			Location.X += CellPadding.X * row;
			Location.Y += CellPadding.Y * col;
			AFactoryGridCell* Cell = World->SpawnActor<AFactoryGridCell>(CellClassLoaded, Location, FRotator::ZeroRotator, SpawnParams);

			if (ensureMsgf(IsValid(Cell), TEXT("Cell failed to spawn Row=%d, Col=%d"), row, col))
			{
				FFactoryCellParams CellParams;
				CellParams.Row = row;
				CellParams.Column = col;
				Cell->Initialize(this, CellParams);
				Cells.Add(Cell);
			}
		}
	}

	// Register this grid with the primary GameState once we're all ready.
	AFactoryGameState* GS = World->GetGameState<AFactoryGameState>();
	if (ensure(IsValid(GS)))
	{
		GS->RegisterGrid(this);
	}
}

void AFactoryGrid::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	for (AFactoryGridCell* Cell : Cells)
	{
		if (IsValid(Cell))
		{
			Cell->Destroy();
		}
	}
	Super::EndPlay(EndPlayReason);	
}

AFactoryGridCell* AFactoryGrid::GetCell(int32 Row, int32 Column)
{
	int32 Index = Row * InitialColumns + Column;
	if (Index >= 0 && Index < Cells.Num())
	{
		return Cells[Index];
	}
	return nullptr;
}

void AFactoryGrid::DoStep(int32 NewSimTime)
{
	TRACE_BOOKMARK(TEXT("[Local] Grid Sim Step | Time=%d"), NewSimTime);
	ensure(GridSimTime < NewSimTime);
	GridSimTime = NewSimTime;
	BP_DoStep(NewSimTime);

	for (AFactoryGridCell* Cell : Cells)
	{
		if (ensure(IsValid(Cell)))
		{
			Cell->BP_DoStep(GridSimTime);
		}
	}
}

void AFactoryGrid::DoAction(const FSimAction& InAction)
{
	AFactoryGridCell* Cell = GetCell(InAction.GridRow, InAction.GridColumn);

	if (ensureMsgf(IsValid(Cell), TEXT("Failed to find cell at Row=%d, Col=%d"), InAction.GridRow, InAction.GridColumn))
	{
		Cell->BP_DoAction(InAction);
	}
}
