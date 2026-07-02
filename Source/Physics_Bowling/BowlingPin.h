// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BowlingPin.generated.h"

class UPhysicalMaterial;
class UStaticMeshComponent;

UCLASS(Blueprintable, BlueprintType)
class PHYSICS_BOWLING_API ABowlingPin : public AActor
{
	GENERATED_BODY()

public:
	ABowlingPin();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Bowling|Pin")
	void ResetPin(const FVector& vLocation, const FRotator& rRotation);

	UFUNCTION(BlueprintCallable, Category = "Bowling|Pin")
	void ResetPinOnSurface(const FVector& vPlanarLocation, const FRotator& rRotation, float fSurfaceWorldZ);

	UFUNCTION(BlueprintCallable, Category = "Bowling|Pin")
	void MarkOutOfPlay(const FVector& vStorageLocation);

	UFUNCTION(BlueprintPure, Category = "Bowling|Pin")
	bool IsKnockedDown() const;

	UFUNCTION(BlueprintPure, Category = "Bowling|Pin")
	bool IsOutOfPlay() const { return bIsOutOfPlay; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<UStaticMeshComponent> PinVisual;

	UPROPERTY()
	TObjectPtr<UPhysicalMaterial> PinPhysicsMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics")
	float fPinMassKg = 1.55f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics")
	float fCenterOfMassZOffset = -7.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics")
	float fRestingAngularDamping = 0.35f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics")
	float fRestingSurfaceClearance = 0.4f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics")
	bool bStartAsleep = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics")
	float fKnockdownUpDotThreshold = 0.72f;

private:
	void RestorePinForPlay();
	void SnapBaseToSurface(float fSurfaceWorldZ);
	void ConfigurePhysicsBody();
	void PutPinToRest();

	FVector vInitialLocation = FVector::ZeroVector;
	FRotator rInitialRotation = FRotator::ZeroRotator;
	bool bIsOutOfPlay = false;
};
