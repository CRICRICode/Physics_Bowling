// Copyright Epic Games, Inc. All Rights Reserved.

#include "BowlingAlley.h"

#include "BowlingPin.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ABowlingAlley::ABowlingAlley()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SceneRoot->SetMobility(EComponentMobility::Static);
	SetRootComponent(SceneRoot);

	LaneDeck = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LaneDeck"));
	LaneDeck->SetupAttachment(SceneRoot);

	PinDeck = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PinDeck"));
	PinDeck->SetupAttachment(SceneRoot);

	LeftGutter = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LeftGutter"));
	LeftGutter->SetupAttachment(SceneRoot);

	RightGutter = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RightGutter"));
	RightGutter->SetupAttachment(SceneRoot);

	Backstop = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Backstop"));
	Backstop->SetupAttachment(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		LaneDeck->SetStaticMesh(CubeMesh.Object);
		PinDeck->SetStaticMesh(CubeMesh.Object);
		LeftGutter->SetStaticMesh(CubeMesh.Object);
		RightGutter->SetStaticMesh(CubeMesh.Object);
		Backstop->SetStaticMesh(CubeMesh.Object);
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	for (int32 iPinPreview = 0; iPinPreview < 10; ++iPinPreview)
	{
		const FName PreviewName(*FString::Printf(TEXT("PinPreview_%02d"), iPinPreview + 1));
		UStaticMeshComponent* pPinPreview = CreateDefaultSubobject<UStaticMeshComponent>(PreviewName);
		pPinPreview->SetupAttachment(SceneRoot);
		pPinPreview->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		pPinPreview->SetHiddenInGame(true);
		pPinPreview->SetRelativeScale3D(FVector(0.13f, 0.13f, 0.48f));
		pPinPreview->SetMobility(EComponentMobility::Static);
		if (CylinderMesh.Succeeded())
		{
			pPinPreview->SetStaticMesh(CylinderMesh.Object);
		}

		PinPreviewMeshes.Add(pPinPreview);
	}

	ConfigureLanePiece(LaneDeck, FVector(850.0f, 0.0f, -4.0f), FVector(19.0f, 1.10f, 0.08f));
	ConfigureLanePiece(PinDeck, FVector(1640.0f, 0.0f, -3.5f), FVector(3.4f, 1.25f, 0.07f));
	ConfigureLanePiece(LeftGutter, FVector(850.0f, -67.0f, -8.0f), FVector(19.0f, 0.18f, 0.08f));
	ConfigureLanePiece(RightGutter, FVector(850.0f, 67.0f, -8.0f), FVector(19.0f, 0.18f, 0.08f));
	ConfigureLanePiece(Backstop, FVector(1785.0f, 0.0f, 38.0f), FVector(0.16f, 1.55f, 0.84f));

	PinClass = ABowlingPin::StaticClass();
}

void ABowlingAlley::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	UpdatePinPreviewMeshes();
}

void ABowlingAlley::BeginPlay()
{
	Super::BeginPlay();

	SpawnPins();
}

void ABowlingAlley::ConfigureLanePiece(UStaticMeshComponent* pComponent, const FVector& vLocation, const FVector& vScale) const
{
	if (!pComponent)
	{
		return;
	}

	pComponent->SetRelativeLocation(vLocation);
	pComponent->SetRelativeScale3D(vScale);
	pComponent->SetCollisionProfileName(TEXT("BlockAll"));
	pComponent->SetMobility(EComponentMobility::Static);
}

void ABowlingAlley::SpawnPins()
{
	if (!PinClass || !GetWorld())
	{
		return;
	}

	aSpawnedPins.Reset();
	aPinStartTransforms.Reset();

	for (int32 iRow = 0; iRow < 4; ++iRow)
	{
		for (int32 iColumn = 0; iColumn <= iRow; ++iColumn)
		{
			const FVector vLocalPinLocation = GetLocalPinLocation(iRow, iColumn);
			const FVector vWorldPinLocation = GetActorTransform().TransformPosition(vLocalPinLocation);
			const FTransform tPinTransform(GetActorRotation(), vWorldPinLocation);

			FActorSpawnParameters SpawnParameters;
			SpawnParameters.Owner = this;
			SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			ABowlingPin* pPin = GetWorld()->SpawnActor<ABowlingPin>(PinClass, tPinTransform, SpawnParameters);
			if (pPin)
			{
				pPin->ResetPinOnSurface(vWorldPinLocation, GetActorRotation(), vWorldPinLocation.Z);
				aSpawnedPins.Add(pPin);
				aPinStartTransforms.Add(pPin->GetActorTransform());
			}
		}
	}
}

void ABowlingAlley::UpdatePinPreviewMeshes()
{
	int32 iPreviewIndex = 0;
	for (int32 iRow = 0; iRow < 4; ++iRow)
	{
		for (int32 iColumn = 0; iColumn <= iRow; ++iColumn)
		{
			if (PinPreviewMeshes.IsValidIndex(iPreviewIndex) && PinPreviewMeshes[iPreviewIndex])
			{
				PinPreviewMeshes[iPreviewIndex]->SetRelativeLocation(GetLocalPinLocation(iRow, iColumn));
				PinPreviewMeshes[iPreviewIndex]->SetRelativeRotation(FRotator::ZeroRotator);
				PinPreviewMeshes[iPreviewIndex]->SetVisibility(true);
			}

			++iPreviewIndex;
		}
	}
}

FVector ABowlingAlley::GetLocalPinLocation(int32 iRow, int32 iColumn) const
{
	const float fRowX = fHeadPinX + (fPinSpacing * iRow);
	const float fFirstY = -0.5f * fPinSpacing * iRow;
	const float fPinY = fFirstY + (fPinSpacing * iColumn);

	return FVector(fRowX, fPinY, fPinSurfaceZ);
}

void ABowlingAlley::ResetPins()
{
	for (int32 iPin = 0; iPin < aSpawnedPins.Num(); ++iPin)
	{
		if (aSpawnedPins[iPin] && aPinStartTransforms.IsValidIndex(iPin))
		{
			aSpawnedPins[iPin]->ResetPin(aPinStartTransforms[iPin].GetLocation(), aPinStartTransforms[iPin].Rotator());
		}
	}
}

void ABowlingAlley::SweepKnockedPins()
{
	for (int32 iPin = 0; iPin < aSpawnedPins.Num(); ++iPin)
	{
		ABowlingPin* pPin = aSpawnedPins[iPin];
		if (pPin && !pPin->IsOutOfPlay() && pPin->IsKnockedDown())
		{
			const FVector vStorageLocation = GetActorLocation() + FVector(-120.0f, -180.0f - (iPin * 12.0f), fSweptPinStorageZOffset);
			pPin->MarkOutOfPlay(vStorageLocation);
		}
	}
}

int32 ABowlingAlley::CountKnockedPins() const
{
	int32 iKnockedPins = 0;
	for (const ABowlingPin* pPin : aSpawnedPins)
	{
		if (pPin && pPin->IsKnockedDown())
		{
			++iKnockedPins;
		}
	}

	return iKnockedPins;
}

int32 ABowlingAlley::CountStandingPins() const
{
	int32 iStandingPins = 0;
	for (const ABowlingPin* pPin : aSpawnedPins)
	{
		if (pPin && !pPin->IsKnockedDown())
		{
			++iStandingPins;
		}
	}

	return iStandingPins;
}
