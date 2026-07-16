// Copyright Epic Games, Inc. All Rights Reserved.

#include "BowlingPlayerPawn.h"

#include "BowlingAlley.h"
#include "BowlingBall.h"
#include "BowlingHUD.h"
#include "Camera/CameraComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/ConstructorHelpers.h"

ABowlingPlayerPawn::ABowlingPlayerPawn()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessPlayer = EAutoReceiveInput::Player0;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(SceneRoot);
	CameraBoom->TargetArmLength = 240.0f;
	CameraBoom->SetRelativeLocation(FVector(-60.0f, 0.0f, 96.0f));
	CameraBoom->SetRelativeRotation(FRotator(-8.0f, 0.0f, 0.0f));
	CameraBoom->bDoCollisionTest = false;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(CameraBoom);
	Camera->FieldOfView = 72.0f;

	AimGuideBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AimGuideBody"));
	AimGuideBody->SetupAttachment(SceneRoot);
	AimGuideBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AimGuideBody->SetRelativeScale3D(FVector(2.5f, 0.035f, 0.015f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		AimGuideBody->SetStaticMesh(CubeMesh.Object);
	}

	BallClass = ABowlingBall::StaticClass();
}

void ABowlingPlayerPawn::BeginPlay()
{
	Super::BeginPlay();

	CacheHelpers();
	AlignToAlley();
	EnsureBallExists();
	ResetBallForNextThrow();

	if (APlayerController* pPlayerController = Cast<APlayerController>(GetController()))
	{
		pPlayerController->bShowMouseCursor = true;
		pPlayerController->bEnableClickEvents = true;
		pPlayerController->bEnableMouseOverEvents = true;
	}
}

void ABowlingPlayerPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("BowlingAdjustAim"), this, &ABowlingPlayerPawn::AdjustAim);
	PlayerInputComponent->BindAxis(TEXT("BowlingMouseX"), this, &ABowlingPlayerPawn::HandleMouseX);
	PlayerInputComponent->BindAxis(TEXT("BowlingMouseY"), this, &ABowlingPlayerPawn::HandleMouseY);
	PlayerInputComponent->BindAction(TEXT("BowlingThrow"), IE_Pressed, this, &ABowlingPlayerPawn::StartThrowDrag);
	PlayerInputComponent->BindAction(TEXT("BowlingThrow"), IE_Released, this, &ABowlingPlayerPawn::ReleaseThrowDrag);
	PlayerInputComponent->BindAction(TEXT("BowlingToggleMode"), IE_Pressed, this, &ABowlingPlayerPawn::ToggleAdjustmentMode);
	PlayerInputComponent->BindAction(TEXT("BowlingResetBall"), IE_Pressed, this, &ABowlingPlayerPawn::ResetBallForNextThrow);
	PlayerInputComponent->BindAction(TEXT("BowlingResetPins"), IE_Pressed, this, &ABowlingPlayerPawn::ResetPins);
}

void ABowlingPlayerPawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!CachedHUD || !CachedAlley)
	{
		CacheHelpers();
	}

	if (CachedAlley && !bHasAlignedToAlley && !bWaitingForAutoReset)
	{
		AlignToAlley();
		ResetBallForNextThrow();
	}

	if (!bWaitingForAutoReset && !FMath::IsNearlyZero(fAdjustAxis))
	{
		if (eAdjustmentMode == EBowlingAdjustmentMode::LanePosition)
		{
			fLaneOffset = FMath::Clamp(fLaneOffset + (fAdjustAxis * fLaneMoveSpeed * DeltaSeconds), -fMaxLaneOffset, fMaxLaneOffset);
			if (CurrentBall && !CurrentBall->IsBallMoving() && !bWaitingForAutoReset)
			{
				CurrentBall->PrepareForThrow(GetBallStartLocation(), GetShotDirection().Rotation());
			}
		}
		else
		{
			fAimYawDegrees = FMath::Clamp(fAimYawDegrees + (fAdjustAxis * fAimRotateSpeed * DeltaSeconds), -fMaxAimYawDegrees, fMaxAimYawDegrees);
		}
	}

	if (bIsDraggingThrow)
	{
		AddDragSample(DeltaSeconds);
	}

	if (bWaitingForAutoReset && CurrentBall)
	{
		fThrowElapsedTimer += DeltaSeconds;
		fFarthestBallLaneXThisThrow = FMath::Max(fFarthestBallLaneXThisThrow, GetBallLaneX());

		const bool bBallStopped = !CurrentBall->IsBallMoving();
		const bool bBallPastDeck = HasBallLeftLaneEnd();
		const bool bBallReachedResolveArea = HasBallReachedResolveArea();
		if (bBallPastDeck || (bBallStopped && bBallReachedResolveArea))
		{
			fAutoResetTimer += DeltaSeconds;

			if (fAutoResetTimer >= fAutoResetDelay || fThrowElapsedTimer >= fMaxThrowResolveTime)
			{
				ResolveCompletedThrow();
			}
		}
		else if (bBallReachedResolveArea && fThrowElapsedTimer >= fMaxThrowResolveTime)
		{
			ResolveCompletedThrow();
		}
		else if (bBallStopped || fThrowElapsedTimer >= fMaxIncompleteThrowTime)
		{
			fAutoResetTimer += DeltaSeconds;

			if (fAutoResetTimer >= fShortThrowResetDelay)
			{
				ResetIncompleteThrow();
			}
		}
		else
		{
			fAutoResetTimer = 0.0f;
		}
	}

	fMouseDeltaXThisFrame = 0.0f;
	fMouseDeltaYThisFrame = 0.0f;

	UpdateAimGuide();
	UpdateHudStatus();
}

