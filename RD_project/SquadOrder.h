// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "SquadOrder.generated.h"


UENUM(BlueprintType)
enum class ESquadOrder : uint8
{
	None           UMETA(DisplayName = "None"),
	PatrolRoute    UMETA(DisplayName = "Patrol Route"),
	Investigate    UMETA(DisplayName = "Investigate"),
	Sweep          UMETA(DisplayName = "Sweep"),
	Hunt           UMETA(DisplayName = "Hunt"),
	Occupation     UMETA(DisplayName = "Occupation"),
	Ambush         UMETA(DisplayName = "Ambush"),
	Transit        UMETA(DisplayName = "Transit")
};
