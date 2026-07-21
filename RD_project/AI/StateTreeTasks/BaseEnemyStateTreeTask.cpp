// Fill out your copyright notice in the Description page of Project Settings.


#include "BaseEnemyStateTreeTask.h"
#include "StateTreeExecutionContext.h"

FBaseEnemyAIInstanceData& FBaseEnemyStateTreeTask::GetEnemyData(FStateTreeExecutionContext& Context) const
{
	FBaseEnemyAIInstanceData* DataPtr = Context.GetInstanceDataPtr<FBaseEnemyAIInstanceData>(*this);

	check(DataPtr);
	
	return *DataPtr;
}
