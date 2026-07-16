// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BowlingTypes.generated.h"

UENUM(BlueprintType)
enum class EBowlingAdjustmentMode : uint8
{
	LanePosition UMETA(DisplayName = "Lane Position"),
	ShotRotation UMETA(DisplayName = "Shot Rotation")
};

