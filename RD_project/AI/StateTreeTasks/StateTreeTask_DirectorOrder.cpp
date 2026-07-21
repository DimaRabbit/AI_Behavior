// Fill out your copyright notice in the Description page of Project Settings.

#include "StateTreeTask_DirectorOrder.h"
#include "EnemyAIController.h"
#include "EnemyAIConfig.h"
#include "EnemyAISettings.h"
#include "BaseEnemy.h"
#include "StateTreeExecutionContext.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

namespace
{
	FString OrderShort(ESquadOrder O)
	{
		switch (O)
		{
		case ESquadOrder::PatrolRoute: return TEXT("PATROL");
		case ESquadOrder::Investigate: return TEXT("INVESTIGATE");
		case ESquadOrder::Sweep:       return TEXT("SWEEP");
		case ESquadOrder::Hunt:        return TEXT("HUNT");
		default:                       return TEXT("ORDER");
		}
	}

	FLinearColor OrderColor(ESquadOrder O)
	{
		switch (O)
		{
		case ESquadOrder::PatrolRoute: return FLinearColor(0.4f, 1.f, 0.55f);
		case ESquadOrder::Investigate: return FLinearColor(1.f, 0.9f, 0.3f);
		case ESquadOrder::Sweep:       return FLinearColor(1.f, 0.6f, 0.1f);
		case ESquadOrder::Hunt:        return FLinearColor(1.f, 0.2f, 0.2f);
		default:                       return FLinearColor(0.5f, 0.7f, 1.f);
		}
	}

	void ClearDirectorFields(AEnemyAIController* Controller)
	{
		if (!Controller) return;
		Controller->CurrentSquadOrder = ESquadOrder::None;
		Controller->bDirectorTaskCompleted = true;
		Controller->SquadID = -1;
		Controller->LeaderController = nullptr;
		Controller->bIsSquadLeader = false;
		Controller->DirectorPressure = 0.f;
		Controller->SquadMarchDirection = FVector::ZeroVector;
		Controller->SquadMarchStart = FVector::ZeroVector;
		Controller->SquadMarchDistanceTraveled = 0.f;
		Controller->SquadMarchDistanceGoal = 0.f;
		Controller->SquadRouteWaypoints.Reset();
		Controller->SquadRouteWaypointIndex = 0;
		Controller->bSquadDispersalActive = false;
		Controller->SquadDispersalElapsed = 0.f;
		Controller->bSquadDispersalCommandShown = false;
	}

	void ReleaseOrder(AEnemyAIController* Controller, FBaseEnemyAIInstanceData& Data)
	{
		if (Controller->CurrentSquadOrder != ESquadOrder::None)
		{
			UE_LOG(LogTemp, Warning, TEXT("DIRECTOR ORDER END: %s | %s"),
				*OrderShort(Controller->CurrentSquadOrder), *Controller->GetName());
		}
		ClearDirectorFields(Controller);
		Data.CurrentSquadOrder = ESquadOrder::None;
		Data.DirectorPressure = 0.f;
		Data.DirectorMarchLastSample = FVector::ZeroVector;
	}

	void ReleaseSquad(UWorld* World, int32 SquadID)
	{
		if (!World || SquadID < 0)
		{
			return;
		}

		TArray<AActor*> Found;
		UGameplayStatics::GetAllActorsOfClass(World, AEnemyAIController::StaticClass(), Found);
		for (AActor* Actor : Found)
		{
			AEnemyAIController* Member = Cast<AEnemyAIController>(Actor);
			if (Member && Member->SquadID == SquadID)
			{
				ClearDirectorFields(Member);
			}
		}

		UE_LOG(LogTemp, Warning, TEXT("DIRECTOR SQUAD %d released -> normal StateTree patrol"), SquadID);
	}

	void StartSquadDispersal(UWorld* World, int32 SquadID)
	{
		if (!World || SquadID < 0)
		{
			return;
		}

		TArray<AActor*> Found;
		UGameplayStatics::GetAllActorsOfClass(World, AEnemyAIController::StaticClass(), Found);
		for (AActor* Actor : Found)
		{
			AEnemyAIController* Member = Cast<AEnemyAIController>(Actor);
			if (Member && Member->SquadID == SquadID)
			{
				Member->bSquadDispersalActive = true;
				Member->SquadDispersalElapsed = 0.f;
				Member->bSquadDispersalCommandShown = false;
				Member->StopMovement();
			}
		}

		UE_LOG(LogTemp, Warning, TEXT("DIRECTOR SQUAD %d dispersal: leader orders CHECK THE AREA!"), SquadID);
	}

