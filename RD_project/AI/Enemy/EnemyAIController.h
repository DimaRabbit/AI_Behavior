// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GenericTeamAgentInterface.h"
#include "AIController.h"
#include "BaseCharacter.h"
#include "SquadOrder.h"
#include "Components/StateTreeComponent.h"
#include "EnemyAIController.generated.h"


class ABaseEnemy;
class UEnemyAIConfig;

UENUM(BlueprintType)
enum class EEnemyAIState : uint8
{
	Patrol      UMETA(DisplayName = "Patrol"),
	Suspicion   UMETA(DisplayName = "Suspicion"),
	Search      UMETA(DisplayName = "Search"),
	Chase       UMETA(DisplayName = "Chase"),
	Investigate UMETA(DisplayName = "Investigate"),
	Attack      UMETA(DisplayName = "Attack")
};

USTRUCT()
struct FEnemyNoiseEvent
{
	GENERATED_BODY()

	UPROPERTY()
	FVector Location = FVector::ZeroVector;

	UPROPERTY()
	float Loudness = 1.f;
};

UCLASS()
class  RD_PROJECT_API AEnemyAIController : public AAIController
{
	GENERATED_BODY()
public:

	UFUNCTION(BlueprintCallable, Category="AI|Noise", meta=(ToolTip="Шум для одного бота. Loudness 0.2=тихо, 0.5=камень, 1.0=громко."))
	void ReportNoise(FVector Location, float Loudness = 0.5f);

	UFUNCTION(BlueprintCallable, Category="AI|Noise", meta=(WorldContext="WorldContextObject", ToolTip="Шум для всех ботов в радиусе. Вызывать на сервере (OnHit, spawn). Loudness 0.2=тихо, 0.5=камень, 1.0=громко."))
	static void ReportNoiseAtLocation(const UObject* WorldContextObject, FVector Location, float Loudness = 0.5f, float MaxRange = 0.f);

	bool ConsumeNoise(FEnemyNoiseEvent& OutEvent);

private:

	void ReportNoiseInternal(const FVector& Location, float Loudness);

	UFUNCTION(Server, Reliable)
	void ServerReportNoise(FVector Location, float Loudness);

	UPROPERTY()
	TArray<FEnemyNoiseEvent> PendingNoiseEvents;
	
public:

	AEnemyAIController();
	
	virtual void OnPossess(APawn* InPawn);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI")
	UStateTreeComponent* StateTreeComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI")
	UStateTree* DefaultStateTree;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI|Config")
	UEnemyAIConfig* AIConfig = nullptr;
	
	const UEnemyAIConfig* GetAIConfig() const;

	UFUNCTION(BlueprintPure, Category="AI|Config", meta=(DisplayName="Get AI Config"))
	UEnemyAIConfig* GetAIConfigBP() const { return const_cast<UEnemyAIConfig*>(GetAIConfig()); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI")
	class ABaseEnemy* Enemy;

	UPROPERTY(BlueprintReadWrite)
	ESquadOrder CurrentSquadOrder = ESquadOrder::None;

	UPROPERTY(BlueprintReadWrite)
	bool bDirectorTaskCompleted = true;

	UPROPERTY(BlueprintReadWrite)
	FVector DirectorTargetLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadWrite)
	float DirectorPressure = 0.0f;

	UFUNCTION()
	virtual void BeginPlay() override;

	UFUNCTION()
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "AI|Target")
	ABaseCharacter* GetClosestPlayer() const;

	UPROPERTY(BlueprintReadOnly)
	int32 SquadID = -1;

	UPROPERTY(BlueprintReadOnly)
	bool bIsSquadLeader = false;

	UPROPERTY()
	AEnemyAIController* LeaderController = nullptr;

	UPROPERTY()
	int32 SquadMemberIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "AI|Director")
	FVector SquadMarchDirection = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "AI|Director")
	FVector SquadMarchStart = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "AI|Director")
	float SquadMarchDistanceTraveled = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "AI|Director")
	float SquadMarchDistanceGoal = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "AI|Director")
	float SquadMarchWaypointDistance = 700.f;

	UPROPERTY()
	TArray<FVector> SquadRouteWaypoints;

	UPROPERTY()
	int32 SquadRouteWaypointIndex = 0;

	UPROPERTY()
	bool bSquadDispersalActive = false;

	UPROPERTY()
	float SquadDispersalElapsed = 0.f;

	UPROPERTY()
	bool bSquadDispersalCommandShown = false;

	UPROPERTY()
	float SquadDispersalFollowerHoldTime = 1.f;

	UPROPERTY()
	float SquadDispersalLeaderHoldTime = 3.f;

	UPROPERTY()
	FString SquadDispersalCommandText = TEXT("CHECK THE AREA!");

	UPROPERTY()
	float SquadStuckReleaseTime = 6.f;

	UFUNCTION(BlueprintPure, Category = "AI|Director")
	bool UsesDirectorMovement() const { return CurrentSquadOrder != ESquadOrder::None; }

private:
	mutable TArray<TWeakObjectPtr<ABaseCharacter>> CachedPlayers;
	mutable float PlayersCacheStamp = -1000.f;

protected:
	virtual FGenericTeamId GetGenericTeamId() const override
	{
		return FGenericTeamId(1);
	}
};
