// Fill out your copyright notice in the Description page of Project Settings.


#include "StateTreeEvaluator_Touch.h"
#include "BaseEnemy.h"
#include "EnemyAIController.h"
#include "StateTreeExecutionContext.h"
#include "Slate/SGameLayerManager.h"

const UStruct* FStateTreeEvaluator_Touch::GetInstanceDataType() const
{
	return FBaseEnemyAIInstanceData::StaticStruct();
}

void FStateTreeEvaluator_Touch::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	FStateTreeEvaluatorCommonBase::Tick(Context, DeltaTime);
	auto* Data = Context.GetInstanceDataPtr<FBaseEnemyAIInstanceData>(*this);

	if (!Data)
	{
		return;
	}
	
	AEnemyAIController* Controller = Cast<AEnemyAIController>(Context.GetOwner());
	if (!Controller)return;

	ABaseEnemy* Enemy = Cast<ABaseEnemy>(Controller->GetPawn());
	if (!Enemy || !Enemy->HasAuthority())return;
	
	if (Enemy->bRecievedTouchStimulus)
	{
		Data->TouchThreat = FMath::Max(Data->TouchThreat, Enemy->CashedTouchStrenhgt);
		Data->LastTouchLocation = Enemy->CashedTouchLocation;
		Data->TimeSinceLastTouch = 0.f;
		Data->bHasTouchContact = true;
		Enemy->bRecievedTouchStimulus = false;
		UE_LOG(LogTemp, Error,
	TEXT("TOUCH APPLIED %.2f"),
	Data->TouchThreat);
	}
	else
	{
		Data->TimeSinceLastTouch +=DeltaTime;
		Data->TouchThreat = FMath::Max(0.f,Data->TouchThreat - TouchDecayRate * DeltaTime);
		if (Data->TimeSinceLastTouch > 4.0f)
		{
			Data->bHasTouchContact = false;
		}
	}
	
	Enemy->TouchThreat = Data->TouchThreat;
	if (Enemy->bDebugVision)
	{
		FString Text =
			FString::Printf(
				TEXT("Touch: %.2f"),
				Data->TouchThreat);

		DrawDebugString(
			Enemy->GetWorld(),
			Enemy->GetActorLocation() + FVector(0,0,170),
			Text,
			nullptr,
			FColor::Black,
			0.f,
			true);
	}
}
