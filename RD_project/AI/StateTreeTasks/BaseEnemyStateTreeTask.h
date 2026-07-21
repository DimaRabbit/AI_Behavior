// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "StateTreeEvaluatorBase.h"
#include "BaseEnemyAIInstanceData.h"
#include "BaseEnemyStateTreeTask.generated.h"

USTRUCT()
struct  RD_PROJECT_API FBaseEnemyStateTreeTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FBaseEnemyAIInstanceData::StaticStruct();
	}

	protected:

	FBaseEnemyAIInstanceData& GetEnemyData(FStateTreeExecutionContext& Context) const;
	
};
