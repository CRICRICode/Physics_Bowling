// Copyright Epic Games, Inc. All Rights Reserved.

#include "BowlingBall.h"

#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

ABowlingBall::ABowlingBall()
{
	PrimaryActorTick.bCanEverTick = true;

	BallMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BallMesh"));
	SetRootComponent(BallMesh);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereMesh.Succeeded())
	{
		BallMesh->SetStaticMesh(SphereMesh.Object);
	}

	BallMesh->SetRelativeScale3D(FVector(0.22f));
	BallMesh->SetCollisionProfileName(TEXT("PhysicsActor"));
	BallMesh->SetSimulatePhysics(false);
	BallMesh->SetEnableGravity(true);
	BallMesh->SetLinearDamping(0.10f);
	BallMesh->SetAngularDamping(0.08f);
	BallMesh->BodyInstance.bUseCCD = true;

	BallPhysicsMaterial = CreateDefaultSubobject<UPhysicalMaterial>(TEXT("BallPhysicsMaterial"));
	BallPhysicsMaterial->Friction = 0.42f;
	BallPhysicsMaterial->Restitution = 0.04f;

	static ConstructorHelpers::FObjectFinder<USoundBase> LaunchSoundAsset(TEXT("/Game/Sound/Bowling_Ball_1.Bowling_Ball_1"));
	if (LaunchSoundAsset.Succeeded())
	{
		LaunchSound = LaunchSoundAsset.Object;
	}

	static ConstructorHelpers::FObjectFinderOptional<USoundBase> RollingSoundAsset(TEXT("/Game/Sound/Bowling_Ball_2.Bowling_Ball_2"));
	RollingSound = RollingSoundAsset.Get();
	if (!RollingSound)
	{
		static ConstructorHelpers::FObjectFinder<USoundBase> LegacyRollingSoundAsset(TEXT("/Game/Sound/Bowling_Ball.Bowling_Ball"));
		if (LegacyRollingSoundAsset.Succeeded())
		{
			RollingSound = LegacyRollingSoundAsset.Object;
		}
	}
}

void ABowlingBall::BeginPlay()
{
	Super::BeginPlay();

	BallMesh->SetPhysMaterialOverride(BallPhysicsMaterial);
	BallMesh->SetMassOverrideInKg(NAME_None, fBallMassKg, true);
}

void ABowlingBall::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bHasBeenLaunched)
	{
		if (IsBallMoving())
		{
			if (bLaunchSoundFinished && (!ActiveBallAudio || !ActiveBallAudio->IsPlaying()))
			{
				StartRollingAudio();
			}
		}
		else if (ActiveBallAudio)
		{
			ActiveBallAudio->Stop();
			ActiveBallAudio = nullptr;
		}
	}

	if (!bHasBeenLaunched || FMath::IsNearlyZero(fActiveSpin01, 0.02f) || !BallMesh->IsSimulatingPhysics())
	{
		return;
	}

	fHookAge += DeltaSeconds;
	if (fHookAge > fMaxHookTime)
	{
		return;
	}

	FVector vVelocity = BallMesh->GetPhysicsLinearVelocity();
	vVelocity.Z = 0.0f;

	const float fSpeed = vVelocity.Size();
	if (fSpeed < fMinHookSpeed)
	{
		return;
	}

	const FVector vForward = vVelocity.GetSafeNormal();
	const FVector vRight = FVector::CrossProduct(FVector::UpVector, vForward).GetSafeNormal();
	const float fHookFade = 1.0f - FMath::Clamp(fHookAge / fMaxHookTime, 0.0f, 1.0f);
	const float fHookForce = FMath::Clamp(fSpeed * fHookForcePerSpeed * FMath::Abs(fActiveSpin01) * fHookFade, 0.0f, fMaxHookForce);
	const float fHookImpulse = fHookForce * DeltaSeconds;

	BallMesh->AddImpulse(vRight * FMath::Sign(fActiveSpin01) * fHookImpulse, NAME_None, false);
}

void ABowlingBall::PrepareForThrow(const FVector& vLocation, const FRotator& rRotation)
{
	StopBall();

	SetActorLocationAndRotation(vLocation, rRotation, false, nullptr, ETeleportType::TeleportPhysics);
	BallMesh->SetSimulatePhysics(false);
	bHasBeenLaunched = false;
	fActiveSpin01 = 0.0f;
	fHookAge = 0.0f;
}

