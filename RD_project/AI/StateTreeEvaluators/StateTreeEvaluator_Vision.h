// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseEnemyAIInstanceData.h"
#include "StateTreeEvaluatorBase.h"
#include "StateTreeEvaluator_Vision.generated.h"

/**
 * 
 */
USTRUCT(meta = (DisplayName = "Evaluator"), Blueprintable, BlueprintType)
struct  RD_PROJECT_API FStateTreeEvaluator_Vision : public FStateTreeEvaluatorCommonBase
{
	GENERATED_BODY()
	
public:

	virtual void Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual const UStruct* GetInstanceDataType() const override
	{
		return FBaseEnemyAIInstanceData::StaticStruct();
	}

};
