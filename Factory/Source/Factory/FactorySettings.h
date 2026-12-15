// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "FactorySettings.generated.h"

/**
 * Factory Settings
 *		Network configs
 *		Local sim settings
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Factory Settings"))
class FACTORY_API UFactorySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintPure, Category = "Factory Settings", meta = (DisplayName = "Get Factory Settings"))
	static const UFactorySettings* GetSettings()
	{
		return GetDefault<UFactorySettings>();
	}

	UFUNCTION(BlueprintPure, Category = "Presentation")
	static FColor GetPlayerColor(int32 PlayerIndex);
	
	UPROPERTY(Config, EditAnywhere, BlueprintReadonly, Category = "Sim", meta = (ClampMin="1.0"))
	float LocalSimTickPerSec = 4;

	UPROPERTY(Config, EditAnywhere, BlueprintReadonly, Category = "Sim", meta = (ClampMin="1"))
	int32 MaxPlayerCount = 4;
	
	UPROPERTY(Config, EditAnywhere, BlueprintReadonly, Category = "Presentation")
	FColor PlayerDefaultColor = FColor(1.0f, 0.f, 1.f, 1.f);

	UPROPERTY(Config, EditAnywhere, BlueprintReadonly, Category = "Presentation")
	TMap<int32, FColor> PlayerColorMap;
};
