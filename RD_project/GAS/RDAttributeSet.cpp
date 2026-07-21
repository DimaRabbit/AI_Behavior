// Fill out your copyright notice in the Description page of Project Settings.

#include "GAS/RDAttributeSet.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerState.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"
#include "Logging/StructuredLog.h"

URDAttributeSet::URDAttributeSet()
{
    InitMaximumHealth(0.f);
    InitCurrentHealth(0.f);
    InitMaximumStamina(0.f);
    InitCurrentStamina(0.f);
    InitMaximumTime(0.f);
    InitCurrentTime(0.f);
    InitMaximumMoveSpeed(0.f);
}

void URDAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
    if (Attribute == GetMaximumMoveSpeedAttribute())
    {
        UpdateMovementSpeed(NewValue);
    }

    Super::PreAttributeChange(Attribute, NewValue);

}

void URDAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
    Super::PostGameplayEffectExecute(Data);

    if (Data.EvaluatedData.Attribute == GetCurrentHealthAttribute())
    {
        SetCurrentHealth(FMath::Clamp(GetCurrentHealth(), 0.0f, GetMaximumHealth()));
    }
    else if (Data.EvaluatedData.Attribute == GetCurrentStaminaAttribute())
    {
        SetCurrentStamina(FMath::Clamp(GetCurrentStamina(), 0.0f, GetMaximumStamina()));
    }
    else if (Data.EvaluatedData.Attribute == GetCurrentTimeAttribute())
    {
        SetCurrentTime(FMath::Clamp(GetCurrentTime(), 0.0f, GetMaximumTime()));
    }
    else if (Data.EvaluatedData.Attribute == GetMaximumMoveSpeedAttribute())
    {
        UpdateMovementSpeed();
    }
}

void URDAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME_CONDITION_NOTIFY(URDAttributeSet, CurrentHealth, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(URDAttributeSet, MaximumHealth, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(URDAttributeSet, CurrentStamina, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(URDAttributeSet, MaximumStamina, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(URDAttributeSet, CurrentTime, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(URDAttributeSet, MaximumTime, COND_None, REPNOTIFY_Always);
    DOREPLIFETIME_CONDITION_NOTIFY(URDAttributeSet, MaximumMoveSpeed, COND_None, REPNOTIFY_Always);
}

void URDAttributeSet::OnRep_CurrentHealth(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(URDAttributeSet, CurrentHealth, OldValue);
}

void URDAttributeSet::OnRep_MaximumHealth(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(URDAttributeSet, MaximumHealth, OldValue);
}

void URDAttributeSet::OnRep_CurrentStamina(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(URDAttributeSet, CurrentStamina, OldValue);
}

void URDAttributeSet::OnRep_MaximumStamina(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(URDAttributeSet, MaximumStamina, OldValue);
}

void URDAttributeSet::OnRep_CurrentTime(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(URDAttributeSet, CurrentTime, OldValue);
}

void URDAttributeSet::OnRep_MaximumTime(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(URDAttributeSet, MaximumTime, OldValue);
}

void URDAttributeSet::OnRep_MaximumMoveSpeed(const FGameplayAttributeData& OldValue)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(URDAttributeSet, MaximumMoveSpeed, OldValue);
    UpdateMovementSpeed();
}

void URDAttributeSet::UpdateMovementSpeed(float NewValue)
{
    APlayerState* PlayerState = Cast<APlayerState>(GetOwningActor());
    if (!PlayerState || !PlayerState->GetPawn())
        return;

    if (auto* MovementComp = PlayerState->GetPawn()->FindComponentByClass<UCharacterMovementComponent>())
    {
        if (NewValue < 0)
            NewValue = GetMaximumMoveSpeed();

        MovementComp->MaxWalkSpeed = NewValue;
        MovementComp->MaxWalkSpeedCrouched = NewValue;
    }
}
