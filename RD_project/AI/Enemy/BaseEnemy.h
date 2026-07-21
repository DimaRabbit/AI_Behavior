// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyAIController.h"
#include "BaseEnemy.generated.h"

class USoundBase;
class USoundAttenuation;
class UAudioComponent;


UCLASS()
class  RD_PROJECT_API ABaseEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ABaseEnemy();

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(ReplicatedUsing= OnRep_AwarenessLevel)
	float AwarenessLevel = 0.0f;

	UPROPERTY(Replicated)
	FVector LastKnowPlayerLocation = FVector::ZeroVector;
	
	UPROPERTY(Replicated)
	FVector LastNoiseLocation = FVector::ZeroVector;

	UPROPERTY()
	FVector LastConfirmedTargetLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing=OnRep_CurrentState, Category="AI")
	EEnemyAIState CurrentState = EEnemyAIState::Patrol;

	UPROPERTY(Replicated)
	AActor* CurrentTarget = nullptr;

	UPROPERTY(BlueprintReadOnly, Replicated, Category="AI")
	bool bIsChasing =false;

	UFUNCTION(BlueprintCallable, Category = "AI| Replication")
	void UpdateReplicatedData(float NewAwareness, const FVector& LastKnowLoc, EEnemyAIState NewState);

	UFUNCTION(BlueprintCallable, Category = "AI| Replication")
	void UpdateAIState(EEnemyAIState NewState);


	UFUNCTION(BlueprintImplementableEvent, Category = "AI")
	void OnAIStateChanged(EEnemyAIState NewState);

	UFUNCTION(BlueprintImplementableEvent, Category = "AI")
	void OnPatrolIdleLook();

	UFUNCTION(BlueprintImplementableEvent, Category = "AI")
	void SetWalkSpeedTier(const FVector& NewWalkSpeeds);

	UFUNCTION()
	void OnRep_CurrentState();

	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category = "Alert")
	class UWidgetComponent* AlertComponent;

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category = "Alert")
	TSubclassOf<UUserWidget> AlertWidgetClass;

	UFUNCTION(BlueprintCallable, Category = "Alert")
	void ShowAlert(FString AlerText, FLinearColor Color = FLinearColor::Red, float Duration = 2.0f, bool bForceShow = false);

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite)
	bool bDebugVision = false;

	UPROPERTY(Replicated, EditAnywhere, BlueprintReadWrite, Category="Movement")
	bool bShouldCrouch=false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category="AI")
	bool bCheckShouldRun = false;

	// --- Стамина: в погоне спринт кончается → бежит трусцой (Run), отдышался → снова спринт ---
	UPROPERTY(Replicated, BlueprintReadOnly, Category="AI|Stamina")
	float CurrentStamina = 100.f;

	// true = может спринтить; false = выдохся, бежит трусцой пока не восстановит до порога (гистерезис).
	UPROPERTY(ReplicatedUsing=OnRep_CanSprint, BlueprintReadOnly, Category="AI|Stamina")
	bool bCanSprint = true;

	UFUNCTION()
	void OnRep_CanSprint();

	// Дёргается при флипе bCanSprint ПОСРЕДИ Chase (стейт не меняется → OnAIStateChanged не сработает).
	// BP: Branch(CurrentState==Chase) → Set Gait = (bCanSprint ? Sprint : Run).
	UFUNCTION(BlueprintImplementableEvent, Category="AI|Stamina")
	void OnChaseGaitShouldUpdate();

	// --- Voices (реплики по переходам состояний) ---
	// Выбирает слот по переходу Old→New и проигрывает случайный вариант (сервер решает, Multicast играет у всех).
	void PlayVoiceForTransition(EEnemyAIState OldState, EEnemyAIState NewState);
	void PlayVoiceFromArray(const TArray<USoundBase*>& Options, class USoundAttenuation* Atten, bool bForce);
	void UpdateIdleVoice(float DeltaTime); // Idle-бубнёж в патруле по таймеру (сервер)

	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_PlayVoice(USoundBase* Sound, USoundAttenuation* Atten, float InnerRadius, float FalloffDistance);

	float LastVoiceTime = -1000.f;   // сервер: время последней реплики (для кулдауна)
	float IdleVoiceTimer = 0.f;      // сервер: накопитель времени в патруле
	float IdleVoiceNextAt = 25.f;    // сервер: когда сыграть следующий idle

	// Один голосовой канал на врага: новая реплика ПРЕРЫВАЕТ текущую (нет наложения на самом боте).
	UPROPERTY(VisibleAnywhere, Category="Voices")
	UAudioComponent* VoiceAudioComp = nullptr;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void PossessedBy(AController* NewController) override;

	UFUNCTION()
	void OnRep_AwarenessLevel();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnStateChanged(EEnemyAIState NewState);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Collision")
	class USphereComponent* CollisionComp;

	FTimerHandle AlertTimer;
public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Серверный расчёт стамины (расход на спринте в погоне / восстановление), см. поля выше.
	void UpdateStamina(float DeltaTime);

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintPure, Category="AI")
	AEnemyAIController* GetEnemyAIController()const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
	float PatrolSpeed = 180.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
	float SearchSpeed = 260.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Movement")
	float ChaseSpeed = 450.f;

	UPROPERTY(BlueprintReadOnly)
	bool bRecievedTouchStimulus = false;

	UPROPERTY(BlueprintReadOnly)
	FVector CashedTouchLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	float CashedTouchStrenhgt = 0.f;

	// ЛЕГАСИ: ни на что не влияет (скоростью рулит GASP gait). Оставлено, чтобы не ломать возможные BP-ссылки.
	UPROPERTY(BlueprintReadWrite)
	float DesiredMoveSpeed = 180.f;

	UPROPERTY(BlueprintReadOnly, Category="AI|Perception")
	float VisualThreat = 0.f;

	UPROPERTY(BlueprintReadOnly, Category="AI|Perception")
	float AudioThreat = 0.f;

	UPROPERTY(BlueprintReadOnly, Category="AI|Perception")
	float TouchThreat = 0.f;

	UFUNCTION()
	void RegisterTouchStimulus(const FVector& Location, float Strenght);

	UFUNCTION()
	void OnSphereOverlap( UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult);
	
};
