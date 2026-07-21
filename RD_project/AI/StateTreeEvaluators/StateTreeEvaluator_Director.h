// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BaseEnemyAIInstanceData.h"
#include "StateTreeEvaluatorBase.h"
#include "StateTreeEvaluator_Director.generated.h"

USTRUCT(meta = (DisplayName = "DirectorAI_Evaluator"))
struct RD_PROJECT_API FStateTreeEvaluator_Director : public FStateTreeEvaluatorCommonBase
{
	GENERATED_BODY()

	virtual void Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FBaseEnemyAIInstanceData::StaticStruct();
	}
	
};
