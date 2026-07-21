// Fill out your copyright notice in the Description page of Project Settings.

#include "EnemyAIDirector.h"
#include "EnemyDirectorConfig.h"
#include "BaseEnemy.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "NavigationSystem.h"

AEnemyAIDirector::AEnemyAIDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 6.0f;
	bReplicates = false; 
}

void AEnemyAIDirector::BeginPlay()
{
	Super::BeginPlay();

	if (!HasAuthority())
	{
		SetActorTickEnabled(false);
		return;
	}

	
	if (DirectorConfig)
	{
		MinEnemiesInGroup        = DirectorConfig->MinEnemiesInGroup;
		MaxEnemiesInGroup        = DirectorConfig->MaxEnemiesInGroup;
		DirectorDecisionInterval = DirectorConfig->DirectorDecisionInterval;
		EarlyPhaseEnd            = DirectorConfig->EarlyPhaseEnd;
		MidPhaseEnd              = DirectorConfig->MidPhaseEnd;
		DirectorPlanRadius       = DirectorConfig->DirectorPlanRadius;
		GroupPatrolDistance      = DirectorConfig->GroupPatrolDistance;
		GroupPatrolWaypointDistance = DirectorConfig->GroupPatrolWaypointDistance;
		InitialOrderDelay        = DirectorConfig->InitialOrderDelay;
	}

	MatchSeed = FMath::Rand();
	UE_LOG(LogTemp, Warning, TEXT("=== DIRECTOR: match seed %d ==="), MatchSeed);

	UpdateAllEnemiesList();

	if (bDirectorEnabled)
	{
		GetWorldTimerManager().SetTimer(InitialOrderTimer, this, &AEnemyAIDirector::IssueInitialOrder, FMath::Max(0.5f, InitialOrderDelay), false);
	}
}

void AEnemyAIDirector::IssueInitialOrder()
{
	if (!HasAuthority() || !bDirectorEnabled) return;

	UpdateAllEnemiesList();

	int32 Available = 0;
	for (AEnemyAIController* C : AllControllers)
		if (C && C->CurrentSquadOrder == ESquadOrder::None && C->bDirectorTaskCompleted)
			Available++;

	if (Available == 0)
	{
		GetWorldTimerManager().SetTimer(InitialOrderTimer, this, &AEnemyAIDirector::IssueInitialOrder, 1.f, false);
		return;
	}

	const int32 GroupSize = FMath::RandRange(MinEnemiesInGroup, MaxEnemiesInGroup);
	UE_LOG(LogTemp, Warning, TEXT("Director [t=%.0f] INITIAL ORDER -> PatrolRoute | group %d | free %d"),
		MatchTime, GroupSize, Available);

	CreateEnemyGroup(GroupSize, PickDirectorLocation(), ESquadOrder::PatrolRoute);
	LastUpdateTime = 0.f;
}

void AEnemyAIDirector::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!HasAuthority() || !bDirectorEnabled) return;

	MatchTime += DeltaTime;
	LastUpdateTime += DeltaTime;

	if (LastUpdateTime >= DirectorDecisionInterval)
	{
		LastUpdateTime = 0.f;
		UpdateAllEnemiesList();
		DecideAndAssign();
	}
}

void AEnemyAIDirector::UpdateAllEnemiesList()
{
	AllControllers.Empty();
	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(GetWorld(), AEnemyAIController::StaticClass(), Found);
	for (AActor* Actor : Found)
	{
		if (AEnemyAIController* C = Cast<AEnemyAIController>(Actor))
			AllControllers.Add(C);
	}
}

ESquadOrder AEnemyAIDirector::PickOrderForPhase() const
{
	const float R = FMath::FRand();
	if (MatchTime < EarlyPhaseEnd)
	{
		return (R < 0.7f) ? ESquadOrder::PatrolRoute : ESquadOrder::Investigate;
	}
	if (MatchTime < MidPhaseEnd)
	{
		return (R < 0.45f) ? ESquadOrder::PatrolRoute
			 : (R < 0.75f) ? ESquadOrder::Sweep
			 :               ESquadOrder::Investigate;
	}
	return (R < 0.5f) ? ESquadOrder::Hunt
		 : (R < 0.8f) ? ESquadOrder::Sweep
		 :              ESquadOrder::PatrolRoute;
}

FVector AEnemyAIDirector::PickDirectorLocation() const
{
	
	if (PatrolRoutePoint.Num() > 0)
	{
		const int32 Idx = FMath::RandRange(0, PatrolRoutePoint.Num() - 1);
		if (PatrolRoutePoint[Idx])
			return PatrolRoutePoint[Idx]->GetActorLocation();
	}
	
	if (UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		FNavLocation Nav;
		if (NavSys->GetRandomReachablePointInRadius(GetActorLocation(), DirectorPlanRadius, Nav))
			return Nav.Location;
	}
	return GetActorLocation() + FMath::VRand() * 1600.f;
}

