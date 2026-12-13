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

bool UFactoryNetSubsystem::IsValidAuthority(const AActor* Context)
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
	if (!IsValidAuthority(Context))
	{
		return;
	}

	if (UFactoryNetSubsystem* System = Get(Context))
	{
		System->ServerActionQueue.Add(InAction);
		System->ServerActionQueue.Sort([](const FSimAction& A, const FSimAction& B)
		{
			return A.Timestamp < B.Timestamp;
		});
	}
}

void UFactoryNetSubsystem::Server_ConfirmTime(const AActor* Context, int32 Time)
{
	if (!IsValidAuthority(Context))
	{
		return;
	}

	UFactoryNetSubsystem* System = Get(Context);

	if (!ensure(IsValid(System)))
	{
		return;
	}

	FSimConfirmedFrame Frame;
	Frame.Timestamp = Time;

	for (FSimAction& Action : System->ServerActionQueue)
	{
		Action.Timestamp = Time;
		Frame.Actions.Add(Action);
	}
	System->ServerActionQueue.Empty();

	//@OPTIMIZE we can cache this AFactoryPlayerController somewhere instead of doing this each frame 
	UWorld* World = Context->GetWorld();
	for (TActorIterator<AFactoryPlayerController> It(World); It; ++It)
	{
		AFactoryPlayerController* PC = *It;
		PC->Client_ConfirmFrame(Frame);
	}	
}
