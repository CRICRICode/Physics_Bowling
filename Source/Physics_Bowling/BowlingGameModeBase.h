// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BowlingGameModeBase.generated.h"

class ABowlingAlley;

UCLASS(Blueprintable, BlueprintType)
class PHYSICS_BOWLING_API ABowlingGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABowlingGameModeBase();

	virtual void BeginPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling")
	TSubclassOf<ABowlingAlley> AlleyClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bowling")
	float fPlayfieldZ = 220.0f;

private:
	void EnsureAlleyExists();
};
