// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseEnemyStateTreeTask.h"
#include "StateTreeTask_Search.generated.h"

/**
 * 
 */
USTRUCT(meta = (DisplayName = "Search"), Blueprintable)
struct RD_PROJECT_API FStateTreeTask_Search : public FBaseEnemyStateTreeTask
{
	GENERATED_BODY()

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	
};
