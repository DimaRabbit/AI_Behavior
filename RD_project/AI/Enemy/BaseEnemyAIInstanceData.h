// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "StateTreeTypes.h"
#include "CoreMinimal.h"
#include "EnemyAIDirector.h"
#include "SquadOrder.h"
#include "StateTreeInstanceData.h"
#include "BaseEnemyAIInstanceData.generated.h"

USTRUCT(BlueprintType)
struct  RD_PROJECT_API FBaseEnemyAIInstanceData
{
	GENERATED_BODY()

	UPROPERTY()
	FVector LastKnowPlayerLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float AwarenessLevel = 0.0f;

	UPROPERTY()
	AActor* CurrentTarget = nullptr;

	UPROPERTY()
	FVector LastNoiseLocation = FVector::ZeroVector;

	UPROPERTY()
	float TimeSinceLastSeen = 0.0f;

	UPROPERTY()
	bool bIsHiddingSpotCheck = false;

	UPROPERTY()
	FVector CurrentPatrolPoint = FVector::ZeroVector;

	UPROPERTY()
	int32 LocalSearchIndex = 0;

	UPROPERTY()
	bool bDoingLocalSearch = false;

	UPROPERTY()
	FVector LastMoveRequestLocation = FVector::ZeroVector;

	UPROPERTY()
	bool bInvestigatePointSelected = false;

	UPROPERTY()
	FVector CurrentInvestigatePoint = FVector::ZeroVector;

	UPROPERTY()
	TArray<FVector> SearchPoint;

	UPROPERTY()
	int32 CurrentSearchPointIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TimeSinceLastVisual =  999.f;

	UPROPERTY()
	float TimeSinceLastNoise = 0.0f;

	UPROPERTY()
	bool bCanSeePlayer = false;

	UPROPERTY()
	bool bHasValidTarget = false;

	UPROPERTY()
	bool bHasFreshNoise = false;

	UPROPERTY()
	float NoiseConfidence = 0.f;

	UPROPERTY()
	FVector NoiseDirection = FVector::ZeroVector;
	
	UPROPERTY()
	float PatrolWaitTime = 0.f;

	UPROPERTY()
	bool bWaitingOnPatrolPoint = false;

	UPROPERTY()
	bool bPatrolMoveRequest = false;

	UPROPERTY()
	FVector PatrolAnchor = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float VisualThreat = 0.f;

	UPROPERTY()
	float AudioThreat = 0.f;

	UPROPERTY()
	float SearchThreat = 0.f;

	UPROPERTY()
	float GlobalThreat = 0.f;

	UPROPERTY()
	FVector PredictionPlayerLocation = FVector::ZeroVector;

	UPROPERTY()
	float PredictionStrenght = 0.f;

	UPROPERTY()
	float FlankSide = 1.f;

	UPROPERTY()
	float TimeUtilFlankChange = 0.0f;

	UPROPERTY()
	class AEnemyAIDirector* AIDirector = nullptr;

	UPROPERTY()
	FVector AssignedSearchArea = FVector::ZeroVector;

	UPROPERTY()
	bool bIsInGroup = false;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector lastConfirmedTargetLocation = FVector::ZeroVector;

	UPROPERTY()
	float lastContactTime = 0.f;

	UPROPERTY()
	bool bIsInvestigatingLastContact = false;

	UPROPERTY()
	int32 InvestigationRadiusStep = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TouchThreat = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float TimeSinceLastTouch = 999.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FVector LastTouchLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bHasTouchContact = false;

	UPROPERTY()
	float TimeAtHighAwareness = 0.f;

	UPROPERTY()
	float LookAroundTimer = 0.f;

	UPROPERTY()
	int32 LookAroundStep = 0;

	UPROPERTY()
	float LookAroundBaseYaw = 0.f;

	UPROPERTY()
	float LookAroundTargetYaw = 0.f;

	UPROPERTY()
	float LookAroundTurnSpeedMul = 1.f;

	UPROPERTY()
	bool bQuickGlancePoint = false;

	UPROPERTY()
	bool bObstacleAhead = false;

	UPROPERTY()
	bool bObstacleInspect = false;

	UPROPERTY()
	int32 SearchSectorIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Director")
	FVector DirectorTargetLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Director")
	ESquadOrder CurrentSquadOrder = ESquadOrder::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Director")
	float DirectorPressure = 0.f;

	UPROPERTY()
	bool bShouldChase = false;

	UPROPERTY()
	bool bShouldSearch = false;

	UPROPERTY()
	bool bShouldReturnToPatrol = false;

	UPROPERTY()
	float SuspicionTimer = 0.f;
	
	UPROPERTY()
	float InvestigateElapsed = 0.f;

	UPROPERTY()
	FVector SearchCenter = FVector::ZeroVector;

	UPROPERTY()
	float SearchTime = 0.f;

	UPROPERTY()
	bool bWaitingAtCenter = false;

	UPROPERTY()
	float CenterWaitTime = 0.f;

	UPROPERTY()
	float SearchPointWaitTimer = 0.f;

	UPROPERTY()
	bool bHadLineOfSightLastFrame = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	USoundWave* Sound = nullptr;
	
	UPROPERTY()
	float DirectorSweepTime = 0.f;

	UPROPERTY()
	int32 DirectorSweepSector = 0;

	UPROPERTY()
	float DirectorHuntRepickTime = 0.f;

	UPROPERTY()
	int32 DirectorLookStep = 0;

	UPROPERTY()
	FVector DirectorMarchLastSample = FVector::ZeroVector;

	UPROPERTY()
	float DirectorStuckTime = 0.f;
	
	UPROPERTY()
	float ChaseStuckTime = 0.f;
	
	UPROPERTY()
	float AwarenessMemoryTimer = 0.f;

	UPROPERTY()
	FVector CurrentInvestigateTarget = FVector::ZeroVector;
};
