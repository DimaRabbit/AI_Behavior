// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "EnemyAISettings.h"
#include "EnemyAIConfig.generated.h"

class USoundBase;
class USoundAttenuation;

UCLASS(BlueprintType)
class RD_PROJECT_API UEnemyAIConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	// --- Vision: модель восприятия (GASP-стиль) ---
	// (Старые SightRadius/LoseSightRadius/PeripheralVisionAngleDeg удалены: они кормили только движковую
	// AIPerception, которая выпилена. Реальные ручки зрения — MaxVisionDistance/NearDistance/конусы ниже.)
	UPROPERTY(EditAnywhere, Category="Vision", meta=(ClampMin="1", ToolTip="Макс. дальность зрения (см). На ней видит хуже всего, дальше — вообще не замечает."))
	float MaxVisionDistance = 2500.f;
	UPROPERTY(EditAnywhere, Category="Vision", meta=(ClampMin="1", ToolTip="До этой дистанции (см) видит идеально, как в упор. Дальше — постепенно хуже."))
	float NearDistance = 800.f;
	UPROPERTY(EditAnywhere, Category="Vision", meta=(ClampMin="0", ClampMax="1", ToolTip="Насколько хорошо видит на МАКС. дальности: 0 = почти не видит, 1 = как вблизи. Меньше — издалека замечает медленнее."))
	float DistanceFactorAtMaxRange = 0.15f;
	UPROPERTY(EditAnywhere, Category="Vision", meta=(ClampMin="1", ClampMax="180", ToolTip="Ширина ГЛАВНОГО (узкого) конуса прямо перед собой, градусы. В нём замечает мгновенно."))
	float MainConeHalfAngleDeg = 22.f;
	UPROPERTY(EditAnywhere, Category="Vision", meta=(ClampMin="1", ClampMax="180", ToolTip="Ширина ШИРОКОГО (бокового) конуса, градусы. В нём тоже замечает, но медленнее."))
	float PeripheralConeHalfAngleDeg = 60.f;
	UPROPERTY(EditAnywhere, Category="Vision", meta=(ClampMin="1", ClampMax="90", ToolTip="Насколько высоко/низко видит (градусы вверх-вниз). Цель выше/ниже (напр. на другом этаже) — не замечает."))
	float VerticalHalfAngleDeg = 30.f;
	UPROPERTY(EditAnywhere, Category="Vision", meta=(ClampMin="0", ClampMax="1", ToolTip="Насколько быстро замечает БОКОВЫМ зрением (0..1). Меньше — сбоку реагирует медленнее, чем прямо перед собой."))
	float PeripheralAngleFactor = 0.30f;
	UPROPERTY(EditAnywhere, Category="Vision", meta=(ClampMin="0", ToolTip="Скорость, с которой враг 'узнаёт' тебя при идеальном обзоре (в упор, прямо перед собой). Больше — замечает быстрее."))
	float BaseFillRatePerSec = 3.3f;
	UPROPERTY(EditAnywhere, Category="Vision", meta=(ToolTip="Нужна ли чистая видимость (не через стену), чтобы заметить. Выкл — будет 'видеть' сквозь препятствия."))
	bool bRequireLineOfSight = true;
	UPROPERTY(EditAnywhere, Category="Vision", meta=(ToolTip="Кость головы, от которой строится зрение/конус. Менять не нужно."))
	FName HeadBoneName = TEXT("head");

	// --- Awareness decay / cooldown ---
	UPROPERTY(EditAnywhere, Category="Awareness", meta=(ClampMin="0", ToolTip="Через сколько секунд без контакта тревога НАЧИНАЕТ спадать. Больше — дольше остаётся настороже."))
	float DecayDelay = 1.5f;
	UPROPERTY(EditAnywhere, Category="Awareness", meta=(ClampMin="0", ToolTip="Как быстро тревога спадает, когда тебя не видно. Больше — быстрее успокаивается."))
	float DecayRatePerSec = 1.5f;
	UPROPERTY(EditAnywhere, Category="Awareness", meta=(ClampMin="0", ClampMax="1", ToolTip="Остаточная тревога после того, как тебя видели (0..1): какое-то время реагирует быстрее. Больше — дольше 'помнит'."))
	float CooldownBaseline = 0.15f;
	UPROPERTY(EditAnywhere, Category="Awareness", meta=(ClampMin="0", ToolTip="Сколько секунд держится эта остаточная настороженность после контакта."))
	float CooldownMemoryTime = 20.f;

	// --- Noise ---
	UPROPERTY(EditAnywhere, Category="Noise", meta=(ClampMin="1", ToolTip="Как далеко враг слышит шум (см). Больше — слышит с большего расстояния."))
	float MaxHearingDistance = 1800.f;
	UPROPERTY(EditAnywhere, Category="Noise", meta=(ClampMin="0", ToolTip="Как быстро шум поднимает тревогу. Больше — резче реагирует на звук."))
	float NoiseBuildRate = 3.0f;
	UPROPERTY(EditAnywhere, Category="Noise", meta=(ClampMin="0", ToolTip="Как быстро 'шумовая' тревога спадает в тишине."))
	float NoiseDecayRate = 0.25f;
	UPROPERTY(EditAnywhere, Category="Noise", meta=(ClampMin="0", ToolTip="Сколько секунд услышанный шум считается 'свежим' (враг идёт проверять). Больше — дольше реагирует на звук."))
	float FreshNoiseDuration = 5.0f;
	UPROPERTY(EditAnywhere, Category="Noise", meta=(ClampMin="0", ClampMax="2", ToolTip="Сила мгновенного шума от объектов (камни, отвлекалки). Loudness 0.2=тихий стук, 0.5=камень, 1.0=громкий удар. Умножается на falloff по дистанции."))
	float ReportedNoiseMultiplier = 0.40f;
	UPROPERTY(EditAnywhere, Category="Noise", meta=(ClampMin="0", ToolTip="Множитель AudioThreat для внешнего шума (как ×3.5 у бега игрока). Больше — быстрее поднимает общую тревогу."))
	float ReportedNoiseAudioThreatScale = 3.5f;
	UPROPERTY(EditAnywhere, Category="Noise", meta=(ClampMin="1", ToolTip="Макс. событий шума в очереди на одного бота (защита от спама)."))
	int32 MaxPendingNoiseEvents = 16;

	// --- Awareness (рабочие пороги тревоги 0..1) ---
	UPROPERTY(EditAnywhere, Category="Awareness", meta=(ClampMin="0.0", ClampMax="1.0", ToolTip="Тревога, при которой враг настораживается (Патруль → 'А?'). Ниже — настораживается раньше."))
	float SuspicionThreshold = EnemyAISettings::SuspicionThreshold;
	UPROPERTY(EditAnywhere, Category="Awareness", meta=(ClampMin="0.0", ClampMax="1.0", ToolTip="Насколько уверенно надо тебя УВИДЕТЬ, чтобы сорваться в погоню. Выше — гонится только при явном контакте."))
	float ChaseVisualThreshold = EnemyAISettings::ChaseVisualThreshold;
	UPROPERTY(EditAnywhere, Category="Awareness", meta=(ClampMin="0.0", ClampMax="1.0", ToolTip="Тревога, НИЖЕ которой враг успокаивается и уходит в патруль. Выше — быстрее сдаётся."))
	float ReturnToPatrol = EnemyAISettings::ReturnToPatrol;

	UPROPERTY(EditAnywhere, Category="Awareness", meta=(ClampMin="0.0", ClampMax="1.0", ToolTip="Порог перехода в Investigate. (Работает только если в дереве переход переключён на источник Investigate.)"))
	float InvestigateThreshold = EnemyAISettings::InvestigateThreshold;
	UPROPERTY(EditAnywhere, Category="Awareness", meta=(ClampMin="0.0", ClampMax="1.0", ToolTip="Порог погони ПО ТРЕВОГЕ (не по зрению — это другое). Работает только если переход в дереве переключён на этот источник."))
	float ChaseAwarenessThreshold = EnemyAISettings::ChaseThreshold;
	UPROPERTY(EditAnywhere, Category="Awareness", meta=(ClampMin="0.0", ClampMax="1.0", ToolTip="Порог перехода в Search. (Работает только если переход в дереве переключён на источник Search.)"))
	float SearchThreshold = EnemyAISettings::SearchThreshold;
	UPROPERTY(EditAnywhere, Category="Awareness", meta=(ClampMin="0.0", ClampMax="1.0", ToolTip="Порог потери цели. (Работает только если переход в дереве переключён на источник LoseTarget.)"))
	float LoseTargetThreshold = EnemyAISettings::LoseTargetThreshold;

	// --- Patrol ---
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="Как далеко враг выбирает СЛЕДУЮЩУЮ точку патруля (см). Больше — ходит шире по карте."))
	float BigPatrolRadius = 2250.f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="Радиус мелких шажков-осмотров вокруг точки (см). Шаг = 0.4..1.0 от этого значения."))
	float SmallPatrolRadius = 1800.f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="Минимум, сколько враг СТОИТ на точке патруля (сек)."))
	float PatrolPauseMin = 2.5f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="Максимум стоянки на точке (сек). Иногда стоит дольше — для живости."))
	float PatrolPauseMax = 9.0f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="Сколько мелких точек осмотреть на месте перед уходом к следующей."))
	int32 LocalSearchPoints = 3;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ClampMax="180", ToolTip="Насколько 'вперёд' выбирается следующая точка (градусы вбок от движения). Меньше — реже разворачивается назад."))
	float PatrolFrontBiasHalfAngleDeg = 100.f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="Минимум, на сколько отойти к следующей точке (см) — чтоб не топтался на месте."))
	float PatrolMinDistance = 400.f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="Скорость, с которой враг поворачивается, осматриваясь на точке. Больше — быстрее крутит головой/корпусом."))
	float PatrolLookTurnSpeed = 3.0f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="Если стоит на точке дольше этого (сек) — играет idle-анимацию осмотра (когда она будет повешена на OnPatrolIdleLook)."))
	float PatrolIdleAnimPauseThreshold = 3.0f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ClampMax="180", ToolTip="Насколько широко враг водит взглядом на точке (градусы). Больше — осматривается шире."))
	float PatrolScanMaxAngle = 75.f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="Минимум, сколько держит взгляд в одну сторону, прежде чем посмотреть в другую (сек)."))
	float PatrolLookHoldMin = 0.6f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="Максимум, сколько держит взгляд в одну сторону (сек)."))
	float PatrolLookHoldMax = 2.5f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ClampMax="1", ToolTip="Шанс (0..1), что на точке враг лишь БЕГЛО глянет и пойдёт. Иначе осмотрится основательно."))
	float PatrolQuickGlanceChance = 0.4f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="На каком расстоянии враг 'видит' стену/столб перед собой (см). Больше — раньше отворачивается от препятствий."))
	float ObstacleProbeDistance = 250.f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ToolTip="Если стена совсем близко (см) — враг не зависает у неё, быстрее уходит к новой точке."))
	float ObstacleTooCloseDistance = 120.f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ClampMax="1", ToolTip="Шанс (0..1), что враг с любопытством РАЗГЛЯДИТ препятствие, а не сразу отвернётся."))
	float ObstacleInspectChance = 0.3f;
	UPROPERTY(EditAnywhere, Category="Patrol", meta=(ClampMin="0", ClampMax="180", ToolTip="Ширина переднего сектора проверки препятствий (градусы в каждую сторону). Больше — замечает стену сбоку/под углом ('полубоком'). Проверка раз на паузу, на перф не влияет."))
	float ObstacleProbeHalfAngleDeg = 75.f;

	// --- Suspicion / Investigate (проверка) ---
	UPROPERTY(EditAnywhere, Category="Suspicion", meta=(ClampMin="0", ClampMax="1", ToolTip="Тревога, при которой враг от 'А?' переходит к 'иду проверять'. Ниже — охотнее идёт проверять."))
	float SuspicionEscalateLevel = 0.4f;
	UPROPERTY(EditAnywhere, Category="Suspicion", meta=(ClampMin="0", ToolTip="Сколько враг стоит и всматривается ('HMM?') перед решением (сек)."))
	float SuspicionLookTime = 1.5f;
	UPROPERTY(EditAnywhere, Category="Suspicion", meta=(ClampMin="0", ClampMax="1", ToolTip="Шанс (0..1), что проверять пойдёт БЕГОМ. Иначе быстрым шагом. 0.3 = ~3 из 10."))
	float InvestigateRunChance = 0.30f;
	UPROPERTY(EditAnywhere, Category="Suspicion", meta=(ClampMin="0", ToolTip="Сколько максимум проверяет, прежде чем сдаться и вернуться в патруль (сек)."))
	float InvestigateGiveUpTime = 12.f;

	// --- Search (обыск) ---
	UPROPERTY(EditAnywhere, Category="Search", meta=(ClampMin="0", ToolTip="Радиус КРУГА обыска вокруг места, где видел тебя (см). Небольшой — обходит вплотную к точке контакта."))
	float SearchRadius = 400.f;
	UPROPERTY(EditAnywhere, Category="Search", meta=(ClampMin="1", ToolTip="Сколько точек по кругу обходит (3-4). Обход по порядку, не хаотично."))
	int32 SearchPointCount = 4;
	UPROPERTY(EditAnywhere, Category="Search", meta=(ClampMin="0", ToolTip="Сколько всего секунд обыскивает, прежде чем вернуться в патруль."))
	float SearchDuration = 25.0f;
	UPROPERTY(EditAnywhere, Category="Search", meta=(ClampMin="1", ToolTip="Насколько близко подходит к точкам обыска (см). Меньше — доходит вплотную, а не стоит в стороне."))
	float SearchReachRadius = 50.f;
	UPROPERTY(EditAnywhere, Category="Search", meta=(ClampMin="0", ToolTip="Сколько стоит и осматривается НА ТОЧКЕ КОНТАКТА (LKP) перед обходом точек (сек). Это ключевое место — стоит подольше."))
	float SearchCenterWaitTime = 2.5f;
	UPROPERTY(EditAnywhere, Category="Search", meta=(ClampMin="0", ToolTip="Пауза-осмотр на КАЖДОЙ точке обыска (сек), прежде чем идти к следующей. 0 = без пауз, идёт по кругу без остановок."))
	float SearchPointWaitTime = 3.0f;

	// --- Chase (погоня) ---
	UPROPERTY(EditAnywhere, Category="Chase", meta=(ClampMin="0", ToolTip="Дистанция, дальше которой цель считается 'далёкой' (см)."))
	float LoseDistance = 1200.f;
	UPROPERTY(EditAnywhere, Category="Chase", meta=(ClampMin="1", ToolTip="На каком расстоянии считается, что враг ДОГНАЛ (см)."))
	float ReachRange = 200.f;
	UPROPERTY(EditAnywhere, Category="Chase", meta=(ClampMin="0", ToolTip="Если цель недостижима и враг стоит на месте — через сколько секунд он сдаётся."))
	float StuckGiveUpTime = 3.0f;
	UPROPERTY(EditAnywhere, Category="Chase", meta=(ClampMin="0", ToolTip="Сколько секунд после потери из виду враг ещё гонится к последнему месту, прежде чем бросить погоню."))
	float ChaseLoseGrace = EnemyAISettings::ChaseLoseGrace;

	// --- Stamina (усталость врага в погоне) ---
	UPROPERTY(EditAnywhere, Category="Stamina", meta=(ToolTip="Включить усталость. В погоне спринт кончается → враг бежит трусцой (Run), отдышался → снова спринт. ВЫКЛ = всегда спринтит в погоне (как было)."))
	bool bStaminaEnabled = false;
	UPROPERTY(EditAnywhere, Category="Stamina", meta=(ClampMin="1", ToolTip="Максимум стамины (условные единицы)."))
	float MaxStamina = 100.f;
	UPROPERTY(EditAnywhere, Category="Stamina", meta=(ClampMin="0", ToolTip="Расход стамины на спринте в секунду. Больше — быстрее выдыхается. Пример: 20 = ~5 сек спринта."))
	float StaminaDrainPerSec = 20.f;
	UPROPERTY(EditAnywhere, Category="Stamina", meta=(ClampMin="0", ToolTip="Восстановление стамины в секунду, когда НЕ спринтит (бежит трусцой). Больше — быстрее отдышивается."))
	float StaminaRegenPerSec = 12.f;
	UPROPERTY(EditAnywhere, Category="Stamina", meta=(ClampMin="0", ClampMax="1", ToolTip="До какой доли (0..1) надо восстановить стамину, чтобы СНОВА спринтить. Гистерезис — чтобы не дёргался спринт↔трусца. 0.6 = до 60%."))
	float StaminaRecoverThreshold = 0.6f;

	// --- Voices (реплики врага по переходам состояний) ---
	// Каждый слот = массив вариантов, проигрывается СЛУЧАЙНЫЙ. Файлы кидает ГД в DA. Названия слотов = таблица ГД.
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ToolTip="Включить реплики врага."))
	bool bVoicesEnabled = true;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ClampMin="0", ToolTip="Мин. пауза между репликами ОДНОГО врага (сек). Spotted ('засёк') игнорирует кулдаун."))
	float VoiceCooldown = 2.5f;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ClampMin="0", ToolTip="Анти-хор: мин. пауза между репликами РАЗНЫХ врагов (сек), чтобы не говорили одновременно. Spotted игнорирует."))
	float GlobalVoiceCooldown = 1.2f;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ClampMin="0", ToolTip="Затухание: до этого радиуса (см) голос слышно на ПОЛНОЙ громкости. Дальше плавно тише. 0 = без затухания."))
	float VoiceHearInnerRadius = 800.f;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ClampMin="0", ToolTip="Затухание: за Inner-радиусом громкость падает до нуля НА ЭТОЙ дистанции (см). Больше — слышно дальше. 0 = без затухания."))
	float VoiceHearFalloffDistance = 3000.f;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ToolTip="ОПЦИОНАЛЬНО: свой SoundAttenuation-ассет. Если задан — берётся ОН вместо радиусов выше. Пусто = используются радиусы Inner/Falloff."))
	USoundAttenuation* VoiceAttenuation = nullptr;

	UPROPERTY(EditAnywhere, Category="Voices", meta=(ToolTip="SPOTTED: засёк игрока → в погоню. Резко, громко. Напр. 'ВОН ОН!', 'Стоять!'. Высший приоритет."))
	TArray<USoundBase*> SpottedVoices;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ToolTip="SUSPICIOUS: Патруль→Подозрение. Тихо, вопросительно. 'А? Кто там?', 'Слышь, шумнуло...'"))
	TArray<USoundBase*> SuspiciousVoices;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ToolTip="ALERT: пошёл прочёсывать (Search не из погони). Агрессивно. 'А ну вылазь!', 'Выходи по-хорошему!'"))
	TArray<USoundBase*> AlertVoices;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ToolTip="LOST: Погоня→Поиск, упустил. Злость/досада. 'Куда делся?!', 'Только что тут был!'"))
	TArray<USoundBase*> LostVoices;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ToolTip="GIVEUP: возврат в патруль (потерял интерес). Расслабленно. 'Тьфу, померещилось...', 'Ладно, забей.'"))
	TArray<USoundBase*> GiveUpVoices;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ToolTip="IDLE: скучающий бубнёж в патруле, по таймеру. 'Скукотища...', насвистывание. Низший приоритет."))
	TArray<USoundBase*> IdleVoices;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ClampMin="1", ToolTip="IDLE: минимальный интервал между репликами в патруле (сек)."))
	float IdleVoiceMinInterval = 20.f;
	UPROPERTY(EditAnywhere, Category="Voices", meta=(ClampMin="1", ToolTip="IDLE: максимальный интервал (сек)."))
	float IdleVoiceMaxInterval = 40.f;

	// --- DirectorOrders (приказы директора группе) ---
	UPROPERTY(EditAnywhere, Category="DirectorOrders", meta=(ClampMin="1", ToolTip="Насколько близко к точке приказа должен подойти бот (см)."))
	float ArriveRadius = 150.f;
	UPROPERTY(EditAnywhere, Category="DirectorOrders", meta=(ClampMin="0", ToolTip="Дистанция между ботами в строю за лидером (см)."))
	float FollowSpacing = 120.f;
	UPROPERTY(EditAnywhere, Category="DirectorOrders", meta=(ClampMin="0", ToolTip="Радиус зоны прочёсывания по приказу 'Sweep' (см)."))
	float SweepRadius = 900.f;
	UPROPERTY(EditAnywhere, Category="DirectorOrders", meta=(ClampMin="0", ToolTip="Сколько длится прочёсывание 'Sweep' (сек)."))
	float SweepDuration = 18.f;
	UPROPERTY(EditAnywhere, Category="DirectorOrders", meta=(ClampMin="0", ToolTip="Как часто бот перевыбирает точку при охоте 'Hunt' (сек)."))
	float HuntRepickInterval = 4.f;
	UPROPERTY(EditAnywhere, Category="DirectorOrders", meta=(ClampMin="0", ToolTip="Насколько близко к игроку стягиваются боты при охоте 'Hunt' (см)."))
	float HuntConvergeRadius = 1200.f;

	// --- Движение (GASP gait speeds) ---
	// X=вперёд, Y=вбок (стрейф), Z=назад. Дефолты = родные значения GASP.
	// Враг применяет их в BP_BaseEnemy.BeginPlay: Set WalkSpeeds/RunSpeeds/SprintSpeeds/CrouchSpeeds
	// из GetAIConfig(). Motion Matching подбирает анимацию под скорость — держись недалеко от дефолтов,
	// иначе скольжение стоп. Порядок Walk < Run < Sprint обязателен. Кнопка ниже — сброс к GASP.
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement (GASP)", meta=(ToolTip="Скорость ходьбы (см/с): X=вперёд, Y=вбок, Z=назад. Дефолт GASP (200,180,150)."))
	FVector GaitWalkSpeeds = FVector(200.f, 180.f, 150.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement (GASP)", meta=(ToolTip="Скорость бега (см/с): X=вперёд, Y=вбок, Z=назад. Дефолт GASP (500,350,300)."))
	FVector GaitRunSpeeds = FVector(500.f, 350.f, 300.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement (GASP)", meta=(ToolTip="Скорость спринта (см/с): X=вперёд, Y=вбок, Z=назад. Дефолт GASP (700,700,700)."))
	FVector GaitSprintSpeeds = FVector(700.f, 700.f, 700.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement (GASP)", meta=(ToolTip="Скорость в присяде (см/с): X=вперёд, Y=вбок, Z=назад. Дефолт GASP (165,165,165)."))
	FVector GaitCrouchSpeeds = FVector(165.f, 165.f, 165.f);
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Movement (GASP)", meta=(ToolTip="БЫСТРЫЙ ШАГ при проверке (см/с): тот же gait Walk, но быстрее обычного патруля. Зовётся из Investigate. X=вперёд, Y=вбок, Z=назад."))
	FVector InvestigateWalkSpeeds = FVector(380.f, 330.f, 290.f);

	// Кнопка в Details: сбросить ВСЕ скорости движения к родным значениям GASP одним кликом.
	// (Отдельное поле можно сбросить штатной стрелкой revert рядом с ним.)
	UFUNCTION(CallInEditor, Category="Movement (GASP)", meta=(DisplayName="Reset Speeds To GASP"))
	void ResetMovementSpeedsToGaspDefault()
	{
		GaitWalkSpeeds   = FVector(200.f, 180.f, 150.f);
		GaitRunSpeeds    = FVector(500.f, 350.f, 300.f);
		GaitSprintSpeeds = FVector(700.f, 700.f, 700.f);
		GaitCrouchSpeeds = FVector(165.f, 165.f, 165.f);
		InvestigateWalkSpeeds = FVector(380.f, 330.f, 290.f);
	}
};
