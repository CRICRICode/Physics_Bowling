// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BowlingBall.generated.h"

class UPhysicalMaterial;
class UAudioComponent;
class USoundBase;
class UStaticMeshComponent;

UCLASS(Blueprintable, BlueprintType)
class PHYSICS_BOWLING_API ABowlingBall : public AActor
{
	GENERATED_BODY()

public:
	ABowlingBall();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "Bowling|Ball")
	void PrepareForThrow(const FVector& vLocation, const FRotator& rRotation);

	UFUNCTION(BlueprintCallable, Category = "Bowling|Ball")
	void LaunchBall(const FVector& vDirection, float fPower01, float fSpin01);

	UFUNCTION(BlueprintCallable, Category = "Bowling|Ball")
	void StopBall();

	UFUNCTION(BlueprintPure, Category = "Bowling|Ball")
	bool IsBallMoving() const;

	UFUNCTION(BlueprintPure, Category = "Bowling|Ball")
	float GetActiveSpin() const { return fActiveSpin01; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<UStaticMeshComponent> BallMesh;

	UPROPERTY()
	TObjectPtr<UPhysicalMaterial> BallPhysicsMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics")
	float fBallMassKg = 7.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics", meta = (ClampMin = "0.0"))
	float fMinLaunchImpulse = 4200.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics", meta = (ClampMin = "0.0"))
	float fMaxLaunchImpulse = 9000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics", meta = (ClampMin = "0.0"))
	float fForwardRollAngularImpulse = 22000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics", meta = (ClampMin = "0.0"))
	float fMaxSpinAngularImpulse = 13000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics", meta = (ClampMin = "0.0"))
	float fHookForcePerSpeed = 5.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics", meta = (ClampMin = "0.0"))
	float fMaxHookForce = 7000.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics", meta = (ClampMin = "0.0"))
	float fMaxHookTime = 2.4f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Physics", meta = (ClampMin = "0.0"))
	float fMinHookSpeed = 120.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Audio")
	TObjectPtr<USoundBase> LaunchSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Audio")
	TObjectPtr<USoundBase> RollingSound;

private:
	void StartLaunchAudio();
	void StartRollingAudio();
	void SpawnBallAudio(USoundBase* SoundToPlay);

	UFUNCTION()
	void HandleBallAudioFinished();

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ActiveBallAudio;

	bool bHasBeenLaunched = false;
	bool bLaunchSoundFinished = false;
	bool bPlayingLaunchSound = false;
	float fActiveSpin01 = 0.0f;
	float fHookAge = 0.0f;
};
