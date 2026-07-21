// Fill out your copyright notice in the Description page of Project Settings.
#include "BaseEnemy.h"
#include "GameplayTagsSettings.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextBlock.h"
#include "BaseCharacter.h"
#include "Components/WidgetComponent.h"
#include "Components/SphereComponent.h"
#include "Net/UnrealNetwork.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EnemyAIConfig.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Components/AudioComponent.h"


// Sets default values
ABaseEnemy::ABaseEnemy()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	AIControllerClass = AEnemyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed= PatrolSpeed;
	GetCharacterMovement()->bUseControllerDesiredRotation = false;
	GetCapsuleComponent()->SetGenerateOverlapEvents(true);
	
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCharacterMovement()->SetIsReplicated(true);
	
	bReplicates = true;
	
	SetNetUpdateFrequency(20.f);
	SetMinNetUpdateFrequency(10.f);

	AlertComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("WidgetComponent"));
	AlertComponent->SetupAttachment(RootComponent);
	AlertComponent->SetWidgetSpace(EWidgetSpace::Screen);
	AlertComponent->SetDrawSize(FVector2D(150.f, 80.f));
	AlertComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 120.0f));
	AlertComponent->SetVisibility(false);
	AlertComponent->SetWidgetClass(AlertWidgetClass);

	CollisionComp = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComp"));
	CollisionComp->SetupAttachment(RootComponent);
	CollisionComp->SetSphereRadius(120.f, true);
	CollisionComp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CollisionComp->SetGenerateOverlapEvents(true);
	CollisionComp->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionComp->SetCollisionResponseToChannel(ECC_Pawn,ECR_Overlap);
	CollisionComp->SetCanEverAffectNavigation(false);

	// Голосовой канал врага (один звук за раз, следует за ботом).
	VoiceAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("VoiceAudioComp"));
	VoiceAudioComp->SetupAttachment(RootComponent);
	VoiceAudioComp->bAutoActivate = false;
}

void ABaseEnemy::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ABaseEnemy, AwarenessLevel);
	DOREPLIFETIME(ABaseEnemy, LastKnowPlayerLocation);
	DOREPLIFETIME(ABaseEnemy, bIsChasing);
	DOREPLIFETIME(ABaseEnemy, LastNoiseLocation);
	DOREPLIFETIME(ABaseEnemy, CurrentState);
	DOREPLIFETIME(ABaseEnemy, CurrentTarget);
	DOREPLIFETIME(ABaseEnemy, bDebugVision);
	DOREPLIFETIME(ABaseEnemy, AlertWidgetClass);
	DOREPLIFETIME(ABaseEnemy, AlertComponent);
	DOREPLIFETIME(ABaseEnemy, bShouldCrouch);
	DOREPLIFETIME(ABaseEnemy, bCheckShouldRun);
	DOREPLIFETIME(ABaseEnemy, CurrentStamina);
	DOREPLIFETIME(ABaseEnemy, bCanSprint);
}

void ABaseEnemy::UpdateReplicatedData(float NewAwareness, const FVector& LastKnowLoc, EEnemyAIState NewState)
{
	AwarenessLevel = NewAwareness;
	CurrentState = NewState;
	bIsChasing = (NewState == EEnemyAIState::Chase);

	ForceNetUpdate();
}

void ABaseEnemy::UpdateAIState(EEnemyAIState NewState)
{
	if (CurrentState == NewState) return;

	const EEnemyAIState OldState = CurrentState;
	CurrentState = NewState;

	bIsChasing = (NewState == EEnemyAIState::Chase);

	ForceNetUpdate();

	Multicast_OnStateChanged(NewState);

	OnAIStateChanged(NewState);   // сервер: обновить походку/скорость (событие, не Tick)

	PlayVoiceForTransition(OldState, NewState); // реплика по переходу (Spotted/Suspicious/Alert/Lost/GiveUp)
}

void ABaseEnemy::PlayVoiceForTransition(EEnemyAIState OldState, EEnemyAIState NewState)
{
	if (!HasAuthority()) return;

	AEnemyAIController* Ctrl = GetEnemyAIController();
	const UEnemyAIConfig* Cfg = Ctrl ? Ctrl->GetAIConfig() : nullptr;
	if (!Cfg || !Cfg->bVoicesEnabled) return;

	const TArray<USoundBase*>* Slot = nullptr;
	bool bForce = false;

	if (NewState == EEnemyAIState::Chase && OldState != EEnemyAIState::Chase && OldState != EEnemyAIState::Attack)
	{
		Slot = &Cfg->SpottedVoices;  // засёк игрока → в погоню
		bForce = true;               // высший приоритет — игнорирует кулдаун
	}
	else if (NewState == EEnemyAIState::Suspicion && OldState == EEnemyAIState::Patrol)
	{
		Slot = &Cfg->SuspiciousVoices; // «а? кто там?»
	}
	else if (NewState == EEnemyAIState::Search)
	{
		// В поиск из погони = упустил (Lost); из подозрения/патруля = пошёл прочёсывать (Alert).
		Slot = (OldState == EEnemyAIState::Chase) ? &Cfg->LostVoices : &Cfg->AlertVoices;
	}
	else if (NewState == EEnemyAIState::Patrol &&
		(OldState == EEnemyAIState::Suspicion || OldState == EEnemyAIState::Search || OldState == EEnemyAIState::Investigate))
	{
		Slot = &Cfg->GiveUpVoices;   // потерял интерес, вернулся в патруль
	}

	if (Slot)
	{
		PlayVoiceFromArray(*Slot, Cfg->VoiceAttenuation, bForce);
	}
}

