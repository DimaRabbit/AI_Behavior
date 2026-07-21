// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "RD_project.h"
#include "UObject/Interface.h"
#include "NotificationObjectiveInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI, BlueprintType)
class UNotificationObjectiveInterface : public UInterface
{
    GENERATED_BODY()
};

class RD_PROJECT_API INotificationObjectiveInterface
{
    GENERATED_BODY()

  public:
     /**
     * Send a global notification to all connected clients. Should be called from server!
     *
     * @param Type             The type of notification (Red Door Opened, Closed etc.)
     * @param HeadText         The header text of the notification. It will be converted to uppercase in UI.
     * @param DescriptionText  The body text of the notification. It will be converted to uppercase in UI.
     */
    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Notifications")
    void SendGlobalNotification(const ENotificationType Type, const FString& HeadText, const FString& DescriptionText);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Notifications")
    void OpenCloseRedDoorRequest(const bool bNeedToOpen);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Notifications")
    void ChangeObjective(               //
        EObjectiveType Type,            //
        bool RestartProgress = false,   //
        bool SetIsAchieved = false,     //
        bool IncrementProgress = true,  //
        int32 SetNewProgress = 0);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Notifications")
    void RequestPlaySoundAtLocationOnAllClients(FVector SoundLocation, USoundBase* Sound, USoundAttenuation* AttenuationSettings);

    UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Notifications")
    void RequestPlayVFXAndSoundAtLocationOnAllClients(FVector Location, UNiagaraSystem* Niagara, USoundBase* Sound, USoundAttenuation* AttenuationSettings);
};
