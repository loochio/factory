// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "FactoryPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;

struct FSimAction;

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

protected:
	
	/** Input handlers */
	virtual void SetupInputComponent() override;
	void OnInputStarted();
	void OnSetDestinationTriggered();
	void OnSetDestinationReleased();

public:

	// [Client->Server RPC] send a client side input action
	UFUNCTION(Server, Reliable)
	void Server_SendAction(const FSimAction& Action);
	void Server_SendAction_Implementation(const FSimAction& Action);

	// [Server->Client RPC] receive a server confirmed action
	UFUNCTION(Client, Reliable)
	void Client_ConfirmAction(const FSimAction& Action);
	void Client_ConfirmAction_Implementation(const FSimAction& Action);

protected:

	// MappingContext
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	//@CLEAN
	// Jump Input Action
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> SetDestinationClickAction;
};