void ABowlingPlayerPawn::AdjustAim(float fValue)
{
	fAdjustAxis = fValue;
}

void ABowlingPlayerPawn::HandleMouseX(float fValue)
{
	if (bIsDraggingThrow)
	{
		fMouseDeltaXThisFrame += fValue;
	}
}

void ABowlingPlayerPawn::HandleMouseY(float fValue)
{
	if (bIsDraggingThrow)
	{
		fMouseDeltaYThisFrame += fValue;
	}
}

void ABowlingPlayerPawn::StartThrowDrag()
{
	if (!CurrentBall || bWaitingForAutoReset || CurrentBall->IsBallMoving())
	{
		return;
	}

	bIsDraggingThrow = true;
	aRecentDragSamples.Reset();
	fAccumulatedForwardDrag = 0.0f;
	fAccumulatedSideDrag = 0.0f;
	fMouseDeltaXThisFrame = 0.0f;
	fMouseDeltaYThisFrame = 0.0f;

	if (CachedHUD)
	{
		CachedHUD->ShowTemporaryMessage(TEXT("Tieni M1, fai un gesto in avanti e rilascia."), 1.2f, FLinearColor(0.75f, 0.95f, 1.0f));
	}
}

void ABowlingPlayerPawn::ReleaseThrowDrag()
{
	if (!bIsDraggingThrow || !CurrentBall)
	{
		return;
	}

	bIsDraggingThrow = false;

	float fRecentForwardTravel = 0.0f;
	float fRecentBackwardTravel = 0.0f;
	float fRecentSideDelta = 0.0f;
	float fRecentTime = 0.0f;
	float fPeakForwardSpeed = 0.0f;
	float fPeakBackwardSpeed = 0.0f;

	for (const FMouseDragSample& Sample : aRecentDragSamples)
	{
		const float fForwardSampleTravel = FMath::Max(Sample.fForwardDelta, 0.0f);
		const float fBackwardSampleTravel = FMath::Max(-Sample.fForwardDelta, 0.0f);
		fRecentForwardTravel += fForwardSampleTravel;
		fRecentBackwardTravel += fBackwardSampleTravel;
		fRecentSideDelta += Sample.fSideDelta;
		fRecentTime += Sample.fDeltaTime;

		if (Sample.fDeltaTime > KINDA_SMALL_NUMBER)
		{
			fPeakForwardSpeed = FMath::Max(fPeakForwardSpeed, fForwardSampleTravel / Sample.fDeltaTime);
			fPeakBackwardSpeed = FMath::Max(fPeakBackwardSpeed, fBackwardSampleTravel / Sample.fDeltaTime);
		}
	}

	const float fAverageForwardSpeed = fRecentTime > KINDA_SMALL_NUMBER ? fRecentForwardTravel / fRecentTime : 0.0f;
	const float fForwardReleaseSpeed = FMath::Max(fAverageForwardSpeed, fPeakForwardSpeed * fPeakReleaseSpeedWeight);
	const float fAverageBackwardSpeed = fRecentTime > KINDA_SMALL_NUMBER ? fRecentBackwardTravel / fRecentTime : 0.0f;
	const float fBackwardReleaseSpeed = FMath::Max(fAverageBackwardSpeed, fPeakBackwardSpeed * fPeakReleaseSpeedWeight);
	const float fSideReleaseSpeed = fRecentTime > KINDA_SMALL_NUMBER ? fRecentSideDelta / fRecentTime : 0.0f;

	if (fBackwardReleaseSpeed >= fMinimumReleaseSpeed && fBackwardReleaseSpeed > fForwardReleaseSpeed)
	{
		if (CachedHUD)
		{
			CachedHUD->ShowTemporaryMessage(TEXT("Gesto al contrario: spingi il mouse in avanti."), 2.0f, FLinearColor(1.0f, 0.35f, 0.22f));
		}
		return;
	}

	if (fForwardReleaseSpeed < fMinimumReleaseSpeed)
	{
		if (CachedHUD)
		{
			CachedHUD->ShowTemporaryMessage(TEXT("Spinta troppo lenta: prova un gesto piu deciso."), 2.0f, FLinearColor(1.0f, 0.35f, 0.22f));
		}
		return;
	}

	const float fPower01 = FMath::GetMappedRangeValueClamped(
		FVector2D(fMinimumReleaseSpeed, fMaximumReleaseSpeed),
		FVector2D(0.0f, 1.0f),
		fForwardReleaseSpeed);

	const float fSpinFromSpeed = fSideReleaseSpeed / fMouseSpeedForMaxSpin;
	const float fSpinFromDistance = fAccumulatedSideDrag / fMouseDistanceForMaxSpin;
	const float fSpin01 = FMath::Clamp((fSpinFromSpeed * 0.70f) + (fSpinFromDistance * 0.30f), -1.0f, 1.0f);

	CurrentBall->PrepareForThrow(GetBallStartLocation(), GetShotDirection().Rotation());
	CurrentBall->LaunchBall(GetShotDirection(), fPower01, fSpin01);

	bWaitingForAutoReset = true;
	fAutoResetTimer = 0.0f;
	fThrowElapsedTimer = 0.0f;
	fFarthestBallLaneXThisThrow = GetBallLaneX();

	if (AimGuideBody)
	{
		AimGuideBody->SetHiddenInGame(true);
	}

	if (CachedHUD)
	{
		const FString sSpinLabel = FMath::Abs(fSpin01) < 0.08f ? TEXT("neutro") : (fSpin01 > 0.0f ? TEXT("destra") : TEXT("sinistra"));
		CachedHUD->ShowTemporaryMessage(FString::Printf(TEXT("Lancio valido - potenza %d%%, effetto %s"), FMath::RoundToInt(fPower01 * 100.0f), *sSpinLabel), 2.2f, FLinearColor(0.40f, 1.0f, 0.45f));
	}
}

