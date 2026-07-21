// Fill out your copyright notice in the Description page of Project Settings.


#include "StateTreeTask_Investigate.h"
#include "BaseEnemy.h"
#include "StateTreeExecutionContext.h"
#include "Navigation/PathFollowingComponent.h"
#include "EnemyAIController.h"
#include "EnemyAIConfig.h"
#include "EnemyAISettings.h"
#include "GameFramework/CharacterMovementComponent.h"

EStateTreeRunStatus FStateTreeTask_Investigate::EnterState(FStateTreeExecutionContext& Context,
                                                           const FStateTreeTransitionResult& Transition) const
{
	auto& Data = GetEnemyData(Context);

	AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
	
	if (!Controller)
	{
		return EStateTreeRunStatus::Failed;
	}
	ABaseEnemy* Enemy= Cast<ABaseEnemy>(Controller->GetPawn());
	
	
	if (!Enemy || !IsValid(Enemy))
	{
		return EStateTreeRunStatus::Failed;
	}
	UE_LOG(LogTemp, Warning, TEXT("=== INVESTIGATE STARTED ==="));

	const UEnemyAIConfig* Cfg = Controller->GetAIConfig();

	
	if (Enemy->HasAuthority())
	{
		Enemy->bCheckShouldRun = (FMath::FRand() < Cfg->InvestigateRunChance);
	}
	Data.InvestigateElapsed = 0.f;

	Enemy->ShowAlert("Investigate", FLinearColor(1.f, 0.55f, 0.f), 2.f);
	Enemy->UpdateAIState(EEnemyAIState::Investigate);
	
	if (Cfg && !Enemy->bCheckShouldRun)
	{
		Enemy->SetWalkSpeedTier(Cfg->InvestigateWalkSpeeds);
	}
	
	FVector Target = Data.LastKnowPlayerLocation;
	if (Target.IsNearlyZero() && Enemy->TouchThreat > 0.2f && !Enemy->CashedTouchLocation.IsNearlyZero())
	{
		
		Target = Enemy->CashedTouchLocation;
	}
	else if (Target.IsNearlyZero() && !Enemy->LastNoiseLocation.IsNearlyZero())
	{
		
		const FVector NoiseLoc = Enemy->LastNoiseLocation;
		FVector ToNoise = NoiseLoc - Enemy->GetActorLocation();
		ToNoise.Z = 0.f;
		const float Dist = ToNoise.Size();
		const FVector Dir = ToNoise.GetSafeNormal();
		const float Uncertainty = FMath::Clamp(Dist * 0.15f, 100.f, 600.f);
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Dir);
		Target = NoiseLoc + Side * FMath::FRandRange(-Uncertainty, Uncertainty);
	}
	if (!Target.IsNearlyZero())
	{
		Controller->MoveToLocation(Target, 100.f, false, true, true, true);
		Data.CurrentInvestigateTarget = Target;
	}
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FStateTreeTask_Investigate::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	auto& Data = GetEnemyData(Context);

	const_cast<FBaseEnemyAIInstanceData&>(Data).bShouldChase = false;
	const_cast<FBaseEnemyAIInstanceData&>(Data).bShouldSearch = false;
	const_cast<FBaseEnemyAIInstanceData&>(Data).bShouldReturnToPatrol = false;
	
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
	
	if (!Controller)
	{
		return EStateTreeRunStatus::Failed;
	}
	
	ABaseEnemy* Enemy= Cast<ABaseEnemy>(Controller->GetPawn());
	
	if (!Enemy || !IsValid(Enemy))
	{
		return EStateTreeRunStatus::Failed;
	}
	
	if (!Data.LastNoiseLocation.IsNearlyZero())
	{
		const float RetargetDistance = 200.f;

		if (FVector::DistSquared(Data.LastNoiseLocation, Data.CurrentInvestigateTarget) >
			FMath::Square(RetargetDistance))
		{
			Controller->MoveToLocation(Data.LastNoiseLocation, 100.f, false, true, true, true);

			Data.CurrentInvestigateTarget = Data.LastNoiseLocation;

			UE_LOG(LogTemp, Warning, TEXT("Investigate: Retarget to new noise"));
		}
	}
	
	const UEnemyAIConfig* Cfg = Controller->GetAIConfig();

	if (Data.VisualThreat >= Cfg->ChaseVisualThreshold && Data.CurrentTarget)
	{
		const_cast<FBaseEnemyAIInstanceData&>(Data).bShouldChase = true;
		UE_LOG(LogTemp, Warning, TEXT("Investigate → Chase (visual)"));
		return EStateTreeRunStatus::Succeeded;
	}

	
	Data.InvestigateElapsed += DeltaTime;
	if (Data.InvestigateElapsed >= Cfg->InvestigateGiveUpTime)
	{
		const_cast<FBaseEnemyAIInstanceData&>(Data).bShouldReturnToPatrol = true;
		UE_LOG(LogTemp, Warning, TEXT("Investigate -> Patrol (give up, timeout)"));
		return EStateTreeRunStatus::Failed;
	}

	if (Data.VisualThreat > 0.75f && Data.CurrentTarget)
	{
		Data.LastKnowPlayerLocation = Data.CurrentTarget->GetActorLocation();
		
		if (Data.VisualThreat > 0.9f)
			return EStateTreeRunStatus::Succeeded;
	}
	
	auto* PathComp = Controller->GetPathFollowingComponent();

	if (PathComp &&
		PathComp->GetStatus() == EPathFollowingStatus::Idle)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Investigate -> Search (reached target)"));

		return EStateTreeRunStatus::Succeeded;
	}

	return EStateTreeRunStatus::Running;
}

void FStateTreeTask_Investigate::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	auto& Data = GetEnemyData(Context);
	Data.InvestigateElapsed = 0.f;

	if (AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner()))
	{
		if (ABaseEnemy* Enemy = Cast<ABaseEnemy>(Controller->GetPawn()))
		{
			if (Enemy->HasAuthority())
			{
				Enemy->bCheckShouldRun = false;
			}
		}
	}

	FBaseEnemyStateTreeTask::ExitState(Context, Transition);
}
