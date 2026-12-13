// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FactoryNetSubsystem.generated.h"

struct FSimAction;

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

	static bool IsValidContext(const AActor* Context);
	
	// Queue an action from a Server RPC sent from a connected player on the host server.
	static void Server_QueueAction(const AActor* Context, const FSimAction& InAction);

	static void Server_ConfirmTime(const AActor* Context, int32 Time);

	//@CLEAN
	//static void Server_ConfirmAction(const AActor* Context, const FSimAction& InAction);
	
	// Queued actions, waiting ot be processed.
	TArray<FSimAction> ServerActionQueue;
};
