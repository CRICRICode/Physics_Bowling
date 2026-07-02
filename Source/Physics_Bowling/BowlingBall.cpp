// Copyright Epic Games, Inc. All Rights Reserved.

#include "BowlingBall.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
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
	BallMesh->SetMassOverrideInKg(NAME_None, fBallMassKg, true);
	BallMesh->BodyInstance.bUseCCD = true;

	BallPhysicsMaterial = CreateDefaultSubobject<UPhysicalMaterial>(TEXT("BallPhysicsMaterial"));
	BallPhysicsMaterial->Friction = 0.42f;
	BallPhysicsMaterial->Restitution = 0.04f;
	BallMesh->SetPhysMaterialOverride(BallPhysicsMaterial);
}

void ABowlingBall::BeginPlay()
{
	Super::BeginPlay();

	BallMesh->SetMassOverrideInKg(NAME_None, fBallMassKg, true);
}

void ABowlingBall::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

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

	BallMesh->SetSimulatePhysics(true);
	BallMesh->WakeAllRigidBodies();

	const float fLaunchImpulse = FMath::Lerp(fMinLaunchImpulse, fMaxLaunchImpulse, fClampedPower);
	BallMesh->AddImpulse(vFlatDirection * fLaunchImpulse, NAME_None, false);

	const FVector vRollAxis = FVector::CrossProduct(FVector::UpVector, vFlatDirection).GetSafeNormal();
	BallMesh->AddAngularImpulseInRadians(vRollAxis * fForwardRollAngularImpulse * fClampedPower, NAME_None, false);
	BallMesh->AddAngularImpulseInRadians(vFlatDirection * fMaxSpinAngularImpulse * fActiveSpin01, NAME_None, false);
}

void ABowlingBall::StopBall()
{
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
