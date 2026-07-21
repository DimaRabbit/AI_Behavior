// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/WidgetControllers/RDMainHUDWidgetController.h"
#include "Core/BaseCharacter.h"
#include "InventoryComponent.h"
#include "Core/RDGameState.h"
#include "Core/RDPlayerController.h"
#include "Core/RDPlayerState.h"
#include "GAS/RDAbilitySystemComponent.h"
#include "GAS/RDAttributeSet.h"

#include "Logging/StructuredLog.h"

void URDMainHUDWidgetController::SubscribeOnModelEvents()
{
    if (RDGameState)
    {
        RDGameState->OnToggleNotificationDelegate.BindUFunction(this, FName("OnToggleGlobalNotification_BindFunc"));
        RDGameState->OnCurrentObjectivesChangedDelegate.BindUFunction(this, FName("OnCurrentObjectivesChanged_BindFunc"));
        RDGameState->OnFinishedObjectivesChangedDelegate.BindUFunction(this, FName("OnFinishedObjectivesChanged_BindFunc"));
    }

    if (RDPlayerController)
    {
        RDPlayerController->OnToggleLocalNotificationDelegate.BindUFunction(this, FName("OnToggleLocalNotification_BindFunc"));
        RDPlayerController->OnToggleLocalVisualTimeGainDelegate.BindUFunction(this, FName("OnToggleLocalVisualTimeGain_BindFunc"));
    }

    if (RDCharacter)
    {
        RDCharacter->OnInventoryActiveSlotChangedDelegate.BindUFunction(this, FName("ActiveSlotChanged_BindFunc"));
        RDCharacter->OnInventoryActiveModeChangedDelegate.BindUFunction(this, FName("ActiveItemModeChanged_BindFunc"));
        RDCharacter->OnInventoryChangedDelegate.BindUFunction(this, FName("OnIventoryChanged_BindFunc"));
        RDCharacter->OnHeavyItemChangeDelegate.BindUFunction(this, FName("OnHeavyItemChanged_BindFunc"));
        RDCharacter->OnLightItemChangeDelegate.BindUFunction(this, FName("OnLightItemChanged_BindFunc"));
    }

    if (RDAbilitySysytemComponent && RDAttributeSet)
    {
        RDAbilitySysytemComponent->GetGameplayAttributeValueChangeDelegate(RDAttributeSet->GetCurrentHealthAttribute())
            .AddLambda([this](const FOnAttributeChangeData& Data) { OnHealthChangeDelegate.Broadcast(Data.NewValue); });

        RDAbilitySysytemComponent->GetGameplayAttributeValueChangeDelegate(RDAttributeSet->GetMaximumHealthAttribute())
            .AddLambda([this](const FOnAttributeChangeData& Data) { OnMaxHealthChangeDelegate.Broadcast(Data.NewValue); });

        RDAbilitySysytemComponent->GetGameplayAttributeValueChangeDelegate(RDAttributeSet->GetCurrentStaminaAttribute())
            .AddLambda([this](const FOnAttributeChangeData& Data) { OnStaminaChangeDelegate.Broadcast(Data.NewValue); });

        RDAbilitySysytemComponent->GetGameplayAttributeValueChangeDelegate(RDAttributeSet->GetMaximumStaminaAttribute())
            .AddLambda([this](const FOnAttributeChangeData& Data) { OnMaxStaminaChangeDelegate.Broadcast(Data.NewValue); });
    }
}

void URDMainHUDWidgetController::BroadcastInitialValues()
{
    if (!RDAttributeSet || !RDCharacter)
        return;

    OnHealthChangeDelegate.Broadcast(RDAttributeSet->GetCurrentHealth());
    OnMaxHealthChangeDelegate.Broadcast(RDAttributeSet->GetMaximumHealth());
    OnStaminaChangeDelegate.Broadcast(RDAttributeSet->GetCurrentStamina());
    OnMaxStaminaChangeDelegate.Broadcast(RDAttributeSet->GetMaximumStamina());

    if (RDCharacter->GetInventoryComponent())
    {
        OnWCInventoryActiveSlotChangedDelegate.Broadcast(RDCharacter->GetInventoryComponent()->GetActiveInventorySlot());
    }
}

void URDMainHUDWidgetController::OnIventoryChanged_BindFunc(const TArray<FInventoryUIData>& Data) const
{
    OnWCInventoryChangedDelegate.Broadcast(Data);
}

void URDMainHUDWidgetController::ActiveSlotChanged_BindFunc(int32 NewSlot) const
{
    OnWCInventoryActiveSlotChangedDelegate.Broadcast(NewSlot);
}

void URDMainHUDWidgetController::ActiveItemModeChanged_BindFunc(int32 Slot, EPickUpItemMode Mode)
{
    OnWCInventoryActiveModeChangedDelegate.Broadcast(Slot, Mode);
}

void URDMainHUDWidgetController::OnHeavyItemChanged_BindFunc(FText HeavyItemName, bool bIsCarrying) const
{
    OnWCHeavyItemChangedDelegate.Broadcast(HeavyItemName, bIsCarrying);
}

void URDMainHUDWidgetController::OnLightItemChanged_BindFunc(FText LightItemName, bool bIsCarrying) const
{
    OnWCLightItemChangedDelegate.Broadcast(LightItemName, bIsCarrying);
}

void URDMainHUDWidgetController::OnToggleGlobalNotification_BindFunc(const ENotificationType Type, const FString& HeadText,
                                                                     const FString& DescriptionText) const
{
    OnWCToggleGlobalNotificationDelegate.Broadcast(Type, HeadText, DescriptionText);
}

void URDMainHUDWidgetController::OnToggleLocalNotification_BindFunc(const ENotificationType Type,         //
                                                               const FString& FirstHeadText,         //
                                                               const FString& FirstDescriptionText,  //
                                                               const FString& SecondHeadText,        //
                                                               const FString& SecondDescriptionText) const
{
    OnWCToggleLocalNotificationDelegate.Broadcast(Type, FirstHeadText, FirstDescriptionText,SecondHeadText,SecondDescriptionText);
}

void URDMainHUDWidgetController::OnToggleLocalVisualTimeGain_BindFunc(int32 TimeDifference) const
{
    OnWCToggleLocalVisualTimeGainDelegate.Broadcast(TimeDifference);
}

void URDMainHUDWidgetController::OnCurrentObjectivesChanged_BindFunc(TArray<FObjectiveData> Data) const
{
    OnWCCurrentObjectivesChangedDelegate.Broadcast(Data);
}

void URDMainHUDWidgetController::OnFinishedObjectivesChanged_BindFunc(TArray<FObjectiveData> Data) const
{
    OnWCFinishedObjectivesChangedDelegate.Broadcast(Data);
}