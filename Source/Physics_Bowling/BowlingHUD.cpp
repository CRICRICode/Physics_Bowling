// Copyright Epic Games, Inc. All Rights Reserved.

#include "BowlingHUD.h"

#include "Engine/Canvas.h"
#include "Engine/World.h"

void ABowlingHUD::DrawHUD()
{
	Super::DrawHUD();

	const float fPadding = 28.0f;
	const float fStatusY = Canvas ? Canvas->SizeY - 74.0f : 0.0f;

	if (!sStatusText.IsEmpty())
	{
		TArray<FString> aStatusLines;
		sStatusText.ParseIntoArrayLines(aStatusLines, false);

		for (int32 iLine = 0; iLine < aStatusLines.Num(); ++iLine)
		{
			DrawText(aStatusLines[iLine], FLinearColor::White, fPadding, fStatusY + (iLine * 24.0f), nullptr, 1.05f, false);
		}
	}

	if (!sTemporaryMessage.IsEmpty() && GetWorld() && GetWorld()->GetTimeSeconds() < fMessageEndTime)
	{
		DrawText(sTemporaryMessage, cMessageColor, fPadding, fStatusY - 42.0f, nullptr, 1.35f, false);
	}
}

void ABowlingHUD::ShowTemporaryMessage(const FString& sMessage, float fDuration, const FLinearColor& cColor)
{
	sTemporaryMessage = sMessage;
	cMessageColor = cColor;
	fMessageEndTime = GetWorld() ? GetWorld()->GetTimeSeconds() + fDuration : fDuration;
}

void ABowlingHUD::SetStatusText(const FString& sText)
{
	sStatusText = sText;
}
