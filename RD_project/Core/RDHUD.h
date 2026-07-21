// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "RDHUD.generated.h"

class URDView;
class ABaseCharacter;
class URDMainHUDWidgetController;
class ARDPlayerController;
class ARDPlayerState;
class ARDGameState;
class URDAbilitySystemComponent;
class URDAttributeSet;

UCLASS()
class RD_PROJECT_API ARDHUD : public AHUD
{
    GENERATED_BODY()

  public:
    ARDHUD();
    void InitHUDWidget(ARDPlayerController* PC,         //
                       ARDPlayerState* PS,              //
                       ARDGameState* GS,                //
                       ABaseCharacter* Char,            //
                       URDAbilitySystemComponent* ASC,  //
                       URDAttributeSet* AS);

  private:
    UPROPERTY(EditAnywhere)
    TSubclassOf<URDView> RDMainViewWidgetClass;

    UPROPERTY()
    TObjectPtr<URDView> RDMainViewWidget;

    UPROPERTY()
    TObjectPtr<URDMainHUDWidgetController> HUDWidgetController;

    // lazy initialization
    URDMainHUDWidgetController* GetHUDWidgetController(ARDPlayerController* PC,         //
                                                       ARDPlayerState* PS,              //
                                                       ARDGameState* GS,                //
                                                       ABaseCharacter* Char,            //
                                                       URDAbilitySystemComponent* ASC,  //
                                                       URDAttributeSet* AS);
};
