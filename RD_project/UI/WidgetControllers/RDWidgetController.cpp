// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/WidgetControllers/RDWidgetController.h"

URDWidgetController::URDWidgetController()
{
}

void URDWidgetController::SetMainVariables(ARDPlayerController* PC, ARDPlayerState* PS, ARDGameState* GS, ABaseCharacter* Char,
                                           URDAbilitySystemComponent* ASC, URDAttributeSet* AS)
{
    RDPlayerController = PC;
    RDPlayerState = PS;
    RDGameState = GS;
    RDCharacter = Char;
    RDAbilitySysytemComponent = ASC;
    RDAttributeSet = AS;  
}

void URDWidgetController::WidgetReadyToReceiveData()
{
    SubscribeOnModelEvents();
    BroadcastInitialValues();
}

void URDWidgetController::SubscribeOnModelEvents()
{
    //implements in child classess..
}

void URDWidgetController::BroadcastInitialValues()
{
    //implements in child classess..
}
