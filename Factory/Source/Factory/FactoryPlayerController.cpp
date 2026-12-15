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
#include "FactoryTypes.h"
#include "GameFramework/PlayerState.h"

AFactoryPlayerController::AFactoryPlayerController()
{
	bShowMouseCursor = true;
	DefaultMouseCursor = EMouseCursor::Default;
}

void AFactoryPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// Add Input Mapping Context
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(DefaultMappingContext, 0);
	}

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
	{
		// Setup mouse input events
		EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Completed, this, &AFactoryPlayerController::OnInputConfirm);
		EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Canceled, this, &AFactoryPlayerController::OnInputConfirm);
		EnhancedInputComponent->BindAction(MoveAction_Up, ETriggerEvent::Completed, this, &AFactoryPlayerController::OnInputConfirm_MoveUp);
		EnhancedInputComponent->BindAction(MoveAction_Down, ETriggerEvent::Completed, this, &AFactoryPlayerController::OnInputConfirm_MoveDown);
		EnhancedInputComponent->BindAction(MoveAction_Left, ETriggerEvent::Completed, this, &AFactoryPlayerController::OnInputConfirm_MoveLeft);
		EnhancedInputComponent->BindAction(MoveAction_Right, ETriggerEvent::Completed, this, &AFactoryPlayerController::OnInputConfirm_MoveRight);
	}
	else
	{
		UE_LOG(LogFactory, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AFactoryPlayerController::OnInputConfirm_MoveUp()
{
	if (APawn* MyPawn = GetPawn())
	{
		const FVector Direction = MyPawn->GetActorForwardVector();
		FVector Location = MyPawn->GetActorLocation() + (Direction * MoveSpeed);
		MyPawn->SetActorLocation(Location);
	}
}

void AFactoryPlayerController::OnInputConfirm_MoveDown()
{
	if (APawn* MyPawn = GetPawn())
	{
		const FVector Direction = MyPawn->GetActorForwardVector();
		FVector Location = MyPawn->GetActorLocation() + (Direction * -MoveSpeed);
		MyPawn->SetActorLocation(Location);
	}
}

void AFactoryPlayerController::OnInputConfirm_MoveLeft()
{
	if (APawn* MyPawn = GetPawn())
	{
		const FVector Direction = MyPawn->GetActorRightVector();
		FVector Location = MyPawn->GetActorLocation() + (Direction * -MoveSpeed);
		MyPawn->SetActorLocation(Location);
	}
}

void AFactoryPlayerController::OnInputConfirm_MoveRight()
{
	if (APawn* MyPawn = GetPawn())
	{
		const FVector Direction = MyPawn->GetActorRightVector();
		FVector Location = MyPawn->GetActorLocation() + (Direction * MoveSpeed);
		MyPawn->SetActorLocation(Location);
	}	
}

void AFactoryPlayerController::OnInputConfirm()
{
	TRACE_CPUPROFILER_EVENT_SCOPE(AFactoryPlayerController::OnInputConfirm);
	
	FHitResult Hit;
	bool bHitSuccessful = GetHitResultUnderCursor(ECC_Visibility, true, Hit);

	if (!bHitSuccessful)
	{
		return;
	}

	UActorComponent* HitComp = Hit.Component.Get();
	if (!IsValid(HitComp))
	{
		return;
	}

	AFactoryGridCell* Cell = Cast<AFactoryGridCell>(HitComp->GetOwner());
	
	if (IsValid(Cell))
	{
		FSimAction Action;
		Action.PlayerIndex = PlayerState->GetPlayerId();
		ensure(Action.PlayerIndex != INDEX_NONE);
		Action.Timestamp = AFactoryGameState::GetLocalSimTime(this); 
		Action.Type = CurrentAction;
		Action.GridRow = Cell->GetRow();
		Action.GridColumn = Cell->GetColumn();

		Cell->BP_DoPrediction(Action);
		Server_SendAction(Action);
	}
}

void AFactoryPlayerController::Server_SendAction_Implementation(const FSimAction& Action)
{
	TRACE_BOOKMARK(TEXT("[SERVER] Sim action received: %s"), *Action.ToString());
	TRACE_CPUPROFILER_EVENT_SCOPE(AFactoryPlayerController::Server_SendAction_Implementation);
	UE_LOG(LogFactory, Verbose, TEXT("[Server RPC][%d] SendAction, Type=%s"), IsValid(PlayerState) ? PlayerState->GetPlayerId() : -1, *Action.ToString());
	AFactoryGameState::Server_QueueAction(this, Action);
}

void AFactoryPlayerController::Client_ConfirmFrame_Implementation(const FSimConfirmedFrame& Frame)
{
	TRACE_BOOKMARK(TEXT("[CLIENT] Sim action confirmed | Frame=%d | Actions=%d"), Frame.Timestamp, Frame.Actions.Num());
	TRACE_CPUPROFILER_EVENT_SCOPE(AFactoryPlayerController::Client_ConfirmFrame_Implementation);
	UE_LOG(LogFactory, Verbose, TEXT("[Client RPC][%d] Frame= %s"), IsValid(PlayerState) ? PlayerState->GetPlayerId() : -1, *Frame.ToString());
	AFactoryGameState::Local_ConfirmFrame(this, Frame);
}