void ABowlingPlayerPawn::ToggleAdjustmentMode()
{
	eAdjustmentMode = eAdjustmentMode == EBowlingAdjustmentMode::LanePosition
		? EBowlingAdjustmentMode::ShotRotation
		: EBowlingAdjustmentMode::LanePosition;

	if (CachedHUD)
	{
		CachedHUD->ShowTemporaryMessage(FString::Printf(TEXT("Modalita: %s"), *GetModeLabel()), 1.3f, FLinearColor(0.75f, 0.95f, 1.0f));
	}
}

void ABowlingPlayerPawn::ResetBallForNextThrow()
{
	if (bWaitingForAutoReset)
	{
		return;
	}

	EnsureBallExists();

	if (CurrentBall)
	{
		CurrentBall->PrepareForThrow(GetBallStartLocation(), GetShotDirection().Rotation());
	}

	bIsDraggingThrow = false;
	bWaitingForAutoReset = false;
	fAutoResetTimer = 0.0f;
	fThrowElapsedTimer = 0.0f;
	fFarthestBallLaneXThisThrow = GetBallLaneX();
	aRecentDragSamples.Reset();
	UpdateAimGuide();
}

void ABowlingPlayerPawn::ResetPins()
{
	if (!CachedAlley)
	{
		CacheHelpers();
	}

	if (CachedAlley)
	{
		CachedAlley->ResetPins();
	}

	iThrowInFrame = 1;
	iFirstThrowPins = 0;
	bWaitingForAutoReset = false;
	fAutoResetTimer = 0.0f;
	fThrowElapsedTimer = 0.0f;
	ResetBallForNextThrow();

	if (CachedHUD)
	{
		CachedHUD->ShowTemporaryMessage(TEXT("Frame riavviato."), 1.4f, FLinearColor(0.75f, 0.95f, 1.0f));
	}
}