FVector AEnemyAIDirector::PickSquadMarchDirection(const FVector& SquadCentroid, const FVector& SuggestedTarget) const
{
	if (PatrolRoutePoint.Num() >= 2)
	{
		int32 BestIdx = 0;
		float BestDistSq = FLT_MAX;
		for (int32 i = 0; i < PatrolRoutePoint.Num(); ++i)
		{
			if (!PatrolRoutePoint[i]) continue;
			const float DistSq = FVector::DistSquared(SquadCentroid, PatrolRoutePoint[i]->GetActorLocation());
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				BestIdx = i;
			}
		}

		const int32 NextIdx = (BestIdx + 1) % PatrolRoutePoint.Num();
		if (PatrolRoutePoint[BestIdx] && PatrolRoutePoint[NextIdx])
		{
			FVector Dir = PatrolRoutePoint[NextIdx]->GetActorLocation() - PatrolRoutePoint[BestIdx]->GetActorLocation();
			Dir.Z = 0.f;
			if (!Dir.IsNearlyZero())
			{
				return Dir.GetSafeNormal();
			}
		}
	}

	FVector Dir = SuggestedTarget - SquadCentroid;
	Dir.Z = 0.f;
	if (Dir.SizeSquared() > FMath::Square(200.f))
	{
		return Dir.GetSafeNormal();
	}

	const float Yaw = FMath::FRandRange(0.f, 360.f);
	return FRotator(0.f, Yaw, 0.f).Vector().GetSafeNormal2D();
}

void AEnemyAIDirector::DecideAndAssign()
{
	
	int32 Available = 0;
	for (AEnemyAIController* C : AllControllers)
		if (C && C->CurrentSquadOrder == ESquadOrder::None && C->bDirectorTaskCompleted)
			Available++;

	if (Available == 0) return;

	const ESquadOrder Order = PickOrderForPhase();
	const int32 GroupSize = FMath::RandRange(MinEnemiesInGroup, MaxEnemiesInGroup);

	UE_LOG(LogTemp, Warning, TEXT("Director [t=%.0f] -> %s | group %d | free %d"),
		MatchTime, *UEnum::GetValueAsString(Order), GroupSize, Available);

	CreateEnemyGroup(GroupSize, PickDirectorLocation(), Order);
}

