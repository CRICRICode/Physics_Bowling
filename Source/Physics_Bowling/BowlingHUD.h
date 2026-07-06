// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BowlingHUD.generated.h"

UCLASS(Blueprintable, BlueprintType)
class PHYSICS_BOWLING_API ABowlingHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	void ShowTemporaryMessage(const FString& sMessage, float fDuration, const FLinearColor& cColor);
	void SetStatusText(const FString& sText);

private:
	FString sTemporaryMessage;
	FString sStatusText;
	FLinearColor cMessageColor = FLinearColor::White;
	float fMessageEndTime = 0.0f;
};
