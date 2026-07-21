// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "BaseEnemy.h"
#include "BaseEnemyStateTreeTask.h"
#include "FStateTreeTask_Suspicion.generated.h"


USTRUCT(meta = (DisplayName = "Suspicion"), Blueprintable)
struct  RD_PROJECT_API FFStateTreeTask_Suspicion : public FBaseEnemyStateTreeTask
{
	GENERATED_BODY()
	
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	
};
