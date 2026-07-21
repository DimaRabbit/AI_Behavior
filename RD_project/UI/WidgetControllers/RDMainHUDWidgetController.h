// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/WidgetControllers/RDWidgetController.h"
#include "RDMainHUDWidgetController.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWCInventoryActiveSlotChangedSignature, int32, NewSlotIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWCInventoryChangedSignature, const TArray<FInventoryUIData>&, Data);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWCInventoryActiveModeChangedSignature, int32, NewSlotIndex, EPickUpItemMode, NewMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWCHeavyItemChangedSignature, FText, HeavyItemName, bool, bIsCarrying);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnWCLightItemChangedSignature, FText, LightItemName, bool, bIsCarrying);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWCAttributeChangedSignature, float, NewValue);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnWCToggleGlobalNotificationSignature, const ENotificationType, Type,const FString&, HeadText, const FString&, DescriptionText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnWCToggleLocalNotificationSignature, //
                                              const ENotificationType, Type,         //
                                              const FString&, FirstHeadText,         //
                                              const FString&, FirstDescriptionText,  //
                                              const FString&, SecondHeadText,        //
                                              const FString&, SecondDescriptionText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWCToggleLocalVisualTimeGainSignature, int32, TimeDifference);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWCObjectivesChangedSignature, const TArray<FObjectiveData>&, ObjectiveData);

UCLASS(BlueprintType, Blueprintable)
class RD_PROJECT_API URDMainHUDWidgetController : public URDWidgetController
{
    GENERATED_BODY()

  public:
    UPROPERTY(BlueprintAssignable, Category = "Inventory")
    FOnWCInventoryActiveSlotChangedSignature OnWCInventoryActiveSlotChangedDelegate;

    UPROPERTY(BlueprintAssignable, Category = "Inventory")
    FOnWCInventoryChangedSignature OnWCInventoryChangedDelegate;

    UPROPERTY(BlueprintAssignable, Category = "Inventory")
    FOnWCHeavyItemChangedSignature OnWCHeavyItemChangedDelegate;

    UPROPERTY(BlueprintAssignable, Category = "Inventory")
    FOnWCLightItemChangedSignature OnWCLightItemChangedDelegate;

    UPROPERTY(BlueprintAssignable, Category = "Inventory")
    FOnWCInventoryActiveModeChangedSignature OnWCInventoryActiveModeChangedDelegate;

    UPROPERTY(BlueprintAssignable, Category = "Attributes")
    FOnWCAttributeChangedSignature OnHealthChangeDelegate;

    UPROPERTY(BlueprintAssignable, Category = "Attributes")
    FOnWCAttributeChangedSignature OnMaxHealthChangeDelegate;

    UPROPERTY(BlueprintAssignable, Category = "Attributes")
    FOnWCAttributeChangedSignature OnStaminaChangeDelegate;

    UPROPERTY(BlueprintAssignable, Category = "Attributes")
    FOnWCAttributeChangedSignature OnMaxStaminaChangeDelegate;

    UPROPERTY(BlueprintAssignable, Category = "ObjectivesAndNotifications")
    FOnWCToggleGlobalNotificationSignature OnWCToggleGlobalNotificationDelegate;

    UPROPERTY(BlueprintAssignable, Category = "ObjectivesAndNotifications")
    FOnWCToggleLocalNotificationSignature OnWCToggleLocalNotificationDelegate;

    UPROPERTY(BlueprintAssignable, Category = "ObjectivesAndNotifications")
    FOnWCObjectivesChangedSignature OnWCCurrentObjectivesChangedDelegate;

    UPROPERTY(BlueprintAssignable, Category = "ObjectivesAndNotifications")
    FOnWCObjectivesChangedSignature OnWCFinishedObjectivesChangedDelegate;

    UPROPERTY(BlueprintAssignable, Category = "ObjectivesAndNotifications")
    FOnWCToggleLocalVisualTimeGainSignature OnWCToggleLocalVisualTimeGainDelegate;

  protected:
    virtual void SubscribeOnModelEvents() override;
    virtual void BroadcastInitialValues() override;

  private:
    UFUNCTION()
    void OnIventoryChanged_BindFunc(const TArray<FInventoryUIData>& Data) const;

    UFUNCTION()
    void ActiveSlotChanged_BindFunc(int32 NewSlot) const;

    UFUNCTION()
    void ActiveItemModeChanged_BindFunc(int32 Slot, EPickUpItemMode Mode);

    UFUNCTION()
    void OnHeavyItemChanged_BindFunc(FText HeavyItemName, bool bIsCarrying) const;

    UFUNCTION()
    void OnLightItemChanged_BindFunc(FText LightItemName, bool bIsCarrying) const;

    UFUNCTION()
	void OnToggleGlobalNotification_BindFunc(const ENotificationType Type,const FString& HeadText, const FString& DescriptionText) const;

    UFUNCTION()
    void OnToggleLocalNotification_BindFunc(const ENotificationType Type,         //
                                       const FString& FirstHeadText,         //
                                       const FString& FirstDescriptionText,  //
                                       const FString& SecondHeadText,        //
                                       const FString& SecondDescriptionText) const;

    UFUNCTION()
    void OnToggleLocalVisualTimeGain_BindFunc(int32 TimeDifference) const;

    UFUNCTION()
    void OnCurrentObjectivesChanged_BindFunc(TArray<FObjectiveData> Data) const;

    UFUNCTION()
    void OnFinishedObjectivesChanged_BindFunc(TArray<FObjectiveData> Data) const;
};
