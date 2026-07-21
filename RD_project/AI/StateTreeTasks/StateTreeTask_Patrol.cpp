// Fill out your copyright notice in the Description page of Project Settings.

#include "StateTreeTask_Patrol.h"
#include "StateTreeExecutionContext.h"
#include "BaseEnemy.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "EnemyAIController.h"
#include "EnemyAIConfig.h"
#include "EnemyAISettings.h"
#include "NavigationSystem.h"
#include "StateTreeEvaluator_Vision.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "Kismet/KismetSystemLibrary.h"

static bool PickForwardPatrolPoint(ABaseEnemy* Enemy, const UEnemyAIConfig* Cfg, float ForwardYaw, FVector& OutPoint)
{
	if (!Enemy || !Cfg)
	{
		return false;
	}
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Enemy->GetWorld());
	if (!NavSys)
	{
		return false;
	}

	const FVector Origin = Enemy->GetActorLocation();
	const FVector Forward = FRotator(0.f, ForwardYaw, 0.f).Vector().GetSafeNormal2D();
	const float MaxDist = Cfg->BigPatrolRadius;
	const float MinDist = FMath::Min(Cfg->PatrolMinDistance, MaxDist);

	if (!Forward.IsNearlyZero())
	{
		for (int32 i = 0; i < 8; ++i)
		{
			const float Yaw = FMath::FRandRange(-Cfg->PatrolFrontBiasHalfAngleDeg, Cfg->PatrolFrontBiasHalfAngleDeg);
			const FVector Dir = Forward.RotateAngleAxis(Yaw, FVector::UpVector);
			const float Dist = MinDist + (MaxDist - MinDist) * FMath::Square(FMath::FRand());
			const FVector Side = FVector::CrossProduct(Dir, FVector::UpVector).GetSafeNormal();
			const FVector Candidate = Origin + Dir * Dist + Side * FMath::FRandRange(-Cfg->SmallPatrolRadius, Cfg->SmallPatrolRadius);

			FNavLocation Projected;
			if (NavSys->ProjectPointToNavigation(Candidate, Projected, FVector(Cfg->SmallPatrolRadius)))
			{
				OutPoint = Projected.Location;
				return true;
			}
		}
	}

	FNavLocation RandomPoint;
	bool bHaveAny = false;
	FVector LastResort = Origin;
	for (int32 i = 0; i < 6; ++i)
	{
		if (NavSys->GetRandomReachablePointInRadius(Origin, MaxDist, RandomPoint))
		{
			bHaveAny = true;
			LastResort = RandomPoint.Location;
			const FVector ToPt = (RandomPoint.Location - Origin).GetSafeNormal2D();
			const float Ang = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Forward, ToPt), -1.f, 1.f)));
			if (Ang <= 130.f)
			{
				OutPoint = RandomPoint.Location;
				return true;
			}
		}
	}
	if (bHaveAny)
	{
		OutPoint = LastResort;
		return true;
	}
	return false;
}

static FVector EnemyEyeLocation(ABaseEnemy* Enemy, const UEnemyAIConfig* Cfg)
{
	if (!Enemy)
	{
		return FVector::ZeroVector;
	}
	FVector Eye = Enemy->GetActorLocation() + FVector(0.f, 0.f, 60.f);
	if (Enemy->GetMesh() && Cfg && !Cfg->HeadBoneName.IsNone() && Enemy->GetMesh()->DoesSocketExist(Cfg->HeadBoneName))
	{
		Eye = Enemy->GetMesh()->GetSocketLocation(Cfg->HeadBoneName);
	}
	return Eye;
}

static float ProbeOpenness(ABaseEnemy* Enemy, const FVector& EyeLoc, float Yaw, float MaxDist)
{
	if (!Enemy || !Enemy->GetWorld())
	{
		return MaxDist;
	}
	const FVector Dir = FRotator(0.f, Yaw, 0.f).Vector();
	const FVector End = EyeLoc + Dir * MaxDist;
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Enemy);
	if (Enemy->GetWorld()->LineTraceSingleByChannel(Hit, EyeLoc, End, ECC_Visibility, Params))
	{
		return Hit.Distance;
	}
	return MaxDist;
}

