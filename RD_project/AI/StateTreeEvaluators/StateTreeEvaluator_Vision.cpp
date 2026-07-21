// Fill out your copyright notice in the Description page of Project Settings.
#if ENABLE_DRAW_DEBUG
static TAutoConsoleVariable<int32> CVarEnemyDebug(
    TEXT("ai.EnemyDebug"), 0,
    TEXT("Master toggle for enemy debug (state HUD + vision cones)"), ECVF_Default);
#endif
#include "StateTreeEvaluator_Vision.h"
#include "StateTreeExecutionContext.h"
#include "EnemyAIController.h"
#include "EnemyAIConfig.h"
#include "BaseCharacter.h"
#include "DrawDebugHelpers.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "BaseEnemy.h"

void FStateTreeEvaluator_Vision::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    FStateTreeEvaluatorCommonBase::Tick(Context, DeltaTime);

    FBaseEnemyAIInstanceData* DataPtr = Context.GetInstanceDataPtr<FBaseEnemyAIInstanceData>(*this);
    if (!DataPtr) return;
    auto& Data = *DataPtr;

    AEnemyAIController* AIController = Cast<AEnemyAIController>(Context.GetOwner());
    if (!AIController) return;

    ABaseEnemy* Enemy = Cast<ABaseEnemy>(AIController->GetPawn());
    if (!Enemy || !Enemy->HasAuthority()) return;

    const UEnemyAIConfig* Cfg = AIController->GetAIConfig();
    
    Enemy->VisualThreat = Data.VisualThreat;
    {
        const float Target = FMath::Max3(Data.VisualThreat, Enemy->AudioThreat, Enemy->TouchThreat);
        const float Rate = (Target > Data.AwarenessLevel) ? 6.0f : 3.5f;
        Data.AwarenessLevel = FMath::Clamp(FMath::FInterpTo(Data.AwarenessLevel, Target, DeltaTime, Rate), 0.f, 1.f);
        Enemy->AwarenessLevel = Data.AwarenessLevel;
    }

    
    bool bDraw = Enemy->bDebugVision;
#if ENABLE_DRAW_DEBUG
    bDraw = bDraw || (CVarEnemyDebug.GetValueOnAnyThread() != 0);
