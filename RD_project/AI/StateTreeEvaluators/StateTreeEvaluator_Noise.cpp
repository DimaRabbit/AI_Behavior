// Fill out your copyright notice in the Description page of Project Settings.


#include "StateTreeEvaluator_Noise.h"
#include "StateTreeExecutionContext.h"
#include "BaseEnemy.h"
#include "EnemyAIController.h"
#include "EnemyAIConfig.h"
#include "BaseEnemyAIInstanceData.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	void ApplyNoiseDecay(FBaseEnemyAIInstanceData& Data, const UEnemyAIConfig* Cfg, float DeltaTime)
	{
		Data.TimeSinceLastNoise += DeltaTime;
		Data.NoiseConfidence = FMath::Max(0.f, Data.NoiseConfidence - DeltaTime * Cfg->NoiseDecayRate);
		Data.AudioThreat = FMath::Max(0.f, Data.AudioThreat - DeltaTime * Cfg->NoiseDecayRate * 0.72f);
		if (Data.TimeSinceLastNoise > Cfg->FreshNoiseDuration)
		{
			Data.bHasFreshNoise = false;
		}
	}
}

void FStateTreeEvaluator_Noise::Tick(FStateTreeExecutionContext& Context, float DeltaTime) const
{
	FStateTreeEvaluatorCommonBase::Tick(Context, DeltaTime);
	
	auto& Data = *Context.GetInstanceDataPtr<FBaseEnemyAIInstanceData>(*this);

	AEnemyAIController* AIController = Cast<AEnemyAIController>(Context.GetOwner());
	if (!AIController)
	{
		UE_LOG(LogTemp, Error, TEXT("Noise: Owner is not AIController"));
		return;
	}
	
	ABaseEnemy* Enemy = Cast<ABaseEnemy>(AIController->GetPawn());
	if (!Enemy || !Enemy->HasAuthority()) return;
	
	const UEnemyAIConfig* Cfg = AIController->GetAIConfig();
	const FVector EnemyLocation = Enemy->GetActorLocation();

	bool bHeardSomethingThisTick = false;

	FEnemyNoiseEvent Event;
	while (AIController->ConsumeNoise(Event))
	{
		const float Distance = FVector::Dist(EnemyLocation, Event.Location);
		if (Distance > Cfg->MaxHearingDistance)
		{
			continue;
		}

		const float Falloff = 1.f - (Distance / Cfg->MaxHearingDistance);
		const float BuildAmount = Event.Loudness * Falloff * Cfg->ReportedNoiseMultiplier;

		Data.LastNoiseLocation = Event.Location;
		Data.TimeSinceLastNoise = 0.f;
		Data.bHasFreshNoise = true;
		bHeardSomethingThisTick = true;

		Enemy->LastNoiseLocation = Event.Location;
		Data.NoiseDirection = (Event.Location - EnemyLocation).GetSafeNormal();

		Data.NoiseConfidence = FMath::Clamp(Data.NoiseConfidence + BuildAmount, 0.f, 1.f);
		Data.AudioThreat = FMath::Clamp(
			Data.AudioThreat + BuildAmount * Cfg->ReportedNoiseAudioThreatScale,
			0.f,
			1.f);

		if (Enemy->bDebugVision)
		{
			DrawDebugSphere(Enemy->GetWorld(), Event.Location, 40.f, 8, FColor::Orange, false, 0.f, 0, 2.f);
			DrawDebugString(
				Enemy->GetWorld(),
				Event.Location + FVector(0.f, 0.f, 80.f),
				FString::Printf(TEXT("Distraction %.2f"), Event.Loudness),
				nullptr,
				FColor::Orange,
				0.f,
				true);
		}
	}
	
	ABaseCharacter* Player = AIController->GetClosestPlayer();
	if (Player)
	{
		float NoiseIntensity = 0.0f;
		const float Speed = Player->GetVelocity().Size();
		if (Speed > 450.0f)       NoiseIntensity = 5.0f;
		else if (Speed > 250.0f)  NoiseIntensity = 1.3f;
		else if (Speed > 150.0f)  NoiseIntensity = 0.9f;
		else if (Speed > 80.0f)   NoiseIntensity = 0.45f;
		if (Player->bIsCrouched)
		{
			NoiseIntensity *= 0.35f;
		}

		float Distance = FVector::Dist(EnemyLocation, Player->GetActorLocation());

		bool bHeard = (NoiseIntensity > 0.0f) && (Distance <= Cfg->MaxHearingDistance);
		bool bBlocked = false;
		if (bHeard)
		{
			FHitResult HitInfo;
			FCollisionQueryParams Params;
			Params.AddIgnoredActor(Enemy);
			bBlocked = Enemy->GetWorld()->LineTraceSingleByChannel(
				HitInfo,
				EnemyLocation,
				Player->GetActorLocation(),
				ECC_Visibility,
				Params);
			if (bBlocked)
			{
				Distance *= 1.25f;
				bHeard = (Distance <= Cfg->MaxHearingDistance);
			}
		}

		if (bHeard)
		{
			const float Falloff = 1.0f - (Distance / Cfg->MaxHearingDistance);
			const float OcclusionMultiplier = bBlocked ? 0.35f : 1.0f;
			const float BuildAmount = Cfg->NoiseBuildRate * NoiseIntensity * Falloff * OcclusionMultiplier * DeltaTime;

			Data.LastNoiseLocation = Player->GetActorLocation();
			Data.TimeSinceLastNoise = 0.0f;
			Data.bHasFreshNoise = true;
			bHeardSomethingThisTick = true;
			Enemy->LastNoiseLocation = Data.LastNoiseLocation;

			Data.NoiseConfidence = FMath::Min(1.0f, Data.NoiseConfidence + BuildAmount);
			Data.NoiseDirection = (Player->GetActorLocation() - EnemyLocation).GetSafeNormal();
			Data.AudioThreat = FMath::Min(1.0f, Data.AudioThreat + BuildAmount * Cfg->ReportedNoiseAudioThreatScale);
		}
	
		if (Enemy->bDebugVision)
		{
			FColor NoiseColor = FColor::Black;
			if (NoiseIntensity > 1.4f)       NoiseColor = FColor::Red;
			else if (NoiseIntensity > 0.7f)  NoiseColor = FColor::Green;
			else if (NoiseIntensity > 0.1f)  NoiseColor = FColor::Blue;

			const FVector NoiseLoc = Player->GetActorLocation() + FVector(0, 0, 40);
			const FString NoiseText = FString::Printf(TEXT("Noise: %.2f"), NoiseIntensity);
			DrawDebugString(Enemy->GetWorld(), NoiseLoc + FVector(0, 0, 70), NoiseText, nullptr, NoiseColor, 0.f, true);
		}
	}

	if (!bHeardSomethingThisTick)
	{
		ApplyNoiseDecay(Data, Cfg, DeltaTime);
	}

	Enemy->AudioThreat = Data.AudioThreat;
}

const UStruct* FStateTreeEvaluator_Noise::GetInstanceDataType() const
{
	return FBaseEnemyAIInstanceData::StaticStruct();
}
