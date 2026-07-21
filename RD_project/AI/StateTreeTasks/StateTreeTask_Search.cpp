#include "StateTreeTask_Search.h"
#include "BaseEnemy.h"
#include "EnemyAIController.h"
#include "EnemyAIConfig.h"
#include "EnemyAISettings.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "StateTreeExecutionContext.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/GameplayStatics.h"

static void StartSearchAtCenter(FBaseEnemyAIInstanceData& Data, ABaseEnemy* Enemy,
    AEnemyAIController* Controller, const UEnemyAIConfig* Cfg, const FVector& Center)
{
    Data.SearchCenter = Center;
    Data.SearchPoint.Empty();
    Data.CurrentSearchPointIndex = 0;
    Data.bWaitingAtCenter = true;
    Data.CenterWaitTime = Cfg->SearchCenterWaitTime;
    Data.SearchPointWaitTimer = 0.f;

    const int32 NumPts = FMath::Max(Cfg->SearchPointCount, 1);
    const float BaseYaw = Enemy->GetActorRotation().Yaw;
    UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(Enemy->GetWorld());
    for (int32 i = 0; i < NumPts; ++i)
    {
        const float Ang = BaseYaw + (360.f / (float)NumPts) * (float)i;
        FVector Offset = FRotator(0.f, Ang, 0.f).Vector() * Cfg->SearchRadius;
        Offset.Z = 0.f;
        const FVector Point = Center + Offset;
        FNavLocation NavPoint;
        if (Nav && Nav->ProjectPointToNavigation(Point, NavPoint, FVector(100.f)))
            Data.SearchPoint.Add(NavPoint.Location);
        else
            Data.SearchPoint.Add(Point);
    }
    Controller->MoveToLocation(Center, Cfg->SearchReachRadius, false, true, true, true);
}

EStateTreeRunStatus FStateTreeTask_Search::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    auto& Data = GetEnemyData(Context);
    AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
    if (!Controller) return EStateTreeRunStatus::Failed;
    
    ABaseEnemy* Enemy = Cast<ABaseEnemy>(Controller->GetPawn());
    if (!Enemy) return EStateTreeRunStatus::Failed;

    const UEnemyAIConfig* Cfg = Controller->GetAIConfig();

    Enemy->ShowAlert("SEARCH AREA", FLinearColor::Red, 2.5f);
    Enemy->UpdateAIState(EEnemyAIState::Search);
    if (Cfg)
    {
        Enemy->SetWalkSpeedTier(Cfg->GaitWalkSpeeds);
    }
    UE_LOG(LogTemp, Warning, TEXT("=== SEARCH STARTED ==="));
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
    FVector Center = Data.lastConfirmedTargetLocation;
    if (Center.IsNearlyZero()) Center = Data.LastKnowPlayerLocation;
    if (Center.IsNearlyZero()) Center = Enemy->GetActorLocation();

    Data.SearchSectorIndex = 0;
    Data.bIsInvestigatingLastContact = true;
    Data.SearchTime = 0.f;

    StartSearchAtCenter(Data, Enemy, Controller, Cfg, Center);

    return EStateTreeRunStatus::Running;
}

EStateTreeRunStatus FStateTreeTask_Search::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    auto& Data = GetEnemyData(Context);

    const AEnemyAIController* CtrlForCfg = Cast<AEnemyAIController>(Context.GetOwner());
    const UEnemyAIConfig* Cfg = CtrlForCfg ? CtrlForCfg->GetAIConfig() : GetDefault<UEnemyAIConfig>();

    Data.SearchTime += DeltaTime;
    if (Data.SearchTime >= Cfg->SearchDuration)
    {
        Data.bShouldReturnToPatrol = true;
        return EStateTreeRunStatus::Failed;
    }
    
    AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
    if (!Controller) return EStateTreeRunStatus::Failed;
    
    ABaseEnemy* Enemy = Cast<ABaseEnemy>(Controller->GetPawn());
    if (!Enemy) return EStateTreeRunStatus::Failed;

    
    if (Data.CurrentTarget &&
     Data.VisualThreat >= Cfg->ChaseVisualThreshold)
    {
        Data.bShouldChase = true;
        return EStateTreeRunStatus::Succeeded;
    }

    const FVector LiveLKP = Enemy->LastConfirmedTargetLocation;
    if (!LiveLKP.IsNearlyZero() && FVector::Dist2D(Data.SearchCenter, LiveLKP) > 150.f)
    {
        UE_LOG(LogTemp, Warning, TEXT("Search: перецел на новую LKP (сдвиг %.0f см)"),
            FVector::Dist2D(Data.SearchCenter, LiveLKP));
        Data.SearchTime = 0.f;
        StartSearchAtCenter(Data, Enemy, Controller, Cfg, LiveLKP);
        return EStateTreeRunStatus::Running;
    }

    auto* PathComp = Controller->GetPathFollowingComponent();
    
    if (Data.bWaitingAtCenter)
    {
        const float DistToCenter = FVector::Dist2D(Enemy->GetActorLocation(), Data.SearchCenter);
        const bool bPathIdle = (PathComp && PathComp->GetStatus() == EPathFollowingStatus::Idle);
        const bool bAtCenter = DistToCenter <= FMath::Max(Cfg->SearchReachRadius, 70.f);

        if (bAtCenter)
        {
            Data.CenterWaitTime -= DeltaTime;
            Enemy->SetActorRotation(
                FMath::RInterpTo(
                    Enemy->GetActorRotation(),
                    UKismetMathLibrary::FindLookAtRotation(Enemy->GetActorLocation(), Data.SearchCenter),
                    DeltaTime, 3.f));
            if (Data.CenterWaitTime <= 0.f)
            {
                Data.bWaitingAtCenter = false;
            }
        }
        else if (bPathIdle)
        {
            Controller->MoveToLocation(Data.SearchCenter, Cfg->SearchReachRadius, false, true, true, true);
        }

        return EStateTreeRunStatus::Running;
    }
    
    if (PathComp && PathComp->GetStatus() == EPathFollowingStatus::Idle)
    {
        if (Data.SearchPointWaitTimer > 0.f)
        {
            Data.SearchPointWaitTimer -= DeltaTime;
            Enemy->SetActorRotation(FMath::RInterpTo(Enemy->GetActorRotation(),
                Enemy->GetActorRotation() + FRotator(0.f, 40.f, 0.f), DeltaTime, 0.6f));
            return EStateTreeRunStatus::Running;
        }

        if (Data.CurrentSearchPointIndex < Data.SearchPoint.Num())
        {
            Controller->MoveToLocation(Data.SearchPoint[Data.CurrentSearchPointIndex], Cfg->SearchReachRadius, false, true, true, true);
            Data.CurrentSearchPointIndex++;
            Data.SearchPointWaitTimer = Cfg->SearchPointWaitTime;
        }
        else
        {
            Data.CurrentSearchPointIndex = 0;
        }
    }

    return EStateTreeRunStatus::Running;
}

void FStateTreeTask_Search::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    auto& Data = GetEnemyData(Context);
    Data.bIsInvestigatingLastContact = false;
    Data.SearchSectorIndex = 0;
    Data.SearchTime = 0.f;
    Data.CurrentSearchPointIndex = 0;
    Data.bWaitingAtCenter = false;
    Data.CenterWaitTime = 0.f;
    Data.SearchPointWaitTimer = 0.f;

    FBaseEnemyStateTreeTask::ExitState(Context, Transition);
}
