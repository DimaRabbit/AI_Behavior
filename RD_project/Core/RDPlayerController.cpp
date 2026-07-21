// Fill out your copyright notice in the Description page of Project Settings.

#include "RDPlayerController.h"
#include "BaseCharacter.h"
#include "InventoryComponent.h"
#include "RDLocalPlayer.h"

void ARDPlayerController::DropItemRequest_Implementation(ABaseCharacter* Char, int32 Index)
{
    OnDropItemExecuted(Char, Index);
}

void ARDPlayerController::SendLocalNotification_Implementation(const ENotificationType Type, const FString& FirstHeadText,
                                                               const FString& FirstDescriptionText, const FString& SecondHeadText,
                                                               const FString& SecondDescriptionText)
{
    if (HasAuthority())
    {
        Client_ToggleNotification(Type, FirstHeadText, FirstDescriptionText, SecondHeadText, SecondDescriptionText);
    }
}

void ARDPlayerController::SendLocalTimeGainVisualNotification_Implementation(int32 TimeDifference)
{
    if (HasAuthority())
    {
        Client_ToggleTimeVisualNotification(TimeDifference);
    }
}

FMatrix ARDPlayerController::GetCameraProjectionMatrix()
{
    FMatrix ProjectionMatrix;

    if (GetLocalPlayer())
    {
        FSceneViewProjectionData PlayerProjectionData;

        GetLocalPlayer()->GetProjectionData(GetLocalPlayer()->ViewportClient->Viewport, PlayerProjectionData);

        ProjectionMatrix = PlayerProjectionData.ProjectionMatrix;
    }

    return ProjectionMatrix;
}

void ARDPlayerController::PerformCameraCut()
{
    if (auto* RDLocPlayer = Cast<URDLocalPlayer>(GetLocalPlayer()))
    {
        RDLocPlayer->PerformCameraCut();
    }
}

void ARDPlayerController::PickUpItem(ACharacter* Char, AActor* PickUpActor, FPickUpData Data)
{
    if (!Char || !PickUpActor || !HasAuthority())
        return;

    ABaseCharacter* RDChar = Cast<ABaseCharacter>(Char);
    if (!RDChar)
        return;

    UInventoryComponent* Inventory = RDChar->GetInventoryComponent();
    if (!Inventory)
        return;

    /* first - check heavy item, if we already carrying it don't do anything */
    if (Inventory->IsCharacterCarryingHeavyItem())
        return;

    /* second - check specific type with unique logic, such as BagItem */
    if (CheckSpecificType(RDChar, PickUpActor, Data))
        return;

    /* third - check if it's instant pickup and we don't need to add it to inventory */
    if (Data.bIsInstant)
    {
        InstantPickUpLogic(RDChar, PickUpActor, Data);
        return;
    }

    int32 Index = -1;

    /* fourth - check is this item is single copy (only one per inventory). Also it's 100% is not stackable */
    if (Data.bIsSingleInventoryCopy)
    {
        if (Inventory->IsSpecificTypeAlreadyInInventory(Data.Type, Index))
            return;

        AddItemToCharacterNewSlot(Inventory, PickUpActor, Data);
        return;
    }

    /* fifth - if it's stackable item - so we will increment it's pile size in inventory */
    if (Data.bIsStackable)
    {
        int32 Remaining = Data.ItemsPileSize;

        // slot by slot increment
        while (Remaining > 0)
        {
            int32 SlotIndex = Inventory->FindSlotWithFreeSpaceByType(Data.Type, Data.MaxPileSize);
            if (SlotIndex == -1)
                break;

            int32 CurrentSize = Inventory->GetItemPileSize(SlotIndex);
            int32 SpaceLeft = Data.MaxPileSize - CurrentSize;
            int32 ToAdd = FMath::Min(Remaining, SpaceLeft);

            Inventory->ChangePileSize(SlotIndex, ToAdd);
            Remaining -= ToAdd;
        }

        if (Remaining == 0)
        {
            PickUpActor->Destroy();
            return;
        }
        else
        {
            FPickUpData RemainderData = Data;
            RemainderData.ItemsPileSize = Remaining;
            AddItemToCharacterNewSlot(Inventory, PickUpActor, RemainderData);
            return;
        }
    }

    AddItemToCharacterNewSlot(Inventory, PickUpActor, Data);
}

void ARDPlayerController::InstantPickUpLogic(ABaseCharacter* RDChar, AActor* PickUpActor, FPickUpData Data)
{
    if (Data.InstantData.IsEmpty())
        return;

    const int32 RandomIndex = FMath::RandRange(0, Data.InstantData.Num() - 1);
    auto RandomData = Data.InstantData[RandomIndex];

    auto ASC = RDChar->GetAbilitySystemComponent();
    if (!ASC)
        return;

    FGameplayEffectContextHandle ContextHandle;
    UGameplayEffect* EffectCDO = RandomData.InstantEffect->GetDefaultObject<UGameplayEffect>();
    if (!EffectCDO)
        return;

    ASC->ApplyGameplayEffectToSelf(EffectCDO, 0.f, ContextHandle);

    SendLocalNotification_Implementation(         //
        RandomData.NotificationType,              //
        RandomData.NotificationFirstHead,         //
        RandomData.NotificationFirstDescription,  //
        RandomData.NotificationSecondHead,        //
        RandomData.NotificationSecondDescription);

    SendLocalTimeGainVisualNotification_Implementation(RandomData.TimeTotal);

    PickUpActor->Destroy();
}

bool ARDPlayerController::CheckSpecificType(ABaseCharacter* RDChar, AActor* PickUpActor, FPickUpData Data)
{
    switch (Data.Type)
    {
        case EPickType::Bag:
        {
            BagItemFounded(RDChar, PickUpActor);
            return true;
        }
        default: break;
    }

    return false;
}

void ARDPlayerController::AddItemToCharacterNewSlot(UInventoryComponent* Inventory, AActor* PickUpActor, FPickUpData Data)
{
    int32 Slot{-1};
    if (!Inventory->GetInventoryFreeSlot(Slot))
        return;

    Inventory->SetNewInventoryItem(Slot, Data);
    PickUpActor->Destroy();
}

void ARDPlayerController::BagItemFounded(ABaseCharacter* RDChar, AActor* PickUpActor)
{
    UAbilitySystemComponent* ASC = RDChar->GetAbilitySystemComponent();
    if (!ASC)
        return;

    UInventoryComponent* Inventory = RDChar->GetInventoryComponent();
    if (!Inventory)
        return;

    FGameplayTag Tag = FGameplayTag::RequestGameplayTag(FName("Inventory.AdditionalSlot"));
    if (ASC->HasMatchingGameplayTag(Tag))
        return;

    ASC->AddLooseGameplayTag(Tag);

    Inventory->IncreaseSlots();

    PickUpActor->Destroy();
}

void ARDPlayerController::Client_ToggleTimeVisualNotification_Implementation(int32 TimeDifference)
{
    OnToggleLocalVisualTimeGainDelegate.ExecuteIfBound(TimeDifference);
}

void ARDPlayerController::Client_ToggleNotification_Implementation(const ENotificationType Type, const FString& FirstHeadText,
                                                                   const FString& FirstDescriptionText, const FString& SecondHeadText,
                                                                   const FString& SecondDescriptionText)
{
    OnToggleLocalNotificationDelegate.ExecuteIfBound(Type, FirstHeadText, FirstDescriptionText, SecondHeadText, SecondDescriptionText);
}
