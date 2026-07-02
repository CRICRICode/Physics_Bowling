// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BowlingPin.generated.h"

class UCapsuleComponent;
class UPhysicalMaterial;
class UStaticMeshComponent;

UCLASS()
class PHYSICS_BOWLING_API ABowlingPin : public AActor
{
	GENERATED_BODY()

public:
	ABowlingPin();

	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Bowling|Pin")
	void ResetPin(const FVector& vLocation, const FRotator& rRotation);

	UFUNCTION(BlueprintCallable, Category = "Bowling|Pin")
	void MarkOutOfPlay(const FVector& vStorageLocation);

	UFUNCTION(BlueprintPure, Category = "Bowling|Pin")
	bool IsKnockedDown() const;

	UFUNCTION(BlueprintPure, Category = "Bowling|Pin")
	bool IsOutOfPlay() const { return bIsOutOfPlay; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<UCapsuleComponent> PinCollision;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<UStaticMeshComponent> PinVisual;

	UPROPERTY()
	TObjectPtr<UPhysicalMaterial> PinPhysicsMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics")
	float fPinMassKg = 1.55f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics")
	float fKnockdownUpDotThreshold = 0.72f;

private:
	FVector vInitialLocation = FVector::ZeroVector;
	FRotator rInitialRotation = FRotator::ZeroRotator;
	bool bIsOutOfPlay = false;
};
