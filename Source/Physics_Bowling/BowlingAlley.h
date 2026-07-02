// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BowlingAlley.generated.h"

class ABowlingPin;
class USceneComponent;
class UStaticMeshComponent;

UCLASS(Blueprintable, BlueprintType)
class PHYSICS_BOWLING_API ABowlingAlley : public AActor
{
	GENERATED_BODY()

public:
	ABowlingAlley();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable, Category = "Bowling|Alley")
	void ResetPins();

	UFUNCTION(BlueprintCallable, Category = "Bowling|Alley")
	void SweepKnockedPins();

	UFUNCTION(BlueprintPure, Category = "Bowling|Alley")
	int32 CountKnockedPins() const;

	UFUNCTION(BlueprintPure, Category = "Bowling|Alley")
	int32 CountStandingPins() const;

	UFUNCTION(BlueprintPure, Category = "Bowling|Alley")
	int32 GetTotalPinCount() const { return aSpawnedPins.Num(); }

	UFUNCTION(BlueprintPure, Category = "Bowling|Alley")
	bool IsGameplayAlley() const { return bIsGameplayAlley; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<UStaticMeshComponent> LaneDeck;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<UStaticMeshComponent> PinDeck;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<UStaticMeshComponent> LeftGutter;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<UStaticMeshComponent> RightGutter;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TObjectPtr<UStaticMeshComponent> Backstop;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Bowling|Components")
	TArray<TObjectPtr<UStaticMeshComponent>> PinPreviewMeshes;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bowling|Gameplay")
	bool bIsGameplayAlley = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bowling|Pins")
	TSubclassOf<ABowlingPin> PinClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bowling|Pins")
	float fHeadPinX = 1580.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bowling|Pins")
	float fPinSpacing = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bowling|Pins")
	float fPinSurfaceZ = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bowling|Pins")
	float fSweptPinStorageZOffset = -500.0f;

private:
	void SpawnPins();
	void ConfigureLanePiece(UStaticMeshComponent* pComponent, const FVector& vLocation, const FVector& vScale) const;
	void UpdatePinPreviewMeshes();
	FVector GetLocalPinLocation(int32 iRow, int32 iColumn) const;

	TArray<TObjectPtr<ABowlingPin>> aSpawnedPins;
	TArray<FTransform> aPinStartTransforms;
};
