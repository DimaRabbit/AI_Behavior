// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/LocalNotificationInterface.h"
#include "RDPlayerController.generated.h"

class ABaseCharacter;
class UInventoryComponent;

DECLARE_DELEGATE_FiveParams(FOnToggleLocalNotificationSignature,  //
                            const ENotificationType Type,         //
                            const FString& FirstHeadText,         //
                            const FString& FirstDescriptionText,  //
                            const FString& SecondHeadText,        //
                            const FString& SecondDescriptionText);

DECLARE_DELEGATE_OneParam(FOnToggleLocalVisualTimeGainSignature, int32 TimeDifference);

UCLASS()
class RD_PROJECT_API ARDPlayerController : public APlayerController, public ILocalNotificationInterface
{
    GENERATED_BODY()

  public:
    /* LocalNotificationInterface */
    virtual void SendLocalNotification_Implementation(const ENotificationType Type, const FString& FirstHeadText,
                                                      const FString& FirstDescriptionText, const FString& SecondHeadText,
                                                      const FString& SecondDescriptionText) override;

    virtual void SendLocalTimeGainVisualNotification_Implementation(int32 TimeDifference) override;
    /* End of LocalNotificationInterface */

    UFUNCTION(BlueprintCallable, Server, Unreliable)
    void DropItemRequest(ABaseCharacter* Char, int32 Index);

    FMatrix GetCameraProjectionMatrix();
    void PerformCameraCut();

    FOnToggleLocalNotificationSignature OnToggleLocalNotificationDelegate;
    FOnToggleLocalVisualTimeGainSignature OnToggleLocalVisualTimeGainDelegate;

  protected:
    UFUNCTION(BlueprintImplementableEvent)
    void OnDropItemExecuted(ABaseCharacter* Char, int32 Index);

    UFUNCTION(BlueprintCallable)
    void PickUpItem(ACharacter* Char, AActor* PickUpActor, FPickUpData Data);

    UFUNCTION(Client, Unreliable)
    void Client_ToggleNotification(const ENotificationType Type, const FString& FirstHeadText, const FString& FirstDescriptionText,
                                   const FString& SecondHeadText, const FString& SecondDescriptionText);

    UFUNCTION(Client, Unreliable)
    void Client_ToggleTimeVisualNotification(int32 TimeDifference);

    private:
    void InstantPickUpLogic(ABaseCharacter* RDChar, AActor* PickUpActor, FPickUpData Data);
    bool CheckSpecificType(ABaseCharacter* RDChar, AActor* PickUpActor, FPickUpData Data);
    void AddItemToCharacterNewSlot(UInventoryComponent* Inventory, AActor* PickUpActor, FPickUpData Data);

    void BagItemFounded(ABaseCharacter* RDChar, AActor* PickUpActor);
};
