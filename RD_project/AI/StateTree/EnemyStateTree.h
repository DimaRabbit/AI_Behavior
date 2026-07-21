// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StateTree.h"
#include "EnemyStateTree.generated.h"

/**
 * 
 */
UCLASS(BlueprintType, Blueprintable)
class  RD_PROJECT_API UEnemyStateTree : public UStateTree
{
	GENERATED_BODY()

public:

	UEnemyStateTree();

	UPROPERTY()
	UStateTreeSchema* TreeSchema;
};
