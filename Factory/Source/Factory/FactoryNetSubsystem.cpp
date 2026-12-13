// Fill out your copyright notice in the Description page of Project Settings.


#include "FactoryNetSubsystem.h"

#include "EngineUtils.h"
#include "FactoryCharacter.h"
#include "FactoryGameState.h"
#include "FactoryPlayerController.h"

DEFINE_LOG_CATEGORY(LogFactoryNet)

UFactoryNetSubsystem* UFactoryNetSubsystem::Get(const UObject* Context)
{
	if (!IsValid(Context))
	{
		return nullptr;
	}

	//@OPTIMIZE we could make this a more defensive null check if we feel this is too aggressive.
	// Something is very wrong upstream if we are hitting a crash here.
	UWorld* World = Context->GetWorld();
	return World->GetGameInstance()->GetSubsystem<UFactoryNetSubsystem>();
}

bool UFactoryNetSubsystem::IsValidContext(const AActor* Context)
{
	if (!IsValid(Context))
	{
		return false;
	}

	if (!Context->HasAuthority())
	{
		return false;
	}

	return true;
}

void UFactoryNetSubsystem::Server_QueueAction(const AActor* Context, const FSimAction& InAction)
{
	if (!IsValidContext(Context))
	{
		return;
	}

	if (UFactoryNetSubsystem* System = Get(Context))
	{
		System->ServerActionQueue.Add(InAction);
		System->ServerActionQueue.Sort([](const FSimAction& A, const FSimAction& B)
		{
			return A.LocalTimestamp < B.LocalTimestamp;
		});
	}
}

void UFactoryNetSubsystem::Server_ConfirmTime(const AActor* Context, int32 Time)
{
	if (!IsValidContext(Context))
	{
		return;
	}

	UFactoryNetSubsystem* System = Get(Context);

	if (!ensure(IsValid(System)))
	{
		return;
	}
	
	TArray<FSimAction> PendingActions;
	PendingActions.Reserve(System->ServerActionQueue.Num());
	
	for (const FSimAction& Action : System->ServerActionQueue)
	{
		//@TODO this needs to account for our RTT BUFFER window (~200ms)
		//@CLEAN
		//ensure(Action.LocalTimestamp >= Time);
		if (Action.LocalTimestamp <= Time)
		{
			PendingActions.Add(Action);		
		}
	}

	if (!PendingActions.IsEmpty())
	{
		UWorld* World = Context->GetWorld();
		for (TActorIterator<AFactoryPlayerController> It(World); It; ++It)
		{
			AFactoryPlayerController* PC = *It;
			for (const FSimAction& Action : PendingActions)
			{
				PC->Client_ConfirmAction(Action);
			}
		}	
	}
	
	for (const FSimAction& Action : PendingActions)
	{
		int32 Count = System->ServerActionQueue.Remove(Action);
		ensure(Count == 1);
	}
}
