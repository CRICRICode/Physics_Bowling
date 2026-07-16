// Copyright Epic Games, Inc. All Rights Reserved.

#include "BowlingPin.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

ABowlingPin::ABowlingPin()
{
	PrimaryActorTick.bCanEverTick = true;

	PinPhysicsMaterial = CreateDefaultSubobject<UPhysicalMaterial>(TEXT("PinPhysicsMaterial"));
	PinPhysicsMaterial->Friction = 0.82f;
	PinPhysicsMaterial->Restitution = 0.08f;

	PinVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PinVisual"));
	SetRootComponent(PinVisual);
	PinVisual->SetCollisionProfileName(TEXT("PhysicsActor"));
	PinVisual->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PinVisual->SetSimulatePhysics(false);
	PinVisual->SetLinearDamping(0.08f);
	PinVisual->SetAngularDamping(fRestingAngularDamping);
	PinVisual->SetRelativeScale3D(FVector(0.13f, 0.13f, 0.48f));
	PinVisual->BodyInstance.bUseCCD = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		PinVisual->SetStaticMesh(CylinderMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> PinFallSoundAsset(TEXT("/Game/Sound/Pin_Fall.Pin_Fall"));
	if (PinFallSoundAsset.Succeeded())
	{
		PinFallSound = PinFallSoundAsset.Object;
	}
}

void ABowlingPin::BeginPlay()
{
	Super::BeginPlay();

	vInitialLocation = GetActorLocation();
	rInitialRotation = GetActorRotation();
	ConfigurePhysicsBody();
	PutPinToRest();
}

void ABowlingPin::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bIsOutOfPlay || bHasPlayedFallSound || !PinFallSound)
	{
		return;
	}

	const float fUpDot = FVector::DotProduct(GetActorUpVector(), FVector::UpVector);
	if (fUpDot < fKnockdownUpDotThreshold)
	{
		// Ogni birillo genera una propria istanza audio, quindi piu cadute possono sovrapporsi.
		UGameplayStatics::PlaySoundAtLocation(this, PinFallSound, PinVisual->GetComponentLocation());
		bHasPlayedFallSound = true;
	}
}

void ABowlingPin::ResetPin(const FVector& vLocation, const FRotator& rRotation)
{
	RestorePinForPlay();
	SetActorLocationAndRotation(vLocation, rRotation, false, nullptr, ETeleportType::TeleportPhysics);
	ConfigurePhysicsBody();
	PutPinToRest();

	vInitialLocation = vLocation;
	rInitialRotation = rRotation;
}

void ABowlingPin::ResetPinOnSurface(const FVector& vPlanarLocation, const FRotator& rRotation, float fSurfaceWorldZ)
{
	RestorePinForPlay();

	FVector vTargetLocation = vPlanarLocation;
	vTargetLocation.Z = fSurfaceWorldZ;
	SetActorLocationAndRotation(vTargetLocation, rRotation, false, nullptr, ETeleportType::TeleportPhysics);
	SnapBaseToSurface(fSurfaceWorldZ);
	ConfigurePhysicsBody();
	PutPinToRest();

	vInitialLocation = GetActorLocation();
	rInitialRotation = rRotation;
}

void ABowlingPin::MarkOutOfPlay(const FVector& vStorageLocation)
{
	bIsOutOfPlay = true;
	PinVisual->SetSimulatePhysics(false);
	PinVisual->SetPhysicsLinearVelocity(FVector::ZeroVector);
	PinVisual->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	PinVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
	SetActorLocation(vStorageLocation, false, nullptr, ETeleportType::TeleportPhysics);
}

void ABowlingPin::RestorePinForPlay()
{
	bIsOutOfPlay = false;
	bHasPlayedFallSound = false;
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);

	PinVisual->SetSimulatePhysics(false);
	PinVisual->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PinVisual->SetCollisionProfileName(TEXT("PhysicsActor"));
}

void ABowlingPin::SnapBaseToSurface(float fSurfaceWorldZ)
{
	const FBox vVisualBox = PinVisual->Bounds.GetBox();
	if (!vVisualBox.IsValid)
	{
		return;
	}

	const float fWantedBottomZ = fSurfaceWorldZ + fRestingSurfaceClearance;
	const float fZCorrection = fWantedBottomZ - vVisualBox.Min.Z;
	if (!FMath::IsNearlyZero(fZCorrection, 0.01f))
	{
		AddActorWorldOffset(FVector(0.0f, 0.0f, fZCorrection), false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void ABowlingPin::ConfigurePhysicsBody()
{
	PinVisual->SetCollisionProfileName(TEXT("PhysicsActor"));
	PinVisual->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PinVisual->SetPhysMaterialOverride(PinPhysicsMaterial);
	PinVisual->SetLinearDamping(0.08f);
	PinVisual->SetAngularDamping(fRestingAngularDamping);
	PinVisual->SetMassOverrideInKg(NAME_None, fPinMassKg, true);
	PinVisual->SetSimulatePhysics(true);
	PinVisual->SetCenterOfMass(FVector(0.0f, 0.0f, fCenterOfMassZOffset));
}

void ABowlingPin::PutPinToRest()
{
	PinVisual->SetPhysicsLinearVelocity(FVector::ZeroVector);
	PinVisual->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);

	if (bStartAsleep)
	{
		PinVisual->PutRigidBodyToSleep();
	}
}

bool ABowlingPin::IsKnockedDown() const
{
	if (bIsOutOfPlay)
	{
		return true;
	}

	const float fUpDot = FVector::DotProduct(GetActorUpVector(), FVector::UpVector);
	const bool bTiltedEnough = fUpDot < fKnockdownUpDotThreshold;
	const bool bMovedEnough = FVector::DistSquared2D(GetActorLocation(), vInitialLocation) > FMath::Square(18.0f);

	return bTiltedEnough || bMovedEnough;
}