void ABowlingPlayerPawn::ResolveCompletedThrow()
{
	if (!CachedAlley)
	{
		CacheHelpers();
	}

	if (!CachedAlley)
	{
		bWaitingForAutoReset = false;
		fAutoResetTimer = 0.0f;
		fThrowElapsedTimer = 0.0f;
		ResetBallForNextThrow();
		return;
	}

	const int32 iTotalPins = FMath::Max(CachedAlley->GetTotalPinCount(), 10);
	const int32 iKnockedPins = FMath::Clamp(CachedAlley->CountKnockedPins(), 0, iTotalPins);

	bWaitingForAutoReset = false;
	fAutoResetTimer = 0.0f;
	fThrowElapsedTimer = 0.0f;

	if (iThrowInFrame == 1)
	{
		iFirstThrowPins = iKnockedPins;

		if (iFirstThrowPins >= iTotalPins)
		{
			iSetScore += iTotalPins;
			AdvanceToNextFrame(TEXT("Strike! Frame chiuso."));
			return;
		}

		CachedAlley->SweepKnockedPins();
		iThrowInFrame = 2;
		ResetBallForNextThrow();

		if (CachedHUD)
		{
			CachedHUD->ShowTemporaryMessage(FString::Printf(TEXT("Secondo tiro: prova lo spare. Birilli rimasti: %d"), CachedAlley->CountStandingPins()), 2.2f, FLinearColor(0.75f, 0.95f, 1.0f));
		}
		return;
	}

	const int32 iFramePins = FMath::Clamp(iKnockedPins, 0, iTotalPins);
	iSetScore += iFramePins;

	if (iFramePins >= iTotalPins)
	{
		AdvanceToNextFrame(TEXT("Spare! Frame chiuso."));
	}
	else
	{
		AdvanceToNextFrame(FString::Printf(TEXT("Frame chiuso: %d birilli."), iFramePins));
	}
}

void ABowlingPlayerPawn::ResetIncompleteThrow()
{
	bWaitingForAutoReset = false;
	fAutoResetTimer = 0.0f;
	fThrowElapsedTimer = 0.0f;
	ResetBallForNextThrow();

	if (CachedHUD)
	{
		CachedHUD->ShowTemporaryMessage(TEXT("Tiro corto: la palla non ha raggiunto i birilli. Riprova."), 2.4f, FLinearColor(1.0f, 0.70f, 0.25f));
	}
}

void ABowlingPlayerPawn::AdvanceToNextFrame(const FString& sResultMessage)
{
	FString sFullMessage = sResultMessage;

	if (iCurrentFrame >= iFramesPerSet)
	{
		const int32 iFinishedSet = iCurrentSet;
		const int32 iFinishedSetScore = iSetScore;
		++iCurrentSet;
		iCurrentFrame = 1;
		iSetScore = 0;
		sFullMessage = FString::Printf(TEXT("%s Set %d completato: %d punti. Nuovo set %d."), *sResultMessage, iFinishedSet, iFinishedSetScore, iCurrentSet);
	}
	else
	{
		++iCurrentFrame;
	}

	iThrowInFrame = 1;
	iFirstThrowPins = 0;

	if (CachedAlley)
	{
		CachedAlley->ResetPins();
	}

	ResetBallForNextThrow();

	if (CachedHUD)
	{
		CachedHUD->ShowTemporaryMessage(sFullMessage, 2.8f, FLinearColor(0.40f, 1.0f, 0.45f));
	}
}

void ABowlingPlayerPawn::EnsureBallExists()
{
	if (CurrentBall || !BallClass || !GetWorld())
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	CurrentBall = GetWorld()->SpawnActor<ABowlingBall>(BallClass, GetBallStartLocation(), GetShotDirection().Rotation(), SpawnParameters);
}

void ABowlingPlayerPawn::CacheHelpers()
{
	if (!GetWorld())
	{
		return;
	}

	if (APlayerController* pPlayerController = Cast<APlayerController>(GetController()))
	{
		CachedHUD = Cast<ABowlingHUD>(pPlayerController->GetHUD());
	}

	for (TActorIterator<ABowlingAlley> It(GetWorld()); It; ++It)
	{
		if (It->IsGameplayAlley())
		{
			CachedAlley = *It;
			break;
		}

		if (!CachedAlley)
		{
			CachedAlley = *It;
		}
	}

	if (!CurrentBall)
	{
		for (TActorIterator<ABowlingBall> It(GetWorld()); It; ++It)
		{
			CurrentBall = *It;
			break;
		}
	}
}

