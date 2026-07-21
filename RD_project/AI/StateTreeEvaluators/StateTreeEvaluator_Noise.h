// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "StateTreeEvaluatorBase.h"
#include "StateTreeEvaluator_Noise.generated.h"

class ABaseCharacter;
class BaseEnemyAIInstanceData;

USTRUCT(meta = (DisplayName = "Noise_Awareness"), Blueprintable)
struct  RD_PROJECT_API FStateTreeEvaluator_Noise : public FStateTreeEvaluatorCommonBase
{
	GENERATED_BODY()

	virtual void Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

	virtual const UStruct* GetInstanceDataType() const override;


	UPROPERTY()
	ABaseCharacter* Character = nullptr;
};

