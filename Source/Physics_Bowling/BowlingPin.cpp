// Copyright Epic Games, Inc. All Rights Reserved.

#include "BowlingPin.h"

#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "UObject/ConstructorHelpers.h"

ABowlingPin::ABowlingPin()
{
	PrimaryActorTick.bCanEverTick = false;

	PinCollision = CreateDefaultSubobject<UCapsuleComponent>(TEXT("PinCollision"));
	SetRootComponent(PinCollision);
	PinCollision->InitCapsuleSize(7.0f, 24.0f);
	PinCollision->SetCollisionProfileName(TEXT("PhysicsActor"));
	PinCollision->SetSimulatePhysics(true);
	PinCollision->SetLinearDamping(0.08f);
	PinCollision->SetAngularDamping(0.12f);
	PinCollision->SetMassOverrideInKg(NAME_None, fPinMassKg, true);
	PinCollision->BodyInstance.bUseCCD = true;

	PinPhysicsMaterial = CreateDefaultSubobject<UPhysicalMaterial>(TEXT("PinPhysicsMaterial"));
	PinPhysicsMaterial->Friction = 0.55f;
	PinPhysicsMaterial->Restitution = 0.18f;
	PinCollision->SetPhysMaterialOverride(PinPhysicsMaterial);

	PinVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PinVisual"));
	PinVisual->SetupAttachment(PinCollision);
	PinVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PinVisual->SetRelativeScale3D(FVector(0.13f, 0.13f, 0.48f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		PinVisual->SetStaticMesh(CylinderMesh.Object);
	}
}

void ABowlingPin::BeginPlay()
{
	Super::BeginPlay();

	vInitialLocation = GetActorLocation();
	rInitialRotation = GetActorRotation();
	PinCollision->SetMassOverrideInKg(NAME_None, fPinMassKg, true);
}

void ABowlingPin::ResetPin(const FVector& vLocation, const FRotator& rRotation)
{
	bIsOutOfPlay = false;
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);

	PinCollision->SetSimulatePhysics(false);
	PinCollision->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	PinCollision->SetCollisionProfileName(TEXT("PhysicsActor"));
	SetActorLocationAndRotation(vLocation, rRotation, false, nullptr, ETeleportType::TeleportPhysics);
	PinCollision->SetSimulatePhysics(true);
	PinCollision->SetPhysicsLinearVelocity(FVector::ZeroVector);
	PinCollision->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	PinCollision->WakeAllRigidBodies();

	vInitialLocation = vLocation;
	rInitialRotation = rRotation;
}

void ABowlingPin::MarkOutOfPlay(const FVector& vStorageLocation)
{
	bIsOutOfPlay = true;
	PinCollision->SetSimulatePhysics(false);
	PinCollision->SetPhysicsLinearVelocity(FVector::ZeroVector);
	PinCollision->SetPhysicsAngularVelocityInRadians(FVector::ZeroVector);
	PinCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetActorEnableCollision(false);
	SetActorHiddenInGame(true);
	SetActorLocation(vStorageLocation, false, nullptr, ETeleportType::TeleportPhysics);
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
