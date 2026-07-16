// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TVWhiteNoiseEmitter.generated.h"

class UArrowComponent;
class UTVWhiteNoiseComponent;

/** Sorgente white noise piazzabile e orientabile liberamente nella scena. */
UCLASS(Blueprintable, BlueprintType)
class PHYSICS_BOWLING_API ATVWhiteNoiseEmitter : public AActor
{
	GENERATED_BODY()

public:
	ATVWhiteNoiseEmitter();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV White Noise|Components")
	TObjectPtr<UArrowComponent> Direction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "TV White Noise|Components")
	TObjectPtr<UTVWhiteNoiseComponent> WhiteNoise;
};