static float MinOpennessArc(ABaseEnemy* Enemy, const FVector& Eye, float BaseYaw, float HalfAngle, int32 NumRays, float MaxDist)
{
	NumRays = FMath::Max(NumRays, 1);
	float MinOpen = MaxDist;
	for (int32 i = 0; i < NumRays; ++i)
	{
		const float T = (NumRays == 1) ? 0.5f : (float)i / (float)(NumRays - 1);
		const float Yaw = BaseYaw - HalfAngle + 2.f * HalfAngle * T;
		MinOpen = FMath::Min(MinOpen, ProbeOpenness(Enemy, Eye, Yaw, MaxDist));
	}
	return MinOpen;
}

EStateTreeRunStatus FStateTreeTask_Patrol::EnterState(FStateTreeExecutionContext& Context,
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

	const UEnemyAIConfig* Cfg = Controller->GetAIConfig();

	Enemy->UpdateAIState(EEnemyAIState::Patrol);
	Enemy->OnAIStateChanged(EEnemyAIState::Patrol);
	if (Cfg)
	{
		Enemy->SetWalkSpeedTier(Cfg->GaitWalkSpeeds);
	}
	Enemy->ShowAlert("PATROL", FLinearColor(0.4f, 1.f, 0.55f), 2.f);

	
	if (!Data.bDoingLocalSearch)
	{
		if (!Controller->GetPathFollowingComponent() || Controller->GetPathFollowingComponent()->GetStatus() == EPathFollowingStatus::Idle)
		{
			FVector NextPoint;
			if (PickForwardPatrolPoint(Enemy, Cfg, Enemy->GetActorRotation().Yaw, NextPoint))
			{
				Data.CurrentPatrolPoint = NextPoint;
			}
			Controller->MoveToLocation(Data.CurrentPatrolPoint, 100.f, false, true, true, true);
		}

	}
	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FStateTreeTask_Patrol::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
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
	Controller->ClearFocus(EAIFocusPriority::Gameplay);

	const UEnemyAIConfig* Cfg = Controller->GetAIConfig();

	if (Data.AwarenessLevel > Cfg->SuspicionThreshold * 0.85f || Data.VisualThreat > 0.4f)
	{
		UE_LOG(LogTemp, Warning, TEXT("Patrol → Suspicion (early detection | Awareness=%.2f, Visual=%.2f)"), 
			Data.AwarenessLevel, Data.VisualThreat);
		return EStateTreeRunStatus::Succeeded;
	}
	
	if ( Data.AwarenessLevel > Cfg->SuspicionThreshold || Data.bHasFreshNoise)
	{
		UE_LOG(LogTemp, Warning, TEXT("Patrol → Exit to Suspicion (Awareness = %.2f)"), Data.AwarenessLevel);
		
		return EStateTreeRunStatus::Succeeded;
	}

			auto* PathComp = Controller->GetPathFollowingComponent();

			if (PathComp && PathComp->GetStatus() == EPathFollowingStatus::Idle)
			{
		
				Data.bPatrolMoveRequest = false;

				if (!Data.bWaitingOnPatrolPoint && Data.PatrolWaitTime <= 0.f)
				{
					Data.bWaitingOnPatrolPoint = true;
					Data.bQuickGlancePoint = (FMath::FRand() < Cfg->PatrolQuickGlanceChance);

					const float Mid = (Cfg->PatrolPauseMin + Cfg->PatrolPauseMax) * 0.5f;
					Data.PatrolWaitTime = Data.bQuickGlancePoint
						? FMath::FRandRange(Cfg->PatrolPauseMin, Mid)
						: FMath::FRandRange(Mid, Cfg->PatrolPauseMax);

					Data.LookAroundTimer = 0.f;
					Data.LookAroundBaseYaw = Enemy->GetActorRotation().Yaw;
					Data.LookAroundTargetYaw = Data.LookAroundBaseYaw;
					Data.LookAroundTurnSpeedMul = 1.f;

						if (Data.PatrolWaitTime >= Cfg->PatrolIdleAnimPauseThreshold)
						{
							Enemy->OnPatrolIdleLook();
						}

					const FVector Eye = EnemyEyeLocation(Enemy, Cfg);
					const float FwdOpen = MinOpennessArc(Enemy, Eye, Data.LookAroundBaseYaw,
						Cfg->ObstacleProbeHalfAngleDeg, 5, Cfg->ObstacleProbeDistance);
					Data.bObstacleAhead = (FwdOpen < Cfg->ObstacleProbeDistance);
					Data.bObstacleInspect = Data.bObstacleAhead && (FMath::FRand() < Cfg->ObstacleInspectChance);

					if (Data.bObstacleAhead && !Data.bObstacleInspect)
					{
						float BestYaw = Data.LookAroundBaseYaw;
						float BestOpen = FwdOpen;
						for (int32 i = 1; i < 12; ++i)
						{
							const float Cand = Data.LookAroundBaseYaw + i * 30.f;
							const float CandOpen = ProbeOpenness(Enemy, Eye, Cand, Cfg->ObstacleProbeDistance);
							if (CandOpen > BestOpen) { BestOpen = CandOpen; BestYaw = Cand; }
						}
						Data.LookAroundBaseYaw = BestYaw;

						if (FwdOpen < Cfg->ObstacleTooCloseDistance)
						{
							FVector EscapePoint;
							if (PickForwardPatrolPoint(Enemy, Cfg, BestYaw, EscapePoint))
							{
								Data.CurrentPatrolPoint = EscapePoint;
								Controller->MoveToLocation(EscapePoint, 100.f, false, true, true, true);
								Data.bWaitingOnPatrolPoint = false;
								Data.PatrolWaitTime = 0.f;
								Data.bDoingLocalSearch = false;
								Data.LocalSearchIndex = 0;
								return EStateTreeRunStatus::Running;
							}
							Data.PatrolWaitTime = FMath::Min(Data.PatrolWaitTime, FMath::FRandRange(0.4f, 1.0f));
						}
					}

				}

				if (Data.bWaitingOnPatrolPoint)
				{
					Data.PatrolWaitTime -= DeltaTime;

					Data.LookAroundTimer -= DeltaTime;
					if (Data.LookAroundTimer <= 0.f)
					{
						if (Data.bObstacleInspect)
						{
							Data.LookAroundTargetYaw = Data.LookAroundBaseYaw + FMath::FRandRange(-20.f, 20.f);
							Data.bObstacleInspect = false;
							Data.LookAroundTimer = FMath::FRandRange(0.8f, 1.4f);
						}
						else
						{
							const float MaxAngle = Data.bQuickGlancePoint
								? FMath::Min(45.f, Cfg->PatrolScanMaxAngle)
								: Cfg->PatrolScanMaxAngle;
							float TargetYaw = Data.LookAroundBaseYaw + FMath::FRandRange(-MaxAngle, MaxAngle);
							const float Open = ProbeOpenness(Enemy, EnemyEyeLocation(Enemy, Cfg), TargetYaw, Cfg->ObstacleProbeDistance);
							if (Open < Cfg->ObstacleProbeDistance * 0.6f)
							{
								float BestYaw = TargetYaw;
								float BestOpen = Open;
								for (int32 i = 0; i < 5; ++i)
								{
									const float Cand = Data.LookAroundBaseYaw + FMath::FRandRange(-150.f, 150.f);
									const float CandOpen = ProbeOpenness(Enemy, EnemyEyeLocation(Enemy, Cfg), Cand, Cfg->ObstacleProbeDistance) * FMath::FRandRange(0.85f, 1.15f);
									if (CandOpen > BestOpen) { BestOpen = CandOpen; BestYaw = Cand; }
								}
								TargetYaw = BestYaw;
							}
							Data.LookAroundTargetYaw = TargetYaw;
							Data.LookAroundTimer = FMath::FRandRange(Cfg->PatrolLookHoldMin, Cfg->PatrolLookHoldMax);
						}
						Data.LookAroundTurnSpeedMul = FMath::FRandRange(0.6f, 1.6f);
					}

					const FRotator Cur = Enemy->GetActorRotation();
					const float YawDelta = FMath::Abs(FMath::FindDeltaAngleDegrees(Cur.Yaw, Data.LookAroundTargetYaw));
					if (YawDelta > 1.5f)
					{
						FRotator Tgt = Cur;
						Tgt.Yaw = Data.LookAroundTargetYaw;
						Enemy->SetActorRotation(FMath::RInterpTo(Cur, Tgt, DeltaTime, Cfg->PatrolLookTurnSpeed * Data.LookAroundTurnSpeedMul));
					}

					if (Data.PatrolWaitTime > 0.f)
					{
						return EStateTreeRunStatus::Running;
					}
					Data.bWaitingOnPatrolPoint = false;
				}
		
				if (!Data.bDoingLocalSearch)
				{
					const_cast<FBaseEnemyAIInstanceData&>(Data).bDoingLocalSearch = true;
					const_cast<FBaseEnemyAIInstanceData&>(Data).LocalSearchIndex = 0;
				}
				if (Data.LocalSearchIndex < Cfg->LocalSearchPoints)
				{
					Data.PatrolAnchor = Enemy->GetActorLocation();
					FVector Center = Data.PatrolAnchor;
					const FVector HopFwd = FRotator(0.f, Data.LookAroundBaseYaw, 0.f).Vector();
					const float HopYaw = FMath::FRandRange(-Cfg->PatrolFrontBiasHalfAngleDeg, Cfg->PatrolFrontBiasHalfAngleDeg);
					FVector Offset = HopFwd.RotateAngleAxis(HopYaw, FVector::UpVector) * FMath::FRandRange(Cfg->SmallPatrolRadius * 0.4f, Cfg->SmallPatrolRadius);
					FVector SearchPoint = Center + Offset;

					if (!Data.bPatrolMoveRequest)
					{
						Controller->MoveToLocation(SearchPoint, 50.f, false, true, true, true);
						Data.bPatrolMoveRequest = true;
					}
					const_cast<FBaseEnemyAIInstanceData&>(Data).LocalSearchIndex++;
					if (const FBaseEnemyAIInstanceData* DataInst = Context.GetInstanceDataPtr<FBaseEnemyAIInstanceData>(*this))
					{
						if (DataInst->AwarenessLevel > Cfg->SuspicionThreshold)
						{
				
							return EStateTreeRunStatus::Succeeded;
						}
					}
				}
				else
				{
					const_cast<FBaseEnemyAIInstanceData&>(Data).bDoingLocalSearch = false;
					const_cast<FBaseEnemyAIInstanceData&>(Data).LocalSearchIndex = 0;
					FVector NextPoint;
					if (PickForwardPatrolPoint(Enemy, Cfg, Data.LookAroundBaseYaw, NextPoint))
					{
						Data.CurrentPatrolPoint = NextPoint;
						Controller->MoveToLocation(NextPoint, 100.f, false, true, true, true);
					}
				}
			}
			return EStateTreeRunStatus::Running;
	
}

void FStateTreeTask_Patrol::ExitState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	auto& Data = GetEnemyData(Context);
	const_cast<FBaseEnemyAIInstanceData&>(Data).bDoingLocalSearch = false;
	const_cast<FBaseEnemyAIInstanceData&>(Data).LocalSearchIndex = 0;
}
