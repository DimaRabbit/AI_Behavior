// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InteractionInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UInteractionInterface : public UInterface
{
	GENERATED_BODY()
};


class RD_PROJECT_API IInteractionInterface
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void LookAt(ABaseCharacter* Char);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    void SomethingInInventoryChanged(ABaseCharacter* Char);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void LookOut();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void RequestInteract(ACharacter* Char);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void AllowInteraction(ACharacter* Char);

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void StopInteractionByServer();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
	void CancelInteractionByCharacter();

	UFUNCTION(BlueprintImplementableEvent, BlueprintCallable)
    bool CanActorInteract() const;
};


