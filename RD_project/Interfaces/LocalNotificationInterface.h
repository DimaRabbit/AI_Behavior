// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RD_project.h"
#include "UObject/Interface.h"
#include "LocalNotificationInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType)
class ULocalNotificationInterface : public UInterface
{
    GENERATED_BODY()
};

class RD_PROJECT_API ILocalNotificationInterface
{
    GENERATED_BODY()

  public:
    /**
     * Send a local notification to specific client. Should be called from server!
     *
     * @param Type             The type of notification (Red Door Opened, Closed etc.)
     * @param HeadText         The header text of the notification. It will be converted to uppercase in UI.
     * @param DescriptionText  The body text of the notification. It will be converted to uppercase in UI.
     */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Notifications")
    void SendLocalNotification(const ENotificationType Type, const FString& FirstHeadText, const FString& FirstDescriptionText, const FString& SecondHeadText, const FString& SecondDescriptionText);
    
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Notifications")
    void SendLocalTimeGainVisualNotification(int32 TimeDifference);
};