#endif

    FVector EyeLocation = Enemy->GetActorLocation() + FVector(0, 0, 60.f);
    if (Enemy->GetMesh() && !Cfg->HeadBoneName.IsNone() && Enemy->GetMesh()->DoesSocketExist(Cfg->HeadBoneName))
    {
        EyeLocation = Enemy->GetMesh()->GetSocketLocation(Cfg->HeadBoneName);
    }
    const FVector Forward = Enemy->GetActorForwardVector();

    if (bDraw)
    {
        FString StateStr = TEXT("UNKNOWN");
        FColor StateColor = FColor::White;
        switch (Enemy->CurrentState)
        {
        case EEnemyAIState::Patrol:      StateStr = TEXT("PATROL");      StateColor = FColor(100, 255, 140); break;
        case EEnemyAIState::Suspicion:   StateStr = TEXT("SUSPICION");   StateColor = FColor::Yellow;        break;
        case EEnemyAIState::Investigate: StateStr = TEXT("INVESTIGATE"); StateColor = FColor(255, 140, 0);   break;
        case EEnemyAIState::Search:      StateStr = TEXT("SEARCH");      StateColor = FColor(255, 165, 0);   break;
        case EEnemyAIState::Chase:       StateStr = TEXT("CHASE");       StateColor = FColor::Red;           break;
        case EEnemyAIState::Attack:      StateStr = TEXT("ATTACK");      StateColor = FColor(200, 0, 0);     break;
        }
        const float SpeedDbg = Enemy->GetVelocity().Size2D();
        FString DebugText = FString::Printf(TEXT("%s   A=%.0f%%   sp=%.0f"), *StateStr, Data.AwarenessLevel * 100.f, SpeedDbg);
        if (Data.bHadLineOfSightLastFrame) DebugText += TEXT(" [LOS]");
        if (Cfg->bStaminaEnabled)
        {
            DebugText += FString::Printf(TEXT("  st=%.0f %s"), Enemy->CurrentStamina, Enemy->bCanSprint ? TEXT("SPRINT") : TEXT("TIRED"));
        }
        DrawDebugString(Enemy->GetWorld(), Enemy->GetActorLocation() + FVector(0, 0, 145.f), DebugText, nullptr, StateColor, 0.f, true, 1.45f);
    }

    ABaseCharacter* Player = AIController->GetClosestPlayer();

    if (Player)
    {
        const FVector PlayerLoc = Player->GetActorLocation() + FVector(0, 0, 40.f);
        const FVector ToPlayer = PlayerLoc - EyeLocation;
        const float Dist = ToPlayer.Size();
        const FVector Dir = ToPlayer.GetSafeNormal();

        
        float distanceFactor = 0.f;
        if (Dist <= Cfg->NearDistance)
            distanceFactor = 1.f;
        else if (Dist < Cfg->MaxVisionDistance)
            distanceFactor = FMath::Lerp(1.f, Cfg->DistanceFactorAtMaxRange,
                (Dist - Cfg->NearDistance) / FMath::Max(1.f, Cfg->MaxVisionDistance - Cfg->NearDistance));

        const FVector Fwd2D = FVector(Forward.X, Forward.Y, 0.f).GetSafeNormal();
        const FVector Dir2D = FVector(Dir.X, Dir.Y, 0.f).GetSafeNormal();
        const float HorizAngle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Fwd2D, Dir2D), -1.f, 1.f)));
        const float VertAngle = FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(ToPlayer.Z), FMath::Max(1.f, FVector(ToPlayer.X, ToPlayer.Y, 0.f).Size())));

        float angleFactor = 0.f;
        if (VertAngle <= Cfg->VerticalHalfAngleDeg)
        {
            if (HorizAngle <= Cfg->MainConeHalfAngleDeg)            angleFactor = 1.f;
            else if (HorizAngle <= Cfg->PeripheralConeHalfAngleDeg) angleFactor = Cfg->PeripheralAngleFactor;
        }

        bool bLOS = true;
        if (Cfg->bRequireLineOfSight)
        {
            FHitResult Hit;
            FCollisionQueryParams Params;
            Params.AddIgnoredActor(Enemy);
            bLOS = !Enemy->GetWorld()->LineTraceSingleByChannel(Hit, EyeLocation, PlayerLoc, ECC_Visibility, Params);
        }

        const float FillRate = (distanceFactor > 0.f && angleFactor > 0.f && bLOS)
            ? Cfg->BaseFillRatePerSec * angleFactor * distanceFactor : 0.f;

        if (FillRate > 0.f)
        {
            Data.VisualThreat = FMath::Clamp(Data.VisualThreat + FillRate * DeltaTime, 0.f, 1.f);
            Data.CurrentTarget = Player;
            Data.LastKnowPlayerLocation = PlayerLoc;
            Data.lastConfirmedTargetLocation = PlayerLoc;
            Enemy->LastConfirmedTargetLocation = PlayerLoc;
            Data.bHadLineOfSightLastFrame = true;
            Data.TimeSinceLastVisual = 0.f;
            Data.AwarenessMemoryTimer = Cfg->CooldownMemoryTime; 
            const FVector Vel = Player->GetVelocity();
            Data.PredictionPlayerLocation = PlayerLoc + Vel * 0.3f;
        }
        else
        {
            Data.TimeSinceLastVisual += DeltaTime;
            if (Data.TimeSinceLastVisual > 0.18f) Data.bHadLineOfSightLastFrame = false;
            Data.AwarenessMemoryTimer = FMath::Max(0.f, Data.AwarenessMemoryTimer - DeltaTime);

            if (Data.TimeSinceLastVisual >= Cfg->DecayDelay)
            {
                const float Floor = (Data.AwarenessMemoryTimer > 0.f) ? Cfg->CooldownBaseline : 0.f;
                Data.VisualThreat = FMath::Max(Floor, Data.VisualThreat - Cfg->DecayRatePerSec * DeltaTime);
            }
        }
        Enemy->VisualThreat = Data.VisualThreat;
    }

   
    if (bDraw && Enemy->GetWorld())
    {
        DrawDebugCone(Enemy->GetWorld(), EyeLocation, Forward, Cfg->MaxVisionDistance,
            FMath::DegreesToRadians(Cfg->MainConeHalfAngleDeg), FMath::DegreesToRadians(Cfg->VerticalHalfAngleDeg),
            16, FColor::Red, false, -1.f, 0, 0.5f);
        DrawDebugCone(Enemy->GetWorld(), EyeLocation, Forward, Cfg->MaxVisionDistance,
            FMath::DegreesToRadians(Cfg->PeripheralConeHalfAngleDeg), FMath::DegreesToRadians(Cfg->VerticalHalfAngleDeg),
            16, FColor::Yellow, false, -1.f, 0, 0.5f);
        DrawDebugLine(Enemy->GetWorld(), EyeLocation, EyeLocation + Forward * 600.f, FColor::Green, false, -1.f, 0, 0.5f);

        const bool bHasActiveContact = (Data.AwarenessMemoryTimer > 0.f) || Data.bIsInvestigatingLastContact || Data.bHadLineOfSightLastFrame;
        if (bHasActiveContact && !Data.lastConfirmedTargetLocation.IsNearlyZero())
        {
            DrawDebugSphere(Enemy->GetWorld(), Data.lastConfirmedTargetLocation, 40.f, 12, FColor::Yellow, false, -1.f, 0, 0.5f);
            const FString LkpText = Data.bHadLineOfSightLastFrame ? TEXT("LOS") : TEXT("LKP");
            DrawDebugString(Enemy->GetWorld(), Data.lastConfirmedTargetLocation + FVector(0, 0, 60.f), LkpText, nullptr, FColor::Yellow, 0.f, true, 1.3f);
        }
    }
}
