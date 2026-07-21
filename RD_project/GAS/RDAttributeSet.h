// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "RDAttributeSet.generated.h"

// Use macros from AttributeSet.h
#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
		GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
		GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
		GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
		GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

UCLASS()
class RD_PROJECT_API URDAttributeSet : public UAttributeSet
{
	GENERATED_BODY()
	
public:
	URDAttributeSet();

	// Attribute Set Overrides.
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

	// Set Attributes to replicate.
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// Holds the current value for Health.
	UPROPERTY(BlueprintReadOnly, Category = "RD Attribute Set", ReplicatedUsing = OnRep_CurrentHealth)
	FGameplayAttributeData CurrentHealth;
	ATTRIBUTE_ACCESSORS(URDAttributeSet, CurrentHealth)

	// Holds the maximum value for Health.
	UPROPERTY(BlueprintReadOnly, Category = "RD Attribute Set", ReplicatedUsing = OnRep_MaximumHealth)
	FGameplayAttributeData MaximumHealth;
	ATTRIBUTE_ACCESSORS(URDAttributeSet, MaximumHealth)

	// Holds the current value for Stamina.
	UPROPERTY(BlueprintReadOnly, Category = "RD Attribute Set", ReplicatedUsing = OnRep_CurrentStamina)
	FGameplayAttributeData CurrentStamina;
	ATTRIBUTE_ACCESSORS(URDAttributeSet, CurrentStamina)

	// Holds the maximum value for Stamina.
	UPROPERTY(BlueprintReadOnly, Category = "RD Attribute Set", ReplicatedUsing = OnRep_MaximumStamina)
	FGameplayAttributeData MaximumStamina;
	ATTRIBUTE_ACCESSORS(URDAttributeSet, MaximumStamina)

	// Holds the current value for Time.
	UPROPERTY(BlueprintReadOnly, Category = "RD Attribute Set", ReplicatedUsing = OnRep_CurrentTime)
	FGameplayAttributeData CurrentTime;
	ATTRIBUTE_ACCESSORS(URDAttributeSet, CurrentTime)

	// Holds the maximum value for Time.
	UPROPERTY(BlueprintReadOnly, Category = "RD Attribute Set", ReplicatedUsing = OnRep_MaximumTime)
	FGameplayAttributeData MaximumTime;
	ATTRIBUTE_ACCESSORS(URDAttributeSet, MaximumTime)

	// Holds the maximum value for Move Speed.
	UPROPERTY(BlueprintReadOnly, Category = "RD Attribute Set", ReplicatedUsing = OnRep_MaximumMoveSpeed)
	FGameplayAttributeData MaximumMoveSpeed;
	ATTRIBUTE_ACCESSORS(URDAttributeSet, MaximumMoveSpeed)

protected:
	UFUNCTION()
	virtual void OnRep_CurrentHealth(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_MaximumHealth(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_CurrentStamina(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_MaximumStamina(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_CurrentTime(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_MaximumTime(const FGameplayAttributeData& OldValue);

	UFUNCTION()
	virtual void OnRep_MaximumMoveSpeed(const FGameplayAttributeData& OldValue);

	private:
    void UpdateMovementSpeed(float NewValue = -1.f);
};