void AEnemyAIDirector::CreateEnemyGroup(int32 Count, FVector StartLocation, ESquadOrder Order)
{
	if (AllControllers.Num() == 0) return;

	TArray<AEnemyAIController*> Available;
	for (AEnemyAIController* C : AllControllers)
		if (C && C->CurrentSquadOrder == ESquadOrder::None && C->bDirectorTaskCompleted)
			Available.Add(C);

	if (Available.Num() == 0) return;

	const int32 NewSquadID = NextSquadID++;
	const int32 ActualCount = FMath::Min(Count, Available.Num());
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	AEnemyAIController* SquadLeader = nullptr;
	TArray<AEnemyAIController*> Assigned;

	for (int32 i = 0; i < ActualCount; i++)
	{
		const int32 Index = FMath::RandRange(0, Available.Num() - 1);
		AEnemyAIController* Controller = Available[Index];
		Available.RemoveAt(Index);
		Assigned.Add(Controller);

		Controller->SquadID = NewSquadID;
		Controller->SquadMemberIndex = i;

		if (i == 0)
		{
			Controller->bIsSquadLeader = true;
			Controller->LeaderController = nullptr;
			SquadLeader = Controller;
		}
		else
		{
			Controller->bIsSquadLeader = false;
			Controller->LeaderController = SquadLeader;
		}

		Controller->CurrentSquadOrder = Order;
		Controller->bDirectorTaskCompleted = false;
		Controller->DirectorPressure = (Order == ESquadOrder::Hunt) ? 1.0f : 0.7f;
		Controller->SquadMarchDirection = FVector::ZeroVector;
		Controller->SquadMarchStart = FVector::ZeroVector;
		Controller->SquadMarchDistanceTraveled = 0.f;
		Controller->SquadMarchDistanceGoal = 0.f;
		Controller->SquadMarchWaypointDistance = GroupPatrolWaypointDistance;
		Controller->SquadRouteWaypoints.Reset();
		Controller->SquadRouteWaypointIndex = 0;
		Controller->bSquadDispersalActive = false;
		Controller->SquadDispersalElapsed = 0.f;
		Controller->bSquadDispersalCommandShown = false;
		Controller->SquadDispersalFollowerHoldTime = DirectorConfig
			? DirectorConfig->SquadDispersalFollowerHoldTime : 1.f;
		Controller->SquadDispersalLeaderHoldTime = DirectorConfig
			? DirectorConfig->SquadDispersalLeaderHoldTime : 3.f;
		Controller->SquadDispersalCommandText = DirectorConfig
			? DirectorConfig->SquadDispersalCommandText : TEXT("CHECK THE AREA!");
		Controller->SquadStuckReleaseTime = DirectorConfig
			? DirectorConfig->SquadStuckReleaseTime : 6.f;
	}

	if (Order == ESquadOrder::PatrolRoute && Assigned.Num() > 0)
	{
		FVector SquadCentroid = FVector::ZeroVector;
		int32 ValidMembers = 0;
		for (AEnemyAIController* Member : Assigned)
		{
			if (Member && Member->GetPawn())
			{
				SquadCentroid += Member->GetPawn()->GetActorLocation();
				++ValidMembers;
			}
		}
		if (ValidMembers > 0)
		{
			SquadCentroid /= static_cast<float>(ValidMembers);
		}
		else
		{
			SquadCentroid = StartLocation;
		}

		TArray<FVector> RouteWaypoints;
		if (PatrolRoutePoint.Num() >= 2)
		{
			int32 StartIdx = 0;
			float BestDistSq = FLT_MAX;
			for (int32 i = 0; i < PatrolRoutePoint.Num(); ++i)
			{
				if (!PatrolRoutePoint[i]) continue;
				const float DistSq = FVector::DistSquared(SquadCentroid, PatrolRoutePoint[i]->GetActorLocation());
				if (DistSq < BestDistSq)
				{
					BestDistSq = DistSq;
					StartIdx = i;
				}
			}

			float Accum = 0.f;
			FVector Prev = SquadCentroid;
			const int32 MaxSteps = PatrolRoutePoint.Num() * 3;
			for (int32 Step = 0; Step < MaxSteps && Accum < GroupPatrolDistance; ++Step)
			{
				AActor* Pt = PatrolRoutePoint[(StartIdx + Step) % PatrolRoutePoint.Num()];
				if (!Pt) continue;
				const FVector P = Pt->GetActorLocation();
				Accum += FVector::Dist2D(Prev, P);
				RouteWaypoints.Add(P);
				Prev = P;
			}
		}

		FVector MarchDir;
		FVector FirstWaypoint;
		if (RouteWaypoints.Num() > 0)
		{
			FirstWaypoint = RouteWaypoints[0];
			MarchDir = (FirstWaypoint - SquadCentroid).GetSafeNormal2D();
			if (MarchDir.IsNearlyZero())
			{
				MarchDir = PickSquadMarchDirection(SquadCentroid, StartLocation);
			}
		}
		else
		{
			MarchDir = PickSquadMarchDirection(SquadCentroid, StartLocation);
			FirstWaypoint = SquadCentroid + MarchDir * GroupPatrolWaypointDistance;
			if (NavSys)
			{
				FNavLocation Nav;
				if (NavSys->ProjectPointToNavigation(FirstWaypoint, Nav, FVector(250.f)))
				{
					FirstWaypoint = Nav.Location;
				}
			}
		}

		for (AEnemyAIController* Member : Assigned)
		{
			if (!Member) continue;
			Member->SquadMarchDirection = MarchDir;
			Member->SquadMarchStart = SquadCentroid;
			Member->SquadMarchDistanceTraveled = 0.f;
			Member->SquadMarchDistanceGoal = GroupPatrolDistance;
			Member->SquadMarchWaypointDistance = GroupPatrolWaypointDistance;
			Member->SquadRouteWaypoints = RouteWaypoints;
			Member->SquadRouteWaypointIndex = 0;
			Member->DirectorTargetLocation = FirstWaypoint;
		}

		UE_LOG(LogTemp, Warning, TEXT("Director squad %d: group march %s (%d route pts), goal %.0f cm"),
			NewSquadID,
			RouteWaypoints.Num() > 0 ? TEXT("ALONG ROUTE") : *MarchDir.ToCompactString(),
			RouteWaypoints.Num(),
			GroupPatrolDistance);
	}
	else
	{
		for (AEnemyAIController* Member : Assigned)
		{
			if (!Member) continue;

			FVector Target = StartLocation;
			if (NavSys)
			{
				FNavLocation Nav;
				if (NavSys->GetRandomReachablePointInRadius(StartLocation, 800.f, Nav))
					Target = Nav.Location;
			}
			Member->DirectorTargetLocation = Target;
		}
	}
}
