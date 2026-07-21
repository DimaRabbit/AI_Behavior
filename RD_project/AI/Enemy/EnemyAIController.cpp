// Fill out your copyright notice in the Description page of Project Settings.


#include "EnemyAIController.h"
#include "EnemyAIConfig.h"
#include "EnemyStateTree.h"
#include "BaseEnemy.h"
#include "BaseEnemyStateTreeTask.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/Engine.h"

AEnemyAIController::AEnemyAIController()
{
	StateTreeComponent = CreateDefaultSubobject<UStateTreeComponent>(TEXT("StateTreeComponent"));
	
}

void AEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	ABaseEnemy* EnemyRef = Cast<ABaseEnemy>(InPawn);
	if (!EnemyRef)
	{
		return;
	}

	// Старт стамины = максимум из конфига (чтобы значение ГД в DA применялось сразу).
	if (const UEnemyAIConfig* Cfg = GetAIConfig())
	{
		EnemyRef->CurrentStamina = Cfg->MaxStamina;
	}

	if (StateTreeComponent)
	{
		FTimerHandle TimerHandle;

		
		GetWorld()->GetTimerManager().SetTimer(TimerHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!IsValid(StateTreeComponent))
			{
				return;
			}

			UStateTree* Tree = DefaultStateTree;
			if (!Tree)
			{
				
				Tree = LoadObject<UStateTree>(nullptr, TEXT("/Game/Developers/Dimich/ST_Enemy.ST_Enemy"));
			}

			if (Tree)
			{
				StateTreeComponent->SetStateTree(Tree);
				UE_LOG(LogTemp, Warning, TEXT("Enemy StateTree set: %s"), *Tree->GetName());
				StateTreeComponent->StartLogic();
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("EnemyAIController: StateTree не назначен (DefaultStateTree) и фоллбэк не найден!"));
			}
		}), 1.0f, false);
	}
}


void AEnemyAIController::BeginPlay()
{
	Super::BeginPlay();
}

void AEnemyAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

}

ABaseCharacter* AEnemyAIController::GetClosestPlayer() const
{
	if (!GetWorld() || !GetPawn()) return nullptr;

	
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - PlayersCacheStamp > 1.0f || CachedPlayers.Num() == 0)
	{
		TArray<AActor*> Found;
		UGameplayStatics::GetAllActorsOfClass(GetWorld(), ABaseCharacter::StaticClass(), Found);
		CachedPlayers.Reset();
		for (AActor* Actor : Found)
		{
			if (ABaseCharacter* P = Cast<ABaseCharacter>(Actor))
			{
				CachedPlayers.Add(P);
			}
		}
		PlayersCacheStamp = Now;
	}

	
	ABaseCharacter* Closest = nullptr;
	float MinDistSq = FLT_MAX;
	const FVector Origin = GetPawn()->GetActorLocation();
	for (const TWeakObjectPtr<ABaseCharacter>& Weak : CachedPlayers)
	{
		ABaseCharacter* Player = Weak.Get();
		if (!Player) continue;
		const float DistSq = FVector::DistSquared(Origin, Player->GetActorLocation());
		if (DistSq < MinDistSq)
		{
			MinDistSq = DistSq;
			Closest = Player;
		}
	}
	return Closest;
}

const UEnemyAIConfig* AEnemyAIController::GetAIConfig() const
{
	return AIConfig ? AIConfig : GetDefault<UEnemyAIConfig>();
}

void AEnemyAIController::ReportNoise(FVector Location, float Loudness)
{
	if (HasAuthority())
	{
		ReportNoiseInternal(Location, Loudness);
	}
	else
	{
		ServerReportNoise(Location, Loudness);
	}
}

void AEnemyAIController::ServerReportNoise_Implementation(FVector Location, float Loudness)
{
	ReportNoiseInternal(Location, Loudness);
}

void AEnemyAIController::ReportNoiseInternal(const FVector& Location, float Loudness)
{
	if (!HasAuthority())
	{
		return;
	}

	const UEnemyAIConfig* Cfg = GetAIConfig();
	const int32 MaxEvents = FMath::Max(1, Cfg->MaxPendingNoiseEvents);

	while (PendingNoiseEvents.Num() >= MaxEvents)
	{
		PendingNoiseEvents.RemoveAt(0);
	}

	FEnemyNoiseEvent Event;
	Event.Location = Location;
	Event.Loudness = FMath::Clamp(Loudness, 0.f, 2.f);
	PendingNoiseEvents.Add(Event);
}

void AEnemyAIController::ReportNoiseAtLocation(const UObject* WorldContextObject, FVector Location, float Loudness, float MaxRange)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull) : nullptr;
	if (!World)
	{
		return;
	}

	if (World->GetNetMode() == NM_Client)
	{
		UE_LOG(LogTemp, Warning, TEXT("ReportNoiseAtLocation: вызывайте на сервере (OnHit/authority actor). Клиентский вызов проигнорирован."));
		return;
	}

	const UEnemyAIConfig* DefaultCfg = GetDefault<UEnemyAIConfig>();
	const float Range = MaxRange > 0.f ? MaxRange : DefaultCfg->MaxHearingDistance;
	const float RangeSq = FMath::Square(Range);

	TArray<AActor*> Found;
	UGameplayStatics::GetAllActorsOfClass(World, AEnemyAIController::StaticClass(), Found);
	for (AActor* Actor : Found)
	{
		AEnemyAIController* AI = Cast<AEnemyAIController>(Actor);
		if (!AI || !AI->GetPawn())
		{
			continue;
		}

		if (FVector::DistSquared(AI->GetPawn()->GetActorLocation(), Location) > RangeSq)
		{
			continue;
		}

		AI->ReportNoiseInternal(Location, Loudness);
	}
}

bool AEnemyAIController::ConsumeNoise(FEnemyNoiseEvent& OutEvent)
{
	if (PendingNoiseEvents.Num() == 0)
	{
		return false;
	}

	OutEvent = PendingNoiseEvents[0];
	PendingNoiseEvents.RemoveAt(0);

	return true;
}
