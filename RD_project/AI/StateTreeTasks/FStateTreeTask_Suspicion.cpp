// Fill out your copyright notice in the Description page of Project Settings.


#include "FStateTreeTask_Suspicion.h"
#include "StateTreeExecutionContext.h"
#include "BaseEnemy.h"
#include "Kismet/GameplayStatics.h"
#include "EnemyAIController.h"
#include "EnemyAIConfig.h"
#include "EnemyAISettings.h"
#include "GameFramework/CharacterMovementComponent.h"


EStateTreeRunStatus FFStateTreeTask_Suspicion::EnterState(FStateTreeExecutionContext& Context,
                                                          const FStateTreeTransitionResult& Transition) const
{
	auto& Data = GetEnemyData(Context);
	
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
	
	if (!Controller)
	{
		return EStateTreeRunStatus::Failed;
	}
	ABaseEnemy* Enemy = Cast<ABaseEnemy>(Controller->GetPawn());
	
	if (!Enemy)
	{
		return EStateTreeRunStatus::Failed;
	}
	const UEnemyAIConfig* Cfg = Controller->GetAIConfig();

	Enemy->UpdateAIState(EEnemyAIState::Suspicion);
	if (Data.Sound)
	{
		UGameplayStatics::PlaySoundAtLocation(
			Enemy->GetWorld(), 
			Data.Sound, 
			Enemy->GetActorLocation(),
			1.0f,
			1.0f,
			0.0f
		);
	}
	if (Controller)
	{
		
		FVector TargetLoc = Data.LastKnowPlayerLocation;
		Enemy->ShowAlert("HMM?", FLinearColor::Yellow, 2.f);
		if (TargetLoc.IsNearlyZero())
		{
			 TargetLoc = Data.LastNoiseLocation;
		}
		if (!TargetLoc.IsNearlyZero())
		{
			
			Controller->SetFocalPoint(TargetLoc, EAIFocusPriority::Gameplay);
		}
	}
	Data.SuspicionTimer = Cfg->SuspicionLookTime;

	Controller->StopMovement();

	return EStateTreeRunStatus::Running;
	
}

EStateTreeRunStatus FFStateTreeTask_Suspicion::Tick(
	FStateTreeExecutionContext& Context,
	const float DeltaTime) const
{
	auto& Data = GetEnemyData(Context);

	const AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
	const UEnemyAIConfig* Cfg = Controller ? Controller->GetAIConfig() : GetDefault<UEnemyAIConfig>();

	Data.SuspicionTimer -= DeltaTime;


	if (Data.AwarenessLevel >= Cfg->SuspicionEscalateLevel)
	{
		return EStateTreeRunStatus::Succeeded;
	}

	
	if (Data.SuspicionTimer <= 0.f)
	{
		if (Data.AwarenessLevel < Cfg->ReturnToPatrol)
		{
			return EStateTreeRunStatus::Failed;  
		}
	
		Data.SuspicionTimer = 1.0f;
	}

	return EStateTreeRunStatus::Running;
}

void FFStateTreeTask_Suspicion::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	auto& Data = GetEnemyData(Context);
	
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
	if (!Controller)return;
	
	Controller->ClearFocus(EAIFocusPriority::Gameplay);
	Data.SuspicionTimer = 0.f;
	Data.TimeAtHighAwareness = 0.f;	
	FBaseEnemyStateTreeTask::ExitState(Context, Transition);
}

				
