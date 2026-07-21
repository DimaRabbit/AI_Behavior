// Fill out your copyright notice in the Description page of Project Settings.

#include "InventoryComponent.h"
#include "Interfaces/NotificationObjectiveInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "RDGameState.h"

UInventoryComponent::UInventoryComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    SetIsReplicatedByDefault(true);

    HeavyItemComp = CreateDefaultSubobject<UStaticMeshComponent>("HeavyItem");
    HeavyItemComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    HeavyItemComp->SetVisibility(false);
    HeavyItemComp->SetCastShadow(false);

    LightThrowableItemComp = CreateDefaultSubobject<UStaticMeshComponent>("LightThrowableItem");
    LightThrowableItemComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    LightThrowableItemComp->SetVisibility(false);
    LightThrowableItemComp->SetCastShadow(false);

    ActiveInventoryItemComp = CreateDefaultSubobject<UStaticMeshComponent>("ActiveItem");
    ActiveInventoryItemComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ActiveInventoryItemComp->SetVisibility(false);
    ActiveInventoryItemComp->SetCastShadow(false);
}

void UInventoryComponent::BeginPlay()
{
    if (GetOwner())
    {
        OwnerChar = Cast<ABaseCharacter>(GetOwner());
    }

    Super::BeginPlay();

    if (!OwnerChar.IsValid())
        return;

    FAttachmentTransformRules Rules(EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, false);
    HeavyItemComp->AttachToComponent(OwnerChar->GetMesh(), Rules, HeavyItemSocket);
    ActiveInventoryItemComp->AttachToComponent(OwnerChar->GetMesh(), Rules, ActiveItemSocket);
    LightThrowableItemComp->AttachToComponent(OwnerChar->GetMesh(), Rules, LightThrowableItemSocket);

    InitInventory();
}

void UInventoryComponent::InitInventory()
{
    Inventory.SetNum(4);
}

int32 UInventoryComponent::GetActiveInventorySlot() const
{
    return InventoryActiveIndex;
}

void UInventoryComponent::ClearInventorySlotByIndex(int32 Index)
{
    if (!OwnerChar.IsValid() || !OwnerChar->HasAuthority())
        return;

    if (Inventory.IsValidIndex(Index))
    {
        Inventory[Index] = FPickUpData();
        OnRep_InventoryData();
    }
}

bool UInventoryComponent::IsSpecificTypeAlreadyInInventory(EPickType Type, int32& OutIndex) const
{
    // return Inventory.ContainsByPredicate([Type](const FPickUpData& Data) { return Type == Data.Type; });

    for (int32 i = 0; i < Inventory.Num(); ++i)
    {
        if (Inventory[i].Type == Type)
        {
            OutIndex = i;
            return true;
        }
    }
    OutIndex = -1;
    return false;
}

void UInventoryComponent::ChangePileSize(int32 Index, int32 Value)
{
    if (Index < Inventory.Num() && Index >= 0)
    {
        Inventory[Index].ItemsPileSize += Value;

        // used all
        if (Inventory[Index].ItemsPileSize <= 0)
        {
            ClearInventorySlotByIndex(Index);
        }

        OnRep_InventoryData();
    }
}

// server
void UInventoryComponent::SetActiveInventorySlot(int32 NewIndex)
{
    if (!Inventory.IsValidIndex(NewIndex))
        return;

    InventoryActiveIndex = NewIndex;

    // for listen server
    if (OwnerChar.IsValid() && OwnerChar->IsLocallyControlled())
    {
        OnRep_ActiveIndexChanged();
    }
}

int32 UInventoryComponent::SetNewInventoryItem(int32 Index, FPickUpData& Data)
{
    if (!OwnerChar.IsValid() || !OwnerChar->HasAuthority())
        return 0;

    int32 AddedAmount = Data.ItemsPileSize;

    // is slot exists and stackable
    if (Inventory.IsValidIndex(Index) && Inventory[Index].Type == Data.Type && Inventory[Index].bIsStackable)
    {
        int32 SpaceLeft = Data.MaxPileSize - Inventory[Index].ItemsPileSize;
        int32 ToAdd = FMath::Min(Data.ItemsPileSize, SpaceLeft);

        Inventory[Index].ItemsPileSize += ToAdd;
        AddedAmount = ToAdd;
    }
    else
    {
        Inventory[Index] = Data;
    }

    OnRep_InventoryData();
    return AddedAmount;
}

FPickUpData& UInventoryComponent::GetInventoryDataByIndex(int32 Index)
{
    check(Inventory.IsValidIndex(Index));
    return Inventory[Index];
}

