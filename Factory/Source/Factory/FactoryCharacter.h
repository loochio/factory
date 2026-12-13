// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FactoryCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;

//@TODO move this over to a general header
USTRUCT()
struct FFactoryAccountDetails
{
	GENERATED_BODY();
	
	// Globally unique account ID.
	//@TODO pull this from Steam/EGS account info
	int32 ID;
	
	UPROPERTY(EditAnywhere)
	FString Username = "Default Player";
};

/**
 *  A controllable top-down perspective character
 */
UCLASS(abstract)
class AFactoryCharacter : public ACharacter
{
	GENERATED_BODY()

public:

	AFactoryCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	const FFactoryAccountDetails& GetAccountDetails() const { return AccountDetails; } 
	
	/** Returns the camera component **/
	UCameraComponent* GetTopDownCameraComponent() const { return TopDownCameraComponent.Get(); }

	/** Returns the Camera Boom component **/
	USpringArmComponent* GetCameraBoom() const { return CameraBoom.Get(); }

protected:

	UPROPERTY(EditAnywhere);
	FFactoryAccountDetails AccountDetails;
	
	// Top down camera
	//@CLEAN template-gen code
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> TopDownCameraComponent;

	// Camera boom positioning the camera above the character
	//@CLEAN template-gen code
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USpringArmComponent> CameraBoom;
};

