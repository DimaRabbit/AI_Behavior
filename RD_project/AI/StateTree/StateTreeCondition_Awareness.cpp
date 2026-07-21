// Fill out your copyright notice in the Description page of Project Settings.


#include "StateTreeCondition_Awareness.h"
#include "StateTreeExecutionContext.h"
#include "EnemyAIController.h"
#include "EnemyAIConfig.h"

bool FStateTreeCondition_Awareness::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FBaseEnemyAIInstanceData* Data = Context.GetInstanceDataPtr<FBaseEnemyAIInstanceData>(*this);
	if (!Data)
	{
		UE_LOG(LogTemp, Warning, TEXT("Awareness Condition: Data is NULL!"));
		return false;
	}

	// Phase 3: Custom → литерал ThreshHold (как раньше); иначе порог из UEnemyAIConfig.
	float Threshold = ThreshHold;
	if (ThresholdSource != EAwarenessThresholdSource::Custom)
	{
		if (const AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner()))
		{
			if (const UEnemyAIConfig* Cfg = Controller->GetAIConfig())
			{
				switch (ThresholdSource)
				{
				case EAwarenessThresholdSource::Investigate: Threshold = Cfg->InvestigateThreshold;      break;
				case EAwarenessThresholdSource::Chase:       Threshold = Cfg->ChaseAwarenessThreshold;   break;
				case EAwarenessThresholdSource::Search:      Threshold = Cfg->SearchThreshold;           break;
				case EAwarenessThresholdSource::LoseTarget:  Threshold = Cfg->LoseTargetThreshold;       break;
				default: break;
				}
			}
		}
	}

	bool Result = (Data->AwarenessLevel >= Threshold);

	return Result;
}
