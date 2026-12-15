// Fill out your copyright notice in the Description page of Project Settings.


#include "FactorySettings.h"

#include "Factory.h"

FColor UFactorySettings::GetPlayerColor(int32 PlayerIndex)
{
	if (const UFactorySettings* Settings = GetSettings())
	{
		int32 IndexMasked = PlayerIndex % Settings->MaxPlayerCount;
		if (const FColor* Color = Settings->PlayerColorMap.Find(IndexMasked))
		{
			return *Color;
		}
		return Settings->PlayerDefaultColor;
	}
	UE_LOG(LogFactory, Error, TEXT("Failed to find color for PlayerIndex=%d"), PlayerIndex);
	return FColor::White;
}
