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

	//@TODO use an initialized enum flag
	// assert/check it down in SetCellState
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

	switch (State)
	{
		case EFactoryCellState::Selected:
			//@TODO alert parent grid
			break;
		
		case EFactoryCellState::None:
		case EFactoryCellState::Hovered:
		default:
			break;
	}
}
