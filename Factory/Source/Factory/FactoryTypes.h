#pragma once

#include "CoreMinimal.h"
#include "FactoryTypes.generated.h"


UENUM(BlueprintType)
enum class ESimActionType : uint8
{
	None = 0,

	// a simple replicated ping
	Ping,

	// Harvest the occupied cell
	Harvest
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

