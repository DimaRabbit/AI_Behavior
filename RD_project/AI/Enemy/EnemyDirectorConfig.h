// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EnemyDirectorConfig.generated.h"


UCLASS(BlueprintType)
class RD_PROJECT_API UEnemyDirectorConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Group", meta = (ClampMin = "1", ToolTip="Минимум ботов в группе, которую директор отправляет на один приказ."))
	int32 MinEnemiesInGroup = 2;

	UPROPERTY(EditAnywhere, Category = "Group", meta = (ClampMin = "1", ToolTip="Максимум ботов в группе на приказ. Реальный размер случаен между Min и Max (и не больше числа свободных ботов)."))
	int32 MaxEnemiesInGroup = 4;

	UPROPERTY(EditAnywhere, Category = "Timing", meta = (ClampMin = "1.0", ToolTip="Как часто директор раздаёт новый приказ свободным ботам (сек). Меньше — приказы чаще, директор активнее."))
	float DirectorDecisionInterval = 28.0f;

	UPROPERTY(EditAnywhere, Category = "Timing", meta = (ClampMin = "0.5", ToolTip="Задержка первого приказа после старта игры (сек). Директор сразу собирает группу в групповой патруль."))
	float InitialOrderDelay = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Phase", meta = (ClampMin = "0.0", ToolTip="Секунды от старта матча: конец РАННЕЙ фазы. До неё директор даёт в основном патруль/проверку (спокойнее)."))
	float EarlyPhaseEnd = 420.f;

	UPROPERTY(EditAnywhere, Category = "Phase", meta = (ClampMin = "0.0", ToolTip="Секунды от старта матча: конец СРЕДНЕЙ фазы. После неё — поздняя фаза с охотой (агрессивнее). Должно быть больше EarlyPhaseEnd."))
	float MidPhaseEnd = 1020.f;

	UPROPERTY(EditAnywhere, Category = "Plan", meta = (ClampMin = "0.0", ToolTip="Радиус вокруг директора, в котором он выбирает точки для приказов (см). Больше — приказы раскиданы шире по карте."))
	float DirectorPlanRadius = 2400.f;

	UPROPERTY(EditAnywhere, Category = "GroupPatrol", meta = (ClampMin = "100.0", ToolTip="Сколько метров (см) группа идёт в одном направлении, прежде чем вернуться в обычный StateTree-патруль."))
	float GroupPatrolDistance = 2200.f;

	UPROPERTY(EditAnywhere, Category = "GroupPatrol", meta = (ClampMin = "100.0", ToolTip="Дистанция до следующей промежуточной точки маршa вдоль направления (см)."))
	float GroupPatrolWaypointDistance = 700.f;

	UPROPERTY(EditAnywhere, Category = "GroupPatrol", meta = (ClampMin = "0.0", ToolTip="Сколько секунд ведомые стоят после команды лидера 'CHECK THE AREA!', прежде чем разойтись в обычный патруль."))
	float SquadDispersalFollowerHoldTime = 1.0f;

	UPROPERTY(EditAnywhere, Category = "GroupPatrol", meta = (ClampMin = "0.0", ToolTip="Сколько секунд ВСЕГО лидер стоит после команды 'CHECK THE AREA!', прежде чем сам уйти в обычный патруль. Должно быть больше времени ведомых."))
	float SquadDispersalLeaderHoldTime = 3.0f;

	UPROPERTY(EditAnywhere, Category = "GroupPatrol", meta = (ToolTip="Текст команды лидера при роспуске группы (показывается над головой). Показывается всегда, даже без дебаг-алертов."))
	FString SquadDispersalCommandText = TEXT("CHECK THE AREA!");

	UPROPERTY(EditAnywhere, Category = "Orders", meta = (ClampMin = "1.0", ToolTip="Сколько секунд бот может стоять без движения во время приказа (цель недостижима), прежде чем директор распустит группу в обычный патруль."))
	float SquadStuckReleaseTime = 6.0f;
};
