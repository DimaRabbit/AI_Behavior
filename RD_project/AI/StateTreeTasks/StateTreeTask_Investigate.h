// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseEnemyStateTreeTask.h"
#include "StateTreeTask_Investigate.generated.h"

USTRUCT(meta = (DisplayName = "Investigate"), Blueprintable)
struct RD_PROJECT_API FStateTreeTask_Investigate : public FBaseEnemyStateTreeTask
{
	GENERATED_BODY();

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	UPROPERTY(EditAnywhere, Category="Investigate")
	float InvestigateRadius = 600.f;

	UPROPERTY(EditAnywhere, Category="Investigate")
	float InvestigatePoint = 5.f;

	UPROPERTY(EditAnywhere, Category="Investigate")
	float PauseTimeMin = 1.2f;

	UPROPERTY(EditAnywhere, Category="Investigate")
	float PauseTimeMax = 3.5f;
};
