// Copyright Epic Games, Inc. All Rights Reserved.

#include "TVWhiteNoiseEmitter.h"

#include "TVWhiteNoiseComponent.h"
#include "Components/ArrowComponent.h"

ATVWhiteNoiseEmitter::ATVWhiteNoiseEmitter()
{
	PrimaryActorTick.bCanEverTick = false;

	Direction = CreateDefaultSubobject<UArrowComponent>(TEXT("Direction"));
	Direction->ArrowColor = FColor(80, 190, 255);
	Direction->ArrowSize = 1.5f;
	Direction->bIsScreenSizeScaled = true;
	SetRootComponent(Direction);

	WhiteNoise = CreateDefaultSubobject<UTVWhiteNoiseComponent>(TEXT("WhiteNoise"));
	WhiteNoise->SetupAttachment(Direction);
}
