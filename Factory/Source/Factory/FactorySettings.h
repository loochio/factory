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

	UFUNCTION(BlueprintPure, Category = "Factory Settings")
	static float GetTimePerSimTick()
	{
		return GetDefault<UFactorySettings>()->LocalSimTickPerSec;
	}
	
	UPROPERTY(Config, EditAnywhere, Category = "Sim", meta = (ClampMin="1.0"))
	float LocalSimTickPerSec = 4;
};
