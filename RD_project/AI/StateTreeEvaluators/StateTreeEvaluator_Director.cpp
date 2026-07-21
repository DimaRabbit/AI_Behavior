// Fill out your copyright notice in the Description page of Project Settings.


#include "StateTreeEvaluator_Director.h"
#include "EnemyAIController.h"
#include "StateTreeExecutionContext.h"

void FStateTreeEvaluator_Director::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FStateTreeEvaluatorCommonBase::Tick(Context, DeltaTime);

	FBaseEnemyAIInstanceData& Data = *Context.GetInstanceDataPtr<FBaseEnemyAIInstanceData>(*this);

	AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
	if (!Controller) return;

	Data.CurrentSquadOrder      = Controller->CurrentSquadOrder;
	Data.DirectorTargetLocation = Controller->DirectorTargetLocation;
	Data.DirectorPressure       = Controller->DirectorPressure;
}
