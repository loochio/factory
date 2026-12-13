// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FactoryNetSubsystem.generated.h"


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

DECLARE_LOG_CATEGORY_EXTERN(LogFactoryNet, Log, All);

/**
 * FactoryNetSubsystem - manages player connections and account information.
 *		ie. it lets us know who is connected to your match/session.
 */
UCLASS()
class FACTORY_API UFactoryNetSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	static UFactoryNetSubsystem* Get(const UObject* Context);

	static bool IsValidAuthority(const AActor* Context);
	
	// Queue an action from a Server RPC sent from a connected player on the host server.
	static void Server_QueueAction(const AActor* Context, const FSimAction& InAction);

	static void Server_ConfirmTime(const AActor* Context, int32 Time);

	// Queued actions, waiting ot be processed.
	TArray<FSimAction> ServerActionQueue;
};
