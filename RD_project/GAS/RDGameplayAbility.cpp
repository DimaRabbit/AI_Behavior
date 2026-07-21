// Fill out your copyright notice in the Description page of Project Settings.


#include "GAS/RDGameplayAbility.h"
#include "AbilitySystemComponent.h"

URDGameplayAbility::URDGameplayAbility()
{
}

void URDGameplayAbility::InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
                                       const FGameplayAbilityActivationInfo ActivationInfo)
{
    Super::InputReleased(Handle, ActorInfo, ActivationInfo);

    if (bShouldAbilityEndedWhenInputReleased)
    {
        EndAbility(Handle, ActorInfo, ActivationInfo, true, false);
    }
}

void URDGameplayAbility::CancelAbilitiesDirectly()
{
    if (!HasAuthorityOrPredictionKey(GetCurrentActorInfo(), &CurrentActivationInfo))
        return;

    UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
    if (!ASC)
        return;

    ASC->CancelAbilities(&DirectCancelAbilitiesWithTag);
}
