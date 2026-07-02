// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "BowlingTypes.h"
#include "GameFramework/Pawn.h"
#include "BowlingPlayerPawn.generated.h"

class ABowlingAlley;
class ABowlingBall;
class ABowlingHUD;
class UCameraComponent;
class USceneComponent;
class USpringArmComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable, BlueprintType)
class PHYSICS_BOWLING_API ABowlingPlayerPawn : public APawn
{
	GENERATED_BODY()

public:
	ABowlingPlayerPawn();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<UStaticMeshComponent> AimGuideBody;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bowling|Ball")
	TSubclassOf<ABowlingBall> BallClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bowling|Editor")
	bool bAlignToGameplayAlley = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bowling|Aim")
	float fLaneOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bowling|Aim")
	float fAimYawDegrees = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Aim")
	float fMaxLaneOffset = 42.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Aim")
	float fLaneMoveSpeed = 58.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Aim")
	float fMaxAimYawDegrees = 18.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Aim")
	float fAimRotateSpeed = 42.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Throw")
	float fBallStartX = -135.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Throw")
	float fBallStartZ = 11.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Throw")
	float fPlayfieldZ = 220.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Throw")
	float fMinimumReleaseSpeed = 8.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Throw")
	float fMaximumReleaseSpeed = 70.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Throw")
	float fMouseSpeedForMaxSpin = 75.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Throw")
	float fMouseDistanceForMaxSpin = 80.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Throw")
	float fReleaseSampleWindow = 0.16f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Throw")
	float fPeakReleaseSpeedWeight = 0.65f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Throw")
	float fMouseForwardSign = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Turn")
	float fAutoResetDelay = 0.75f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Turn")
	float fShortThrowResetDelay = 0.80f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Turn")
	float fMinimumThrowResolveX = 1450.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Turn")
	float fMaxThrowResolveTime = 8.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Turn")
	float fMaxIncompleteThrowTime = 12.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Turn")
	float fBallOutOfPlayX = 1880.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling|Rules")
	int32 iFramesPerSet = 10;

private:
	struct FMouseDragSample
	{
		float fAge = 0.0f;
		float fForwardDelta = 0.0f;
		float fSideDelta = 0.0f;
		float fDeltaTime = 0.0f;
	};

	void AdjustAim(float fValue);
	void HandleMouseX(float fValue);
	void HandleMouseY(float fValue);
	void StartThrowDrag();
	void ReleaseThrowDrag();
	void ToggleAdjustmentMode();
	void ResetBallForNextThrow();
	void ResetPins();
	void ResolveCompletedThrow();
	void ResetIncompleteThrow();
	void AdvanceToNextFrame(const FString& sResultMessage);
	void EnsureBallExists();
	void CacheHelpers();
	void AlignToAlley();
	void UpdateAimGuide();
	void UpdateHudStatus() const;
	void AddDragSample(float DeltaSeconds);

	FVector GetBallStartLocation() const;
	FVector GetShotDirection() const;
	float GetBallLaneX() const;
	bool HasBallReachedResolveArea() const;
	bool HasBallLeftLaneEnd() const;
	FString GetModeLabel() const;

	UPROPERTY()
	TObjectPtr<ABowlingBall> CurrentBall;

	UPROPERTY()
	TObjectPtr<ABowlingAlley> CachedAlley;

	UPROPERTY()
	TObjectPtr<ABowlingHUD> CachedHUD;

	EBowlingAdjustmentMode eAdjustmentMode = EBowlingAdjustmentMode::LanePosition;
	TArray<FMouseDragSample> aRecentDragSamples;

	bool bIsDraggingThrow = false;
	bool bWaitingForAutoReset = false;
	bool bHasAlignedToAlley = false;
	float fAdjustAxis = 0.0f;
	float fMouseDeltaXThisFrame = 0.0f;
	float fMouseDeltaYThisFrame = 0.0f;
	float fAccumulatedForwardDrag = 0.0f;
	float fAccumulatedSideDrag = 0.0f;
	float fAutoResetTimer = 0.0f;
	float fThrowElapsedTimer = 0.0f;
	float fFarthestBallLaneXThisThrow = 0.0f;
	int32 iCurrentSet = 1;
	int32 iCurrentFrame = 1;
	int32 iThrowInFrame = 1;
	int32 iFirstThrowPins = 0;
	int32 iSetScore = 0;
};
