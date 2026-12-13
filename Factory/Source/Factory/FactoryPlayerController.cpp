// Copyright Epic Games, Inc. All Rights Reserved.

#include "FactoryPlayerController.h"
#include "NiagaraSystem.h"
#include "NiagaraFunctionLibrary.h"
#include "FactoryCharacter.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Factory.h"
#include "FactoryGameState.h"
#include "FactoryGridCell.h"
#include "FactoryNetSubsystem.h"
#include "GameFramework/PlayerState.h"

AFactoryPlayerController::AFactoryPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
}

void AFactoryPlayerController::SetupInputComponent()
{
	// set up gameplay key bindings
	Super::SetupInputComponent();

	// Only set up input on local player controllers
	if (IsLocalPlayerController())
	{
		// Add Input Mapping Context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}

		// Set up action bindings
		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
		{
			// Setup mouse input events
			EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Started, this, &AFactoryPlayerController::OnInputStarted);
			EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Triggered, this, &AFactoryPlayerController::OnSetDestinationTriggered);
			EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Completed, this, &AFactoryPlayerController::OnSetDestinationReleased);
			EnhancedInputComponent->BindAction(SetDestinationClickAction, ETriggerEvent::Canceled, this, &AFactoryPlayerController::OnSetDestinationReleased);
		}
		else
		{
			UE_LOG(LogFactory, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
		}
	}
}

void AFactoryPlayerController::OnInputStarted()
{
	StopMovement();
}

void AFactoryPlayerController::OnSetDestinationTriggered()
{
	//@TODO @CLEAN do we need this?
}

void AFactoryPlayerController::OnSetDestinationReleased()
{
	FHitResult Hit;
	bool bHitSuccessful = GetHitResultUnderCursor(ECC_Visibility, true, Hit);

	if (!bHitSuccessful)
	{
		return;
	}
	
	if (!IsValid(Hit.Component.Get()))
	{
		return;
	}

	AFactoryGridCell* Cell = Cast<AFactoryGridCell>(Hit.Component.Get()->GetOwner());
	
	if (IsValid(Cell))
	{
		//@TODO we'll see how much of this action complexity we want to expose to this player controller.
		// seems messy to make them query for a local sim time here.
		FSimAction Action;
		Action.PlayerIndex = PlayerState->GetPlayerId();
		ensure(Action.PlayerIndex != INDEX_NONE);
		Action.LocalTimestamp = AFactoryGameState::GetLocalSimTime(this); 
		Action.Type = ESimActionType::Ping;
		Action.GridRow = Cell->GetRow();
		Action.GridColumn = Cell->GetColumn();
		Server_SendAction(Action);
	}
}

void AFactoryPlayerController::Server_SendAction_Implementation(const FSimAction& Action)
{
	UE_LOG(LogFactory, Log, TEXT("[Server RPC][%d] SendAction, Type=%s"), PlayerState->GetPlayerId(), *Action.ToString());
	UFactoryNetSubsystem::Server_QueueAction(this, Action);
	AFactoryGameState::Local_QueueAction(this, Action);
}

void AFactoryPlayerController::Client_ConfirmAction_Implementation(const FSimAction& Action)
{
	UE_LOG(LogFactory, Log, TEXT("[Client RPC][%d] ReceiveAction %s"), PlayerState->GetPlayerId(), *Action.ToString());
	AFactoryGameState::Local_QueueAction(this, Action);
}