void ABowlingBall::LaunchBall(const FVector& vDirection, float fPower01, float fSpin01)
{
	FVector vFlatDirection(vDirection.X, vDirection.Y, 0.0f);
	vFlatDirection = vFlatDirection.GetSafeNormal();
	if (vFlatDirection.IsNearlyZero())
	{
		vFlatDirection = FVector::ForwardVector;
	}

	const float fClampedPower = FMath::Clamp(fPower01, 0.0f, 1.0f);
	fActiveSpin01 = FMath::Clamp(fSpin01, -1.0f, 1.0f);
	fHookAge = 0.0f;
	bHasBeenLaunched = true;
	bLaunchSoundFinished = false;
	bPlayingLaunchSound = false;

	BallMesh->SetSimulatePhysics(true);
	BallMesh->WakeAllRigidBodies();

	const float fLaunchImpulse = FMath::Lerp(fMinLaunchImpulse, fMaxLaunchImpulse, fClampedPower);
	BallMesh->AddImpulse(vFlatDirection * fLaunchImpulse, NAME_None, false);

	const FVector vRollAxis = FVector::CrossProduct(FVector::UpVector, vFlatDirection).GetSafeNormal();
	BallMesh->AddAngularImpulseInRadians(vRollAxis * fForwardRollAngularImpulse * fClampedPower, NAME_None, false);
	BallMesh->AddAngularImpulseInRadians(vFlatDirection * fMaxSpinAngularImpulse * fActiveSpin01, NAME_None, false);

	StartLaunchAudio();
}

void ABowlingBall::StartLaunchAudio()
{
	if (ActiveBallAudio)
	{
		return;
	}

	bPlayingLaunchSound = true;
	if (!LaunchSound)
	{
		bPlayingLaunchSound = false;
		bLaunchSoundFinished = true;
		StartRollingAudio();
		return;
	}

	SpawnBallAudio(LaunchSound);
}

void ABowlingBall::StartRollingAudio()
{
	if (!bHasBeenLaunched || !IsBallMoving() || ActiveBallAudio || !RollingSound)
	{
		return;
	}

	bPlayingLaunchSound = false;
	SpawnBallAudio(RollingSound);
}

void ABowlingBall::SpawnBallAudio(USoundBase* SoundToPlay)
{
	if (!SoundToPlay || ActiveBallAudio)
	{
		return;
	}

	ActiveBallAudio = UGameplayStatics::SpawnSoundAttached(
		SoundToPlay,
		BallMesh,
		NAME_None,
		FVector::ZeroVector,
		FRotator::ZeroRotator,
		EAttachLocation::KeepRelativeOffset,
		true,
		1.0f,
		1.0f,
		0.0f,
		nullptr,
		nullptr,
		false);

	if (ActiveBallAudio)
	{
		ActiveBallAudio->OnAudioFinished.AddUniqueDynamic(this, &ABowlingBall::HandleBallAudioFinished);
	}
}

void ABowlingBall::HandleBallAudioFinished()
{
	ActiveBallAudio = nullptr;
	if (bPlayingLaunchSound)
	{
		bPlayingLaunchSound = false;
		bLaunchSoundFinished = true;
	}

	if (bHasBeenLaunched && IsBallMoving())
	{
		StartRollingAudio();
	}
}

void ABowlingBall::StopBall()
{
	bHasBeenLaunched = false;
	bLaunchSoundFinished = false;
	bPlayingLaunchSound = false;

	if (ActiveBallAudio)
	{
		ActiveBallAudio->Stop();
		ActiveBallAudio = nullptr;
	}

	if (BallMesh->IsSimulatingPhysics())
	{
		BallMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
		BallMesh->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
		BallMesh->PutRigidBodyToSleep();
	}
}

bool ABowlingBall::IsBallMoving() const
{
	if (!BallMesh->IsSimulatingPhysics())
	{
		return false;
	}

	return BallMesh->GetPhysicsLinearVelocity().SizeSquared() > FMath::Square(8.0f)
		|| BallMesh->GetPhysicsAngularVelocityInRadians().SizeSquared() > FMath::Square(0.6f);
}
