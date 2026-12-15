// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "FactoryTypes.h"
#include "GameFramework/PlayerController.h"
#include "FactoryPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;

struct FSimAction;
struct FSimConfirmedFrame;

/**
 *  Player controller for a top-down perspective game.
 *  Implements point and click based controls
 */
UCLASS()
class AFactoryPlayerController : public APlayerController
{
	GENERATED_BODY()

public:

	AFactoryPlayerController();

	virtual void BeginPlay() override;
	
protected:
	
	// Input handlers 
	void OnInputConfirm_MoveUp();
	void OnInputConfirm_MoveDown();
	void OnInputConfirm_MoveLeft();
	void OnInputConfirm_MoveRight();
	
	void OnInputConfirm();

public:

	// [Client->Server RPC] send a client side input action
	UFUNCTION(Server, Reliable)
	void Server_SendAction(const FSimAction& Action);
	void Server_SendAction_Implementation(const FSimAction& Action);

	// [Server->Client RPC] receive a server confirmed action
	UFUNCTION(Client, Reliable)
	void Client_ConfirmFrame(const FSimConfirmedFrame& Frame);
	void Client_ConfirmFrame_Implementation(const FSimConfirmedFrame& Frame);

protected:

	// Input MappingContext
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	// Primary input action
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> SelectAction;

	// Move input action
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> MoveAction_Up;

	// Move input action
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> MoveAction_Down;

	// Move input action
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> MoveAction_Right;

	// Move input action
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> MoveAction_Left;

	UPROPERTY(EditAnywhere, Category="Input")
	float MoveSpeed = 10.f;

	UPROPERTY(BlueprintReadWrite)
	ESimActionType CurrentAction = ESimActionType::Ping;
};


