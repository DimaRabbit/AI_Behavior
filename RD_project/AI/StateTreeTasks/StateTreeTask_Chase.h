// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseEnemyStateTreeTask.h"
#include "BaseEnemy.h"
#include "StateTreeTask_Chase.generated.h"
/**
 * 
 */
USTRUCT(meta = (DisplayName = "Chase"), Blueprintable)
struct RD_PROJECT_API FStateTreeTask_Chase : public FBaseEnemyStateTreeTask
{
	GENERATED_BODY()

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	UPROPERTY(EditAnywhere, Category="Chase")
	float ChaseSpeed = 480.f;

	
};