	bool DetectionShouldOverride(const FBaseEnemyAIInstanceData& Data, const ABaseEnemy* Enemy, const UEnemyAIConfig* Cfg)
	{
		const float Awareness = FMath::Max(Data.AwarenessLevel, Enemy->AwarenessLevel);
		const float Visual    = FMath::Max(Data.VisualThreat,  Enemy->VisualThreat);
		const bool bNoise     = Data.bHasFreshNoise || Enemy->AudioThreat > 0.15f;

		if (Awareness > Cfg->SuspicionThreshold * 0.85f || Visual > 0.4f)
			return true;
		if (Awareness > Cfg->SuspicionThreshold || bNoise)
			return true;
		return false;
	}

	FVector ComputeFormationOffset(const AEnemyAIController* Follower, const AEnemyAIController* Leader, float Spacing)
	{
		const FVector Forward = Leader->SquadMarchDirection.IsNearlyZero()
			? Leader->GetPawn()->GetActorForwardVector().GetSafeNormal2D()
			: Leader->SquadMarchDirection.GetSafeNormal2D();
		const FVector Right = FVector::CrossProduct(FVector::UpVector, Forward).GetSafeNormal();

		const int32 Idx = FMath::Max(1, Follower->SquadMemberIndex);
		const int32 Row = (Idx + 1) / 2;
		const float Side = (Idx % 2 == 0) ? 1.f : -1.f;
		return Forward * (-Row * Spacing * 0.65f) + Right * (Side * Spacing * 0.45f);
	}

	bool ProjectMarchWaypoint(
		UNavigationSystemV1* NavSys,
		const FVector& Origin,
		const FVector& MarchDirection,
		float WaypointDistance,
		FVector& OutLocation)
	{
		const FVector Candidate = Origin + MarchDirection.GetSafeNormal2D() * WaypointDistance;
		if (NavSys)
		{
			FNavLocation Nav;
			if (NavSys->ProjectPointToNavigation(Candidate, Nav, FVector(300.f)))
			{
				OutLocation = Nav.Location;
				return true;
			}
		}

		OutLocation = Candidate;
		return false;
	}
}

