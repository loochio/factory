// Fill out your copyright notice in the Description page of Project Settings.


#include "FactoryGridCell.h"

#include "Factory.h"
#include "FactoryGrid.h"

void AFactoryGridCell::Initialize(AFactoryGrid* Grid, const FFactoryCellParams& InParams)
{
	ensure(!IsValid(ParentGrid));
	ensure(IsValid(Grid));
	ParentGrid = Grid;
	CellParams = InParams;
}

void AFactoryGridCell::SetCellState(EFactoryCellState InState)
{
	if (State == InState)
	{
		return;
	}
	
	//@OPTIMIZE this logging can be improved with AFactoryGridCell::ToString() and ToString(EFactoryCellState) utils
	UE_LOG(LogFactory, Log, TEXT("Updating Cell[%d,%d] from %d to %d"), GetColumn(), GetRow(), State, InState)
	State = InState;

	//@TODO local UX for various cell states
	switch (State)
	{
		case EFactoryCellState::Selected:
		case EFactoryCellState::None:
		case EFactoryCellState::Hovered:
		default:
			break;
	}
}

void AFactoryGridCell::DoSpawn()
{
	BP_DoSpawn();
	ensureMsgf(IsOccupied(), TEXT("The design idea is that we're spawning something in this cell."));
}