void UInventoryComponent::SetIsUsed(EPickType Type)
{
    // works for now but if we had multiple items that should be already used
    auto Data = Inventory.FindByPredicate([Type](const FPickUpData& Data) { return Data.Type == Type; });

    if (Data)
    {
        Data->bIsAlreadyUsed = true;
    }
}

int32 UInventoryComponent::GetItemPileSize(int32 Index) const
{
    if (Index < Inventory.Num() && Index >= 0)
    {
        return Inventory[Index].ItemsPileSize;
    }

    return -1;
}

// server
void UInventoryComponent::ChangeIndexByScrolling(float Value)
{
    int32 NewSlot = GetActiveInventorySlot();

    if (Value > 0)
    {
        NewSlot = (NewSlot >= Inventory.Num() - 1) ? 0 : NewSlot + 1;
    }
    else if (Value < 0)
    {
        NewSlot = (NewSlot <= 0) ? Inventory.Num() - 1 : NewSlot - 1;
    }

    SetActiveInventorySlot(NewSlot);
}

// from server
void UInventoryComponent::IncreaseSlots()
{
    if (!OwnerChar.IsValid() || !OwnerChar->HasAuthority())
        return;

    // bag sound
    if (AGameStateBase* GS = Cast<ARDGameState>(UGameplayStatics::GetGameState(this)))
    {
        if (BagSound && BagSoundAttenuation)
        {
            INotificationObjectiveInterface::Execute_RequestPlaySoundAtLocationOnAllClients(GS, OwnerChar->GetActorLocation(), BagSound,
                                                                                            BagSoundAttenuation);
        }
    }

    FPickUpData AdditionalSlot;
    Inventory.Add(AdditionalSlot);
    OnRep_InventoryData();
}

void UInventoryComponent::SetNewHeavyItem(const FHeavyItemData& Data)
{
    if (!OwnerChar.IsValid())
        return;

    if (!OwnerChar->HasAuthority())
        return;

    if (Data.PickUpMesh)
    {
        bIsCarryingHeavyItem = true;
        HeavyItemData = Data;
        OnRep_HeavyItemData();
    }
    else
    {
        ClearHeavyItem();
        return;
    }
}

void UInventoryComponent::ClearHeavyItem()
{
    if (!OwnerChar.IsValid())
        return;

    if (!OwnerChar->HasAuthority())
        return;

    bIsCarryingHeavyItem = false;
    HeavyItemData.HeavyItemNameText = FText::FromString("None");
    HeavyItemData.PickUpMesh = nullptr;
    HeavyItemData.HeavyItemType = EHeavyItemType::None;

    if (auto RDAbilitySystemComponent = OwnerChar->GetAbilitySystemComponent())
    {
        FGameplayTagContainer TagsToRemove;
        TagsToRemove.AddTag(FGameplayTag::RequestGameplayTag(FName("Ability.Character.CarryingHeavyItem")));
        RDAbilitySystemComponent->RemoveActiveEffectsWithTags(TagsToRemove);
    }

    OnRep_HeavyItemData();
}

bool UInventoryComponent::IsCharacterCarryingHeavyItem() const
{
    return bIsCarryingHeavyItem;
}

FHeavyItemData UInventoryComponent::GetCarryingHeavyItemData() const
{
    return HeavyItemData;
}

void UInventoryComponent::SetNewLightThrowableItem(const FLightThrowableItemData& Data)
{
    if (!OwnerChar.IsValid() || !OwnerChar->HasAuthority())
        return;

    if (Data.PickUpMesh)
    {
        bIsCarryingLightThrowableItem = true;
        LightThrowableItemData = Data;
        OnRep_LightThrowableItemData();
    }
    else
    {
        ClearLightThrowableItem();
    }
}

void UInventoryComponent::ClearLightThrowableItem()
{
    if (!OwnerChar.IsValid() || !OwnerChar->HasAuthority())
        return;

    bIsCarryingLightThrowableItem = false;
    LightThrowableItemData.LightThrowableItemNameText = FText::FromString("None");
    LightThrowableItemData.PickUpMesh = nullptr;
    LightThrowableItemData.ItemType = ELightThrowableItemType::None;

    OnRep_LightThrowableItemData();
}

bool UInventoryComponent::IsCharacterCarryingLightThrowableItem() const
{
    return bIsCarryingLightThrowableItem;
}

FLightThrowableItemData UInventoryComponent::GetCarryingLightThrowableItemData() const
{
    return LightThrowableItemData;
}

bool UInventoryComponent::GetInventoryFreeSlot(int32& FreeSlot)
{
    for (int i = 0; i < Inventory.Num(); ++i)
    {
        if (Inventory[i].Type == EPickType::None)
        {
            FreeSlot = i;
            return true;
        }
    }

    return false;
}