EStateTreeRunStatus FStateTreeTask_DirectorOrder::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FBaseEnemyAIInstanceData& Data = GetEnemyData(Context);
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
	if (!Controller) return EStateTreeRunStatus::Failed;

	ABaseEnemy* Enemy = Cast<ABaseEnemy>(Controller->GetPawn());
	if (!Enemy) return EStateTreeRunStatus::Failed;

	const ESquadOrder Order = Controller->CurrentSquadOrder;
	Enemy->UpdateAIState(EEnemyAIState::Patrol);
	Enemy->ShowAlert(FString::Printf(TEXT("D:%s"), *OrderShort(Order)), OrderColor(Order), 2.5f);

	UE_LOG(LogTemp, Warning, TEXT("DIRECTOR ORDER ENTER: %s (%s) | %s"),
		*OrderShort(Order), Controller->bIsSquadLeader ? TEXT("leader") : TEXT("follower"),
		*Controller->GetName());

	Data.DirectorSweepTime = 0.f;
	Data.DirectorSweepSector = 0;
	Data.DirectorHuntRepickTime = 0.f;
	Data.DirectorLookStep = 0;
	Data.DirectorMarchLastSample = FVector::ZeroVector;
	Data.DirectorStuckTime = 0.f;
	Data.LookAroundTimer = 0.f;

	return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FStateTreeTask_DirectorOrder::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FBaseEnemyAIInstanceData& Data = GetEnemyData(Context);
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
	if (!Controller) return EStateTreeRunStatus::Failed;

	ABaseEnemy* Enemy = Cast<ABaseEnemy>(Controller->GetPawn());
	if (!Enemy) return EStateTreeRunStatus::Failed;

	const UEnemyAIConfig* Cfg = Controller->GetAIConfig();

	if (DetectionShouldOverride(Data, Enemy, Cfg))
		return EStateTreeRunStatus::Succeeded;

	if (Controller->CurrentSquadOrder == ESquadOrder::None)
		return EStateTreeRunStatus::Succeeded;

	if (Controller->bSquadDispersalActive)
	{
		Controller->SquadDispersalElapsed += DeltaTime;

		if (Controller->bIsSquadLeader)
		{
			if (!Controller->bSquadDispersalCommandShown)
			{
				FVector Center = FVector::ZeroVector;
				int32 Count = 0;
				TArray<AActor*> Found;
				UGameplayStatics::GetAllActorsOfClass(Enemy->GetWorld(), AEnemyAIController::StaticClass(), Found);
				for (AActor* Actor : Found)
				{
					AEnemyAIController* Member = Cast<AEnemyAIController>(Actor);
					if (Member && Member != Controller && Member->SquadID == Controller->SquadID && Member->GetPawn())
					{
						Center += Member->GetPawn()->GetActorLocation();
						Count++;
					}
				}
				if (Count > 0)
				{
					const FVector ToSquad = (Center / Count - Enemy->GetActorLocation()).GetSafeNormal2D();
					if (!ToSquad.IsNearlyZero())
					{
						Enemy->SetActorRotation(ToSquad.Rotation());
					}
				}

				Enemy->ShowAlert(Controller->SquadDispersalCommandText, FLinearColor(0.4f, 1.f, 0.55f), Controller->SquadDispersalLeaderHoldTime, /*bForceShow=*/true);
				Controller->bSquadDispersalCommandShown = true;
			}

			if (Controller->SquadDispersalElapsed >= Controller->SquadDispersalLeaderHoldTime)
			{
				ReleaseOrder(Controller, Data);
				return EStateTreeRunStatus::Succeeded;
			}
		}
		else if (Controller->SquadDispersalElapsed >= Controller->SquadDispersalFollowerHoldTime)
		{
			ReleaseOrder(Controller, Data);
			return EStateTreeRunStatus::Succeeded;
		}

		return EStateTreeRunStatus::Running;
	}

	if (!Controller->bIsSquadLeader && Controller->LeaderController)
	{
		AEnemyAIController* Leader = Controller->LeaderController;
		if (Leader->CurrentSquadOrder == ESquadOrder::None)
		{
			ReleaseOrder(Controller, Data);
			return EStateTreeRunStatus::Succeeded;
		}
		if (APawn* LeaderPawn = Leader->GetPawn())
		{
			const FVector Target = LeaderPawn->GetActorLocation() + ComputeFormationOffset(Controller, Leader, Cfg->FollowSpacing);
			const bool bMoving = Controller->GetMoveStatus() == EPathFollowingStatus::Moving;
			if (!bMoving || FVector::Dist2D(Target, Data.LastMoveRequestLocation) > 250.f)
			{
				Controller->MoveToLocation(Target, 80.f, false, true, true, true);
				Data.LastMoveRequestLocation = Target;
			}
		}
		return EStateTreeRunStatus::Running;
	}

	const FVector Loc = Enemy->GetActorLocation();
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Enemy->GetWorld());
	auto* PathComp = Controller->GetPathFollowingComponent();

	switch (Controller->CurrentSquadOrder)
	{
	case ESquadOrder::PatrolRoute:
	{
		if (!Controller->SquadMarchDirection.IsNearlyZero() && Controller->SquadMarchDistanceGoal > 0.f)
		{
			if (Data.DirectorMarchLastSample.IsNearlyZero())
			{
				Data.DirectorMarchLastSample = Loc;
			}
			else
			{
				Controller->SquadMarchDistanceTraveled += FVector::Dist2D(Data.DirectorMarchLastSample, Loc);
				Data.DirectorMarchLastSample = Loc;
			}

			if (Controller->SquadMarchDistanceTraveled >= Controller->SquadMarchDistanceGoal)
			{
				StartSquadDispersal(Enemy->GetWorld(), Controller->SquadID);
				return EStateTreeRunStatus::Running;
			}

			const bool bPathIdle = PathComp && PathComp->GetStatus() == EPathFollowingStatus::Idle;
			if (bPathIdle)
			{
				Data.DirectorStuckTime += DeltaTime;
				if (Data.DirectorStuckTime > Controller->SquadStuckReleaseTime)
				{
					UE_LOG(LogTemp, Warning, TEXT("DirectorOrder: march stuck, releasing squad %d"), Controller->SquadID);
					ReleaseSquad(Enemy->GetWorld(), Controller->SquadID);
					ReleaseOrder(Controller, Data);
					return EStateTreeRunStatus::Succeeded;
				}
			}
			else
			{
				Data.DirectorStuckTime = 0.f;
			}

			const float DistToWaypoint = FVector::Dist2D(Loc, Data.DirectorTargetLocation);
			const bool bReachedWaypoint = DistToWaypoint <= Cfg->ArriveRadius * 1.5f
				|| (bPathIdle && DistToWaypoint <= Cfg->ArriveRadius * 2.5f);
			if (bReachedWaypoint || (bPathIdle && Controller->GetMoveStatus() != EPathFollowingStatus::Moving))
			{
				FVector NextWaypoint = Data.DirectorTargetLocation;

				if (Controller->SquadRouteWaypoints.Num() > 0)
				{
					if (bReachedWaypoint)
					{
						Controller->SquadRouteWaypointIndex++;
					}
					if (Controller->SquadRouteWaypointIndex >= Controller->SquadRouteWaypoints.Num())
					{
						StartSquadDispersal(Enemy->GetWorld(), Controller->SquadID);
						return EStateTreeRunStatus::Running;
					}
					NextWaypoint = Controller->SquadRouteWaypoints[Controller->SquadRouteWaypointIndex];
					Controller->SquadMarchDirection = (NextWaypoint - Loc).GetSafeNormal2D();
				}
				else
				{
					ProjectMarchWaypoint(
						NavSys,
						Loc,
						Controller->SquadMarchDirection,
						Controller->SquadMarchWaypointDistance,
						NextWaypoint);
				}

				Data.DirectorTargetLocation = NextWaypoint;
				Controller->DirectorTargetLocation = NextWaypoint;
				Controller->MoveToLocation(NextWaypoint, 100.f, false, true, true, true);
			}

			if (Controller->GetMoveStatus() != EPathFollowingStatus::Moving)
			{
				Controller->MoveToLocation(Data.DirectorTargetLocation, 100.f, false, true, true, true);
			}

			if (Enemy->bDebugVision)
			{
				DrawDebugDirectionalArrow(
					Enemy->GetWorld(),
					Loc,
					Loc + Controller->SquadMarchDirection * 400.f,
					80.f,
					FColor::Cyan,
					false,
					0.f,
					0,
					3.f);
				DrawDebugString(
					Enemy->GetWorld(),
					Loc + FVector(0.f, 0.f, 120.f),
					FString::Printf(TEXT("March %.0f/%.0f"), Controller->SquadMarchDistanceTraveled, Controller->SquadMarchDistanceGoal),
					nullptr,
					FColor::Cyan,
					0.f,
					true);
			}

			return EStateTreeRunStatus::Running;
		}

		{
			const float DistToTarget = FVector::Dist2D(Loc, Data.DirectorTargetLocation);
			const bool bPathIdle = PathComp && PathComp->GetStatus() == EPathFollowingStatus::Idle;
			const bool bArrived = DistToTarget <= Cfg->ArriveRadius
				|| (bPathIdle && DistToTarget <= Cfg->ArriveRadius * 2.5f);
			if (bArrived)
			{
				StartSquadDispersal(Enemy->GetWorld(), Controller->SquadID);
				return EStateTreeRunStatus::Running;
			}

			if (bPathIdle)
			{
				Data.DirectorStuckTime += DeltaTime;
				if (Data.DirectorStuckTime > Controller->SquadStuckReleaseTime)
				{
					UE_LOG(LogTemp, Warning, TEXT("DirectorOrder: PatrolRoute target unreachable, releasing squad %d"), Controller->SquadID);
					ReleaseSquad(Enemy->GetWorld(), Controller->SquadID);
					ReleaseOrder(Controller, Data);
					return EStateTreeRunStatus::Succeeded;
				}
			}
			else
			{
				Data.DirectorStuckTime = 0.f;
			}

			if (Controller->GetMoveStatus() != EPathFollowingStatus::Moving)
			{
				Controller->MoveToLocation(Data.DirectorTargetLocation, 100.f, false, true, true, true);
			}
			return EStateTreeRunStatus::Running;
		}
	}

	case ESquadOrder::Investigate:
	{
		const float DistToTarget = FVector::Dist2D(Loc, Data.DirectorTargetLocation);
		const bool bPathIdle = PathComp && PathComp->GetStatus() == EPathFollowingStatus::Idle;
		const bool bArrived = DistToTarget <= Cfg->ArriveRadius
			|| (bPathIdle && DistToTarget <= Cfg->ArriveRadius * 2.5f);

		if (bArrived)
		{
			Data.LookAroundTimer -= DeltaTime;
			if (Data.LookAroundTimer <= 0.f)
			{
				FRotator Rot = Enemy->GetActorForwardVector().Rotation();
				Rot.Yaw += (Data.DirectorLookStep % 2 == 0) ? 50.f : -50.f;
				Enemy->SetActorRotation(Rot);
				Data.DirectorLookStep++;
				Data.LookAroundTimer = FMath::RandRange(0.8f, 1.6f);
				if (Data.DirectorLookStep >= 4)
				{
					ReleaseSquad(Enemy->GetWorld(), Controller->SquadID);
					ReleaseOrder(Controller, Data);
					return EStateTreeRunStatus::Succeeded;
				}
			}
			return EStateTreeRunStatus::Running;
		}

		if (bPathIdle)
		{
			Data.DirectorStuckTime += DeltaTime;
			if (Data.DirectorStuckTime > Controller->SquadStuckReleaseTime)
			{
				UE_LOG(LogTemp, Warning, TEXT("DirectorOrder: Investigate target unreachable, releasing squad %d"), Controller->SquadID);
				ReleaseSquad(Enemy->GetWorld(), Controller->SquadID);
				ReleaseOrder(Controller, Data);
				return EStateTreeRunStatus::Succeeded;
			}
		}
		else
		{
			Data.DirectorStuckTime = 0.f;
		}

		if (Controller->GetMoveStatus() != EPathFollowingStatus::Moving)
		{
			Controller->MoveToLocation(Data.DirectorTargetLocation, 100.f, false, true, true, true);
		}
		return EStateTreeRunStatus::Running;
	}

	case ESquadOrder::Sweep:
	{
		Data.DirectorSweepTime += DeltaTime;
		if (Data.DirectorSweepTime >= Cfg->SweepDuration)
		{
			ReleaseSquad(Enemy->GetWorld(), Controller->SquadID);
			ReleaseOrder(Controller, Data);
			return EStateTreeRunStatus::Succeeded;
		}
		if (PathComp && PathComp->GetStatus() == EPathFollowingStatus::Idle)
		{
			const float Radius = FMath::Clamp(300.f + Data.DirectorSweepTime * 50.f, 300.f, Cfg->SweepRadius);
			const float Yaw = Data.DirectorSweepSector * 45.f;
			const FVector Dir = FVector::ForwardVector.RotateAngleAxis(Yaw, FVector::UpVector);
			const FVector P = Data.DirectorTargetLocation + Dir * FMath::RandRange(200.f, Radius);

			FNavLocation Nav;
			if (NavSys && NavSys->ProjectPointToNavigation(P, Nav, FVector(150.f)))
			{
				Controller->MoveToLocation(Nav.Location, 80.f, false, true, true, true);
			}

			Data.DirectorSweepSector = (Data.DirectorSweepSector + 1) % 8;
		}
		return EStateTreeRunStatus::Running;
	}

	case ESquadOrder::Hunt:
	{
		Data.DirectorHuntRepickTime -= DeltaTime;
		const bool bIdle = PathComp && PathComp->GetStatus() == EPathFollowingStatus::Idle;
		if (Data.DirectorHuntRepickTime <= 0.f || bIdle)
		{
			Data.DirectorHuntRepickTime = Cfg->HuntRepickInterval;
			FVector Anchor = Data.DirectorTargetLocation;
			if (ABaseCharacter* Player = Controller->GetClosestPlayer())
			{
				Anchor = Player->GetActorLocation();
			}

			FNavLocation Nav;
			if (NavSys && NavSys->GetRandomReachablePointInRadius(Anchor, Cfg->HuntConvergeRadius, Nav))
			{
				Controller->MoveToLocation(Nav.Location, 100.f);
			}
		}
		return EStateTreeRunStatus::Running;
	}

	default:
		ReleaseOrder(Controller, Data);
		return EStateTreeRunStatus::Succeeded;
	}
}

void FStateTreeTask_DirectorOrder::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FBaseEnemyAIInstanceData& Data = GetEnemyData(Context);
	if (AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner()))
	{
		ReleaseOrder(Controller, Data);
	}
	FBaseEnemyStateTreeTask::ExitState(Context, Transition);
}
