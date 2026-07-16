// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "TVWhiteNoiseComponent.generated.h"

/** White noise 3D per le TV. Il cono audio segue la direzione Forward del componente. */
UCLASS(ClassGroup = (Audio), meta = (BlueprintSpawnableComponent))
class PHYSICS_BOWLING_API UTVWhiteNoiseComponent : public UAudioComponent
{
	GENERATED_BODY()

public:
	UTVWhiteNoiseComponent();

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void RestartWhiteNoise();
};
