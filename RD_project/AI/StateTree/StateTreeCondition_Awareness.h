// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "BaseEnemyAIInstanceData.h"
#include "StateTreeConditionBase.h"
#include "StateTreeExecutionContext.h"
#include "StateTreeCondition_Awareness.generated.h"

/** Откуда брать порог сравнения. Custom = литерал ThreshHold ниже (как раньше).
 *  Остальные = поле UEnemyAIConfig (Phase 3) — порог едет из ассета без ребилда. */
UENUM(BlueprintType)
enum class EAwarenessThresholdSource : uint8
{
	Custom      UMETA(DisplayName = "Custom (литерал)"),
	Investigate UMETA(DisplayName = "Investigate (Cfg)"),
	Chase       UMETA(DisplayName = "Chase (Cfg)"),
	Search      UMETA(DisplayName = "Search (Cfg)"),
	LoseTarget  UMETA(DisplayName = "LoseTarget (Cfg)")
};

/**
 *
 */
USTRUCT(meta = (DisplayName = "Awareness Above"), BlueprintType)
struct RD_PROJECT_API FStateTreeCondition_Awareness : public FStateTreeConditionBase
{
	GENERATED_BODY()

	using FStateTreeConditionBase::FStateTreeConditionBase;

	virtual const UStruct* GetInstanceDataType() const override
	{
		return FBaseEnemyAIInstanceData::StaticStruct();
	}

	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;

	/** Источник порога: Custom = ThreshHold ниже; иначе соответствующее поле UEnemyAIConfig. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Condition")
	EAwarenessThresholdSource ThresholdSource = EAwarenessThresholdSource::Custom;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Condition", meta = (ClampMin = "0.0", ClampMax = "1.0", EditCondition = "ThresholdSource == EAwarenessThresholdSource::Custom"))
	float ThreshHold = 0.35f;

	UPROPERTY(EditAnywhere, Category="Condition")
	bool bInvert = false;
};

