// Copyright Epic Games, Inc. All Rights Reserved.

#include "BowlingGameModeBase.h"

#include "BowlingAlley.h"
#include "BowlingHUD.h"
#include "BowlingPlayerPawn.h"
#include "GameFramework/Controller.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ABowlingGameModeBase::ABowlingGameModeBase()
{
	DefaultPawnClass = ABowlingPlayerPawn::StaticClass();
	HUDClass = ABowlingHUD::StaticClass();
	AlleyClass = ABowlingAlley::StaticClass();
}

void ABowlingGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	EnsureAlleyExists();
}

void ABowlingGameModeBase::RestartPlayer(AController* NewPlayer)
{
	if (NewPlayer && !NewPlayer->GetPawn() && GetWorld())
	{
		for (TActorIterator<ABowlingPlayerPawn> It(GetWorld()); It; ++It)
		{
			if (!It->GetController())
			{
				NewPlayer->Possess(*It);
				return;
			}
		}
	}

	Super::RestartPlayer(NewPlayer);
}

void ABowlingGameModeBase::EnsureAlleyExists()
{
	if (!GetWorld())
	{
		return;
	}

	for (TActorIterator<ABowlingAlley> It(GetWorld()); It; ++It)
	{
		return;
	}

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	GetWorld()->SpawnActor<ABowlingAlley>(AlleyClass, FVector(0.0f, 0.0f, fPlayfieldZ), FRotator::ZeroRotator, SpawnParameters);
}
