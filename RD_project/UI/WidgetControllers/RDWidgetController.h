// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "RDWidgetController.generated.h"

/*Simple implementation of the MVC pattern, where view is a widget, this is controller and CharacterBase is a model*/
class ARDPlayerController;
class ARDPlayerState;
class ARDGameState;
class URDAbilitySystemComponent;
class URDAttributeSet;
class ABaseCharacter;

UCLASS()
class RD_PROJECT_API URDWidgetController : public UObject
{
    GENERATED_BODY()

  public:
    URDWidgetController();

    void SetMainVariables(ARDPlayerController* PC,         //
                          ARDPlayerState* PS,              //
                          ARDGameState* GS,                //
                          ABaseCharacter* Char,            //
                          URDAbilitySystemComponent* ASC,  //
                          URDAttributeSet* AS);

    UFUNCTION(BlueprintCallable)
    void WidgetReadyToReceiveData();
  protected:
    virtual void SubscribeOnModelEvents();
    virtual void BroadcastInitialValues();

    UPROPERTY()
    TObjectPtr<ARDPlayerController> RDPlayerController;

    UPROPERTY()
    TObjectPtr<ARDPlayerState> RDPlayerState;

    UPROPERTY()
    TObjectPtr<ARDGameState> RDGameState;

    UPROPERTY()
    TObjectPtr<ABaseCharacter> RDCharacter;

    UPROPERTY()
    TObjectPtr<URDAbilitySystemComponent> RDAbilitySysytemComponent;

    UPROPERTY()
    TObjectPtr<URDAttributeSet> RDAttributeSet;
};