void ABowlingPlayerPawn::AlignToAlley()
{
	if (!bAlignToGameplayAlley)
	{
		bHasAlignedToAlley = true;
		return;
	}

	if (CachedAlley)
	{
		SetActorLocationAndRotation(CachedAlley->GetActorLocation(), CachedAlley->GetActorRotation());
		bHasAlignedToAlley = true;
		return;
	}

	SetActorLocationAndRotation(FVector(0.0f, 0.0f, fPlayfieldZ), FRotator::ZeroRotator);
	bHasAlignedToAlley = false;
}

void ABowlingPlayerPawn::UpdateAimGuide()
{
	if (!AimGuideBody)
	{
		return;
	}

	if (bWaitingForAutoReset)
	{
		AimGuideBody->SetHiddenInGame(true);
		return;
	}

	const FVector vDirection = GetShotDirection();
	const FVector vStart = GetBallStartLocation() + FVector(0.0f, 0.0f, 3.0f);
	const float fGuideLength = 250.0f;

	AimGuideBody->SetWorldLocation(vStart + (vDirection * (fGuideLength * 0.5f)));
	AimGuideBody->SetWorldRotation(vDirection.Rotation());
	AimGuideBody->SetWorldScale3D(FVector(fGuideLength / 100.0f, 0.035f, 0.015f));
	AimGuideBody->SetHiddenInGame(false);
}

void ABowlingPlayerPawn::UpdateHudStatus() const
{
	if (!CachedHUD)
	{
		return;
	}

	const int32 iKnockedPins = CachedAlley ? CachedAlley->CountKnockedPins() : 0;
	const int32 iStandingPins = CachedAlley ? CachedAlley->CountStandingPins() : 10;
	CachedHUD->SetStatusText(FString::Printf(
		TEXT("Set %d | Frame %d/%d | Tiro %d | Punti set %d | Caduti %d/10 | Rimasti %d\nA/D %s | R modalita | M1 lancia | Pos %.0f cm | Angolo %.1f gradi"),
		iCurrentSet,
		iCurrentFrame,
		iFramesPerSet,
		iThrowInFrame,
		iSetScore,
		iKnockedPins,
		iStandingPins,
		*GetModeLabel(),
		fLaneOffset,
		fAimYawDegrees));
}

void ABowlingPlayerPawn::AddDragSample(float DeltaSeconds)
{
	const float fForwardDelta = fMouseDeltaYThisFrame * fMouseForwardSign;
	const float fSideDelta = fMouseDeltaXThisFrame;

	fAccumulatedForwardDrag += fForwardDelta;
	fAccumulatedSideDrag += fSideDelta;

	for (FMouseDragSample& Sample : aRecentDragSamples)
	{
		Sample.fAge += DeltaSeconds;
	}

	FMouseDragSample NewSample;
	NewSample.fForwardDelta = fForwardDelta;
	NewSample.fSideDelta = fSideDelta;
	NewSample.fDeltaTime = DeltaSeconds;
	aRecentDragSamples.Add(NewSample);

	aRecentDragSamples.RemoveAll([this](const FMouseDragSample& Sample)
	{
		return Sample.fAge > fReleaseSampleWindow;
	});
}

FVector ABowlingPlayerPawn::GetBallStartLocation() const
{
	return GetActorTransform().TransformPosition(FVector(fBallStartX, fLaneOffset, fBallStartZ));
}

FVector ABowlingPlayerPawn::GetShotDirection() const
{
	return FRotator(0.0f, fAimYawDegrees, 0.0f).RotateVector(GetActorForwardVector()).GetSafeNormal();
}

float ABowlingPlayerPawn::GetBallLaneX() const
{
	if (!CurrentBall)
	{
		return fBallStartX;
	}

	const FTransform& tReferenceTransform = CachedAlley
		? CachedAlley->GetActorTransform()
		: GetActorTransform();

	return tReferenceTransform.InverseTransformPosition(CurrentBall->GetActorLocation()).X;
}

bool ABowlingPlayerPawn::HasBallReachedResolveArea() const
{
	return fFarthestBallLaneXThisThrow >= fMinimumThrowResolveX;
}

bool ABowlingPlayerPawn::HasBallLeftLaneEnd() const
{
	return fFarthestBallLaneXThisThrow >= fBallOutOfPlayX || GetBallLaneX() >= fBallOutOfPlayX;
}

FString ABowlingPlayerPawn::GetModeLabel() const
{
	return eAdjustmentMode == EBowlingAdjustmentMode::LanePosition
		? TEXT("sposta posizione")
		: TEXT("ruota tiro");
}
