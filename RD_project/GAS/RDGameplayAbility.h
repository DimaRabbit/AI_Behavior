// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Abilities/GameplayAbility.h"
#include "CoreMinimal.h"
#include "RD_project.h"
#include "RDGameplayAbility.generated.h"

UCLASS()
class RD_PROJECT_API URDGameplayAbility : public UGameplayAbility
{
    GENERATED_BODY()

  public:
    URDGameplayAbility();

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Ability Input")
    ERDAbilityInputID AbilityInputID = ERDAbilityInputID::None;

  protected:
    virtual void InputReleased(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo) override;

    /* cancelling all abilities, with tags in DirectCancelAbilitiesWithTag property*/
    UFUNCTION(BlueprintCallable)
    void CancelAbilitiesDirectly();

    /** With that we can call CancelAbilitiesDirectly
    * and cancel abilities directly in code not at start such as CancelAbilitiesWithTag does.
    * Fill that container and call CancelAbilitiesDirectly() wherever you need
    */
    UPROPERTY(EditDefaultsOnly, Category = Tags, meta=(Categories="AbilityTagCategory"))
	FGameplayTagContainer DirectCancelAbilitiesWithTag;

    UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Ability Input")
    bool bShouldAbilityEndedWhenInputReleased{false};
};
