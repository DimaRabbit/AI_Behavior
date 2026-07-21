// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StateTreeEvaluatorBase.h"
#include "BaseEnemyAIInstanceData.h"
#include "StateTreeEvaluator_Touch.generated.h"


USTRUCT(meta = (DisplayName = "Touch_Evaluator"))
struct RD_PROJECT_API FStateTreeEvaluator_Touch : public FStateTreeEvaluatorCommonBase
{
	GENERATED_BODY()

	virtual const UStruct* GetInstanceDataType() const override;

	virtual void Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

	UPROPERTY(EditAnywhere, Category= "Touch")
	float TouchDecayRate = 0.35f;
};
