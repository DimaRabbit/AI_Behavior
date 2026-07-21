#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SquadOrder.h"
#include "EnemyAIController.h"
#include "EnemyAIDirector.generated.h"

class UEnemyDirectorConfig;

UCLASS()
class RD_PROJECT_API AEnemyAIDirector : public AActor
{
	GENERATED_BODY()

public:
	AEnemyAIDirector();


	UPROPERTY(EditAnywhere, Category = "AIDirector|Group", meta = (ClampMin = "1", ToolTip="Минимум ботов в группе на один приказ. Перезаписывается из DirectorConfig, если он назначен."))
	int32 MinEnemiesInGroup = 2;

	UPROPERTY(EditAnywhere, Category = "AIDirector|Group", meta = (ClampMin = "1", ToolTip="Максимум ботов в группе на один приказ. Реальный размер случаен между Min и Max (и не больше числа свободных ботов)."))
	int32 MaxEnemiesInGroup = 4;

	UPROPERTY(EditAnywhere, Category = "AIDirector|Timing", meta = (ClampMin = "1.0", ToolTip="Период работы директора: как часто (сек) он раздаёт НОВЫЕ приказы свободным ботам всю игру. Меньше — директор активнее."))
	float DirectorDecisionInterval = 28.0f;

	UPROPERTY(EditAnywhere, Category = "AIDirector|Timing", meta = (ClampMin = "0.5", ToolTip="Одноразовая задержка ПЕРВОГО приказа после старта игры (сек). Нужна, чтобы боты успели заспавниться. Первый приказ всегда групповой патруль (PatrolRoute)."))
	float InitialOrderDelay = 2.0f;
	
	UPROPERTY(EditAnywhere, Category = "AIDirector|Phase", meta = (ClampMin = "0.0", ToolTip="Секунды от старта матча: конец РАННЕЙ фазы. До неё директор даёт в основном патруль/проверку (спокойное поведение)."))
	float EarlyPhaseEnd = 420.f;

	UPROPERTY(EditAnywhere, Category = "AIDirector|Phase", meta = (ClampMin = "0.0", ToolTip="Секунды от старта матча: конец СРЕДНЕЙ фазы. После неё — поздняя фаза с охотой (Hunt, агрессивнее). Должно быть больше EarlyPhaseEnd."))
	float MidPhaseEnd = 1020.f;

	UPROPERTY(EditAnywhere, Category = "AIDirector|Plan", meta = (ClampMin = "0.0", ToolTip="Радиус вокруг директора (см), в котором он выбирает случайные точки для приказов Investigate/Sweep. Больше — приказы раскиданы шире по карте."))
	float DirectorPlanRadius = 2400.f;

	UPROPERTY(EditAnywhere, Category = "AIDirector|Plan", meta = (ToolTip="Точки маршрута группового патруля (любые акторы на карте, порядок = порядок обхода). Группа стартует с ближайшей точки и идёт по кругу. Пусто — марш в случайном направлении."))
	TArray<AActor*> PatrolRoutePoint;

	UPROPERTY(EditAnywhere, Category = "AIDirector", meta = (ToolTip="Главный выключатель директора. Выкл — боты живут только своим обычным StateTree, приказов не будет."))
	bool bDirectorEnabled = true;

	UPROPERTY(EditAnywhere, Category = "AIDirector|GroupPatrol", meta = (ClampMin = "100.0", ToolTip="Сколько сантиметров группа проходит маршем, прежде чем разойтись в обычный StateTree-патруль (сценка CHECK THE AREA!)."))
	float GroupPatrolDistance = 2200.f;

	UPROPERTY(EditAnywhere, Category = "AIDirector|GroupPatrol", meta = (ClampMin = "100.0", ToolTip="Шаг промежуточных точек марша (см), когда группа идёт по направлению без PatrolRoutePoint."))
	float GroupPatrolWaypointDistance = 700.f;

	UPROPERTY(EditAnywhere, Category = "AIDirector|Config", meta = (ToolTip="Data Asset с настройками директора. Если назначен — его значения перезаписывают поля актора на BeginPlay. Рекомендуемый способ настройки."))
	UEnemyDirectorConfig* DirectorConfig = nullptr;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	void UpdateAllEnemiesList();
	void DecideAndAssign();
	void IssueInitialOrder();
	ESquadOrder PickOrderForPhase() const;
	FVector PickDirectorLocation() const;
	FVector PickSquadMarchDirection(const FVector& SquadCentroid, const FVector& SuggestedTarget) const;
	void CreateEnemyGroup(int32 Count, FVector StartLocation, ESquadOrder Order);

private:
	UPROPERTY()
	TArray<AEnemyAIController*> AllControllers;

	int32 NextSquadID = 1;
	int32 MatchSeed = 0;
	float MatchTime = 0.f;
	float LastUpdateTime = 0.f;
	FTimerHandle InitialOrderTimer;
};
