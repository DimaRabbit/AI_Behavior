// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RD_SurfaceTypes.generated.h"

UENUM(BlueprintType)
enum class ERDSurfaceType : uint8
{
	Concrete,
	Metal,
	Wood,
	Grass,
	Carpet,
	Water,
	Glass
};