// Copyright Epic Games, Inc. All Rights Reserved.

#include "TVWhiteNoiseComponent.h"

#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

UTVWhiteNoiseComponent::UTVWhiteNoiseComponent()
{
	bAutoActivate = false;
	bAutoDestroy = false;
	bAllowSpatialization = true;

	static ConstructorHelpers::FObjectFinder<USoundBase> WhiteNoiseAsset(TEXT("/Game/Sound/TV_WhiteNoise.TV_WhiteNoise"));
	if (WhiteNoiseAsset.Succeeded())
	{
		SetSound(WhiteNoiseAsset.Object);
	}

	FSoundAttenuationSettings Settings;
	Settings.bAttenuate = true;
	Settings.bSpatialize = true;
	Settings.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound;
	Settings.AttenuationShape = EAttenuationShape::Cone;
	Settings.AttenuationShapeExtents = FVector(120.0f, 65.0f, 25.0f);
	Settings.FalloffDistance = 900.0f;
	Settings.ConeOffset = 5.0f;
	Settings.bEnableOcclusion = true;
	Settings.OcclusionTraceChannel = ECC_Visibility;
	Settings.OcclusionLowPassFilterFrequency = 1800.0f;
	Settings.OcclusionVolumeAttenuation = 0.35f;
	AdjustAttenuation(Settings);
}

void UTVWhiteNoiseComponent::BeginPlay()
{
	Super::BeginPlay();

	OnAudioFinished.AddUniqueDynamic(this, &UTVWhiteNoiseComponent::RestartWhiteNoise);
	if (Sound)
	{
		Play();
	}
}

void UTVWhiteNoiseComponent::RestartWhiteNoise()
{
	if (Sound && GetOwner() && !GetOwner()->IsActorBeingDestroyed())
	{
		Play();
	}
}
