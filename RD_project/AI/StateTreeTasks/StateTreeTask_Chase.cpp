// Fill out your copyright notice in the Description page of Project Settings.


#include "StateTreeTask_Chase.h"
#include "StateTreeExecutionContext.h"
#include "BaseEnemy.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "BaseCharacter.h"
#include "GameFramework/Character.h"
#include "EnemyAIController.h"
#include "EnemyAIConfig.h"
#include "EnemyAISettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/PathFollowingComponent.h"
#include "Kismet/KismetSystemLibrary.h"

EStateTreeRunStatus FStateTreeTask_Chase::EnterState(FStateTreeExecutionContext& Context,
	const FStateTreeTransitionResult& Transition) const
{
	auto& Data = GetEnemyData(Context);
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
	ABaseEnemy* Enemy = Cast<ABaseEnemy>(Controller->GetPawn());

	if (!Enemy)
	{
		return EStateTreeRunStatus::Failed;
	}

	UE_LOG(LogTemp, Warning, TEXT("=== CHASE STARTED ==="));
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
	Enemy->UpdateAIState(EEnemyAIState::Chase);
	Enemy->ShowAlert("CHASE", FLinearColor::Red, 1.5f);

	Data.TimeSinceLastSeen = 0.f;   
	Data.ChaseStuckTime = 0.f;      

	return EStateTreeRunStatus::Running;

}

EStateTreeRunStatus FStateTreeTask_Chase::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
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

	ABaseCharacter* Player = Cast<ABaseCharacter>(Data.CurrentTarget);
	if (!Player)
	{
		Player = Controller->GetClosestPlayer();
		Data.CurrentTarget = Player;
	}
	if (!Player)
	{
		return EStateTreeRunStatus::Running;
	}

	const FVector EnemyLocation = Enemy->GetActorLocation();
	const FVector PlayerLocation = Player->GetActorLocation();
	const float Distance = FVector::Dist(EnemyLocation, PlayerLocation);

	
	const float Speed2D = Enemy->GetVelocity().Size2D();
	if (Distance > Cfg->ReachRange && Speed2D < 20.f)
		Data.ChaseStuckTime += DeltaTime;
	else
		Data.ChaseStuckTime = 0.f;

	if (Data.ChaseStuckTime >= Cfg->StuckGiveUpTime)
	{
		UE_LOG(LogTemp, Warning, TEXT("CHASE GIVE UP (target unreachable)"));
		Data.lastConfirmedTargetLocation = PlayerLocation;
		Data.CurrentTarget = nullptr;
		Data.bIsInvestigatingLastContact = true;
		Data.ChaseStuckTime = 0.f;
		return EStateTreeRunStatus::Failed;
	}

	bool bHasLOS = false;
	{
		const FVector EyeLoc = EnemyLocation + FVector(0.f, 0.f, 60.f);
		const FVector TargetEye = PlayerLocation + FVector(0.f, 0.f, 40.f);
		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Enemy);
		Params.AddIgnoredActor(Player);
		bHasLOS = !Enemy->GetWorld()->LineTraceSingleByChannel(Hit, EyeLoc, TargetEye, ECC_Visibility, Params);
	}
	FVector ChaseTarget;

	if (bHasLOS)
	{
		Data.lastConfirmedTargetLocation = PlayerLocation; 
		Data.TimeSinceLastSeen = 0.f;
		ChaseTarget = PlayerLocation;                      
	}
	else
	{
		ChaseTarget = Data.lastConfirmedTargetLocation;   
		Data.TimeSinceLastSeen += DeltaTime;

		const float DistToLKP = FVector::Dist(EnemyLocation, ChaseTarget);
		
		const bool bReachedLKP = (DistToLKP <= Cfg->ReachRange) && (Data.TimeSinceLastSeen >= 0.5f);
		if (bReachedLKP || Data.TimeSinceLastSeen >= Cfg->ChaseLoseGrace)
		{
			UE_LOG(LogTemp, Warning, TEXT("CHASE -> lost LOS -> Search"));
			Data.CurrentTarget = nullptr;
			Data.bIsInvestigatingLastContact = true;
			Data.TimeSinceLastSeen = 0.f;
			return EStateTreeRunStatus::Failed;           
		}
	}

	const float RepathDistance = 200.f;
	if (Controller->GetMoveStatus() != EPathFollowingStatus::Moving ||
		FVector::DistSquared(Data.LastMoveRequestLocation, ChaseTarget) > FMath::Square(RepathDistance))
	{
		Controller->MoveToLocation(ChaseTarget, 80.f, false, true, true, true);
		Data.LastMoveRequestLocation = ChaseTarget;
	}

	return EStateTreeRunStatus::Running;
}

void FStateTreeTask_Chase::ExitState(FStateTreeExecutionContext& Context,
                                     const FStateTreeTransitionResult& Transition) const
{
	FBaseEnemyStateTreeTask::ExitState(Context, Transition);
}