int32 UInventoryComponent::FindSlotWithFreeSpaceByType(EPickType Type, int32 MaxPileSize) const
{
    for (int32 i = 0; i < Inventory.Num(); ++i)
    {
        if (Inventory[i].Type == Type && Inventory[i].bIsStackable && Inventory[i].ItemsPileSize < MaxPileSize)
        {
            return i;
        }
    }

    return -1;
}

void UInventoryComponent::OnRep_HeavyItemData()
{
    if (!OwnerChar.IsValid())
        return;

    if (HeavyItemData.PickUpMesh)
    {
        HeavyItemComp->SetStaticMesh(HeavyItemData.PickUpMesh);
        HeavyItemComp->SetVisibility(true);
        HeavyItemComp->SetCastShadow(true);
    }
    else
    {
        HeavyItemComp->SetStaticMesh(nullptr);
        HeavyItemComp->SetVisibility(false);
        HeavyItemComp->SetCastShadow(false);
    }

    CheckActiveOrThrowableItemVisibility();

    if (OwnerChar->IsLocallyControlled())
    {
        OwnerChar->OnHeavyItemChangeDelegate.ExecuteIfBound(HeavyItemData.HeavyItemNameText, static_cast<bool>(HeavyItemData.PickUpMesh));
        OwnerChar->FlushOnInteractActorCauseInventoryChanged();
    }
}

void UInventoryComponent::OnRep_LightThrowableItemData()
{
    if (!OwnerChar.IsValid())
        return;

    if (LightThrowableItemData.PickUpMesh)
    {
        LightThrowableItemComp->SetStaticMesh(LightThrowableItemData.PickUpMesh);
        LightThrowableItemComp->SetVisibility(true);
        LightThrowableItemComp->SetCastShadow(true);
    }
    else
    {
        LightThrowableItemComp->SetStaticMesh(nullptr);
        LightThrowableItemComp->SetVisibility(false);
        LightThrowableItemComp->SetCastShadow(false);
    }

    CheckActiveOrThrowableItemVisibility();

    if (OwnerChar->IsLocallyControlled())
    {
        OwnerChar->OnLightItemChangeDelegate.ExecuteIfBound(LightThrowableItemData.LightThrowableItemNameText,
                                                            static_cast<bool>(LightThrowableItemData.PickUpMesh));
        OwnerChar->FlushOnInteractActorCauseInventoryChanged();
    }
}

void UInventoryComponent::OnRep_InventoryData()
{
    if (!OwnerChar.IsValid())
        return;

    OwnerChar->InventoryChanged(Inventory);
    CheckActiveOrThrowableItemVisibility();

    if (OwnerChar->IsLocallyControlled())
    {
        OwnerChar->FlushOnInteractActorCauseInventoryChanged();
    }
}

void UInventoryComponent::OnRep_ActiveIndexChanged()
{
    if (!OwnerChar.IsValid())
        return;

    OwnerChar->OnInventoryActiveSlotChangedDelegate.ExecuteIfBound(InventoryActiveIndex);
    CheckActiveOrThrowableItemVisibility();

    if (OwnerChar->IsLocallyControlled())
    {
        OwnerChar->FlushOnInteractActorCauseInventoryChanged();
    }
}

void UInventoryComponent::CheckActiveOrThrowableItemVisibility()
{
    if (!OwnerChar.IsValid())
        return;

    if (IsCharacterCarryingHeavyItem()                        //
        || IsCharacterCarryingLightThrowableItem()            //
        || !Inventory.IsValidIndex(GetActiveInventorySlot())  //
        || !Inventory[GetActiveInventorySlot()].PickUpMesh)
    {
        ActiveInventoryItemComp->SetStaticMesh(nullptr);
        ActiveInventoryItemComp->SetVisibility(false);
        ActiveInventoryItemComp->SetCastShadow(false);
    }
    else if (Inventory[GetActiveInventorySlot()].PickUpMesh)
    {
        ActiveInventoryItemComp->SetStaticMesh(Inventory[GetActiveInventorySlot()].PickUpMesh);
        ActiveInventoryItemComp->SetVisibility(true);
        ActiveInventoryItemComp->SetCastShadow(true);
    }
}

void UInventoryComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(UInventoryComponent, HeavyItemData);
    DOREPLIFETIME(UInventoryComponent, bIsCarryingHeavyItem);
    DOREPLIFETIME(UInventoryComponent, LightThrowableItemData);
    DOREPLIFETIME(UInventoryComponent, bIsCarryingLightThrowableItem);
    DOREPLIFETIME(UInventoryComponent, Inventory);
    DOREPLIFETIME(UInventoryComponent, InventoryActiveIndex);
}