void ABaseEnemy::PlayVoiceFromArray(const TArray<USoundBase*>& Options, USoundAttenuation* Atten, bool bForce)
{
	if (!HasAuthority() || Options.Num() == 0 || !GetWorld()) return;

	const float Now = GetWorld()->GetTimeSeconds();
	AEnemyAIController* Ctrl = GetEnemyAIController();
	const UEnemyAIConfig* Cfg = Ctrl ? Ctrl->GetAIConfig() : nullptr;
	const float Cooldown = Cfg ? Cfg->VoiceCooldown : 2.5f;
	if (!bForce && (Now - LastVoiceTime) < Cooldown) return; // личный кулдаун (кроме форса)

	// Анти-хор: глобальная пауза между репликами РАЗНЫХ ботов. Реальное время (FPlatformTime) — не сбрасывается
	// между PIE-сессиями и общее на весь серверный мир. Spotted (bForce) пробивает.
	static double s_LastGlobalVoiceRealTime = -1000.0;
	const double NowReal = FPlatformTime::Seconds();
	const float GlobalCd = Cfg ? Cfg->GlobalVoiceCooldown : 1.2f;
	if (!bForce && (NowReal - s_LastGlobalVoiceRealTime) < GlobalCd) return;

	// случайный НЕпустой вариант
	TArray<USoundBase*> Valid;
	for (USoundBase* S : Options) { if (S) Valid.Add(S); }
	if (Valid.Num() == 0) return;

	USoundBase* Pick = Valid[FMath::RandRange(0, Valid.Num() - 1)];
	LastVoiceTime = Now;
	s_LastGlobalVoiceRealTime = NowReal;
	const float Inner = Cfg ? Cfg->VoiceHearInnerRadius : 800.f;
	const float Falloff = Cfg ? Cfg->VoiceHearFalloffDistance : 3000.f;
	Multicast_PlayVoice(Pick, Atten, Inner, Falloff);
}

void ABaseEnemy::Multicast_PlayVoice_Implementation(USoundBase* Sound, USoundAttenuation* Atten, float InnerRadius, float FalloffDistance)
{
	if (!Sound || !VoiceAudioComp) return;

	// Один голосовой канал: новая реплика прерывает текущую (нет наложения на боте).
	VoiceAudioComp->Stop();
	VoiceAudioComp->SetSound(Sound);

	// Затухание по дистанции: если задан ассет — берём его настройки; иначе строим сферу из радиусов конфига.
	FSoundAttenuationSettings S;
	if (Atten)
	{
		S = Atten->Attenuation;
	}
	else if (FalloffDistance > 0.f)
	{
		S.bAttenuate = true;
		S.AttenuationShape = EAttenuationShape::Sphere;
		S.AttenuationShapeExtents = FVector(FMath::Max(InnerRadius, 1.f), 0.f, 0.f); // X = радиус полной громкости
		S.FalloffDistance = FalloffDistance;
		S.DistanceAlgorithm = EAttenuationDistanceModel::NaturalSound; // естественный спад для голоса
	}
	VoiceAudioComp->AdjustAttenuation(S); // применяем override затухания на канал
	VoiceAudioComp->Play();
}

void ABaseEnemy::UpdateIdleVoice(float DeltaTime)
{
	if (!HasAuthority()) return;

	AEnemyAIController* Ctrl = GetEnemyAIController();
	const UEnemyAIConfig* Cfg = Ctrl ? Ctrl->GetAIConfig() : nullptr;
	if (!Cfg || !Cfg->bVoicesEnabled)
	{
		IdleVoiceTimer = 0.f;
		return;
	}

	// Idle-бубнёж только в спокойном патруле.
	if (CurrentState != EEnemyAIState::Patrol)
	{
		IdleVoiceTimer = 0.f;
		return;
	}

	IdleVoiceTimer += DeltaTime;
	if (IdleVoiceTimer >= IdleVoiceNextAt)
	{
		PlayVoiceFromArray(Cfg->IdleVoices, Cfg->VoiceAttenuation, false);
		IdleVoiceTimer = 0.f;
		IdleVoiceNextAt = FMath::FRandRange(Cfg->IdleVoiceMinInterval, Cfg->IdleVoiceMaxInterval);
	}
}

