// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/RDHUD.h"
#include "UI/Widgets/RDView.h"
#include "Core/RDGameState.h"
#include "Core/RDPlayerController.h"
#include "Core/RDPlayerState.h"
#include "GAS/RDAbilitySystemComponent.h"
#include "GAS/RDAttributeSet.h"
#include "UI/WidgetControllers/RDMainHUDWidgetController.h"

ARDHUD::ARDHUD()
{
    //
}

void ARDHUD::InitHUDWidget(ARDPlayerController* PC, ARDPlayerState* PS, ARDGameState* GS, ABaseCharacter* Char,
                           URDAbilitySystemComponent* ASC, URDAttributeSet* AS)
{
    if (!PC || !PS || !GS || !Char || !ASC || !AS || !GetWorld())
        return;

    checkf(RDMainViewWidgetClass, TEXT("ARDHUD::InitHUDWidget. Main view widget class is not set in the BP"));

    UUserWidget* Widget = CreateWidget<UUserWidget>(GetWorld(), RDMainViewWidgetClass);
	check(Widget);

    RDMainViewWidget = Cast<URDView>(Widget);
    check(RDMainViewWidget);

    URDMainHUDWidgetController* HUDVC = GetHUDWidgetController(PC, PS, GS, Char, ASC, AS);
    RDMainViewWidget->SetWidgetController(HUDVC);

    RDMainViewWidget->AddToViewport();
}

URDMainHUDWidgetController* ARDHUD::GetHUDWidgetController(ARDPlayerController* PC, ARDPlayerState* PS, ARDGameState* GS,
                                                           ABaseCharacter* Char, URDAbilitySystemComponent* ASC, URDAttributeSet* AS)
{
    if (!HUDWidgetController)
    {
        HUDWidgetController = NewObject<URDMainHUDWidgetController>(this, URDMainHUDWidgetController::StaticClass());
        if (HUDWidgetController)
        {
            HUDWidgetController->SetMainVariables(PC, PS, GS, Char, ASC, AS);
            return HUDWidgetController;
        }
    }

    return HUDWidgetController;
}