void ABaseEnemy::OnRep_CurrentState()
{
	OnAIStateChanged(CurrentState);   // клиенты: обновить походку/скорость при репликации стейта
}

void ABaseEnemy::ShowAlert(FString AlertText, FLinearColor Color, float Duration, bool bForceShow)
{
	if (!AlertComponent) 
	{
		UE_LOG(LogTemp, Warning, TEXT("ShowAlert: AlertComponent is NULL"));
		return;
	}

	if (!bForceShow)
	{
		ABaseCharacter* LocalPlayer = nullptr;
		if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
		{
			LocalPlayer = Cast<ABaseCharacter>(PC->GetPawn());
		}

		if (!LocalPlayer || !LocalPlayer->bShowEnemyAlerts)
		{
			return;
		}
	}
		if (AlertWidgetClass && !AlertComponent->GetWidget())
		{
			AlertComponent->SetWidgetClass(AlertWidgetClass);
		}

		UUserWidget* Widget = AlertComponent->GetUserWidgetObject();
		if (Widget)
		{
		
			if (UTextBlock* Text = Cast<UTextBlock>(Widget->GetWidgetFromName("AlertText")))
			{
				Text->SetText(FText::FromString(AlertText));
				Text->SetColorAndOpacity(FSlateColor(Color));
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("ShowAlert: Text Block 'Text Block' not found in widget!"));
			}
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("ShowAlert: Widget Object is NULL"));
		}

		AlertComponent->SetVisibility(true);

		GetWorldTimerManager().ClearTimer(AlertTimer);
		GetWorldTimerManager().SetTimer(AlertTimer, [this]()
		{
			if (AlertComponent)
				AlertComponent->SetVisibility(false);
		}, Duration, false);
	
}

// Called when the game starts or when spawned
void ABaseEnemy::BeginPlay()
{
	Super::BeginPlay();
	
}

void ABaseEnemy::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	
}

void ABaseEnemy::OnRep_AwarenessLevel()
{
	
}

void ABaseEnemy::Multicast_OnStateChanged_Implementation(EEnemyAIState NewState)
{
	CurrentState = NewState;
}

// Called every frame
void ABaseEnemy::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	UpdateStamina(DeltaTime);
	UpdateIdleVoice(DeltaTime);
}

void ABaseEnemy::UpdateStamina(float DeltaTime)
{
	if (!HasAuthority()) return; // стамина считается на сервере, флаг реплицируется на клиентов

	AEnemyAIController* Ctrl = GetEnemyAIController();
	const UEnemyAIConfig* Cfg = Ctrl ? Ctrl->GetAIConfig() : nullptr;
	if (!Cfg || !Cfg->bStaminaEnabled) return;

	// «Спринтит прямо сейчас» = в погоне И ещё есть силы. Attack оставляем спринтом всегда (не тратим стамину).
	const bool bSprintingNow = (CurrentState == EEnemyAIState::Chase) && bCanSprint;
	const bool bWasCanSprint = bCanSprint;

	if (bSprintingNow)
	{
		CurrentStamina = FMath::Max(0.f, CurrentStamina - Cfg->StaminaDrainPerSec * DeltaTime);
		if (CurrentStamina <= 0.f)
		{
			bCanSprint = false; // выдохся → бежит трусцой
		}
	}
	else
	{
		CurrentStamina = FMath::Min(Cfg->MaxStamina, CurrentStamina + Cfg->StaminaRegenPerSec * DeltaTime);
		// гистерезис: снова спринтить только когда отдышался до порога (а не сразу с 0)
		if (!bCanSprint && CurrentStamina >= Cfg->StaminaRecoverThreshold * Cfg->MaxStamina)
		{
			bCanSprint = true;
		}
	}

	// Флип посреди Chase → стейт не менялся, OnAIStateChanged не сработает — дёргаем обновление походки сами (сервер).
	if (bCanSprint != bWasCanSprint && CurrentState == EEnemyAIState::Chase)
	{
		OnChaseGaitShouldUpdate();
	}
}

void ABaseEnemy::OnRep_CanSprint()
{
	// Клиенты: флаг приехал с сервера → пересчитать походку в погоне (по образцу OnRep_CurrentState).
	if (CurrentState == EEnemyAIState::Chase)
	{
		OnChaseGaitShouldUpdate();
	}
}

// Called to bind functionality to input
void ABaseEnemy::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}

AEnemyAIController* ABaseEnemy::GetEnemyAIController() const
{
	return Cast<AEnemyAIController>(GetController());
}

void ABaseEnemy::RegisterTouchStimulus(const FVector& Location, float Strenght)
{
	bRecievedTouchStimulus = true;
	CashedTouchLocation = Location;
	CashedTouchStrenhgt = Strenght;
}

void ABaseEnemy::OnSphereOverlap( UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	ABaseCharacter* Player = Cast<ABaseCharacter>(OtherActor);
	if (!Player)return;

	RegisterTouchStimulus(Player->GetActorLocation(), 1.0f);
}


