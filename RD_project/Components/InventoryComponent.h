// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RD_project.h"
#include "BaseCharacter.h"
#include "InventoryComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class RD_PROJECT_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	UInventoryComponent();

	/* heavy item */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetNewHeavyItem(const FHeavyItemData& Data);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
    void ClearHeavyItem();

	UFUNCTION(BlueprintCallable, Category = "Inventory") 
	bool IsCharacterCarryingHeavyItem() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory") 
	FHeavyItemData GetCarryingHeavyItemData() const;

    /* end of heavy item*/

	/* light throwable item */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetNewLightThrowableItem(const FLightThrowableItemData& Data);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
    void ClearLightThrowableItem();

	UFUNCTION(BlueprintCallable, Category = "Inventory") 
	bool IsCharacterCarryingLightThrowableItem() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory") 
	FLightThrowableItemData GetCarryingLightThrowableItemData() const;
    /* end of light throwable item*/

	/* inventory slots*/
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool GetInventoryFreeSlot(int32& FreeSlot);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 FindSlotWithFreeSpaceByType(EPickType Type, int32 MaxPileSize) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 GetActiveInventorySlot() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
    void ClearInventorySlotByIndex(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
    bool IsSpecificTypeAlreadyInInventory(EPickType Type, int32& OutIndex) const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
    void ChangePileSize(int32 Index, int32 Value);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	void SetActiveInventorySlot(int32 NewIndex);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 SetNewInventoryItem(int32 Index, FPickUpData& Data);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FPickUpData& GetInventoryDataByIndex(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Inventory") 
	void SetIsUsed(EPickType Type);

	UFUNCTION(BlueprintCallable, Category = "Inventory")
    int32 GetItemPileSize(int32 Index) const;

	void ChangeIndexByScrolling(float Value);

	void IncreaseSlots();
	/* end of inventory slots*/
protected:
	virtual void BeginPlay() override;

	UPROPERTY()
    TWeakObjectPtr<ABaseCharacter> OwnerChar;

	UPROPERTY(EditDefaultsOnly, Category="RedDoor")
    FName HeavyItemSocket = FName("NAME_None");

	UPROPERTY(EditDefaultsOnly, Category="RedDoor")
    FName ActiveItemSocket = FName("NAME_None");

	UPROPERTY(EditDefaultsOnly, Category="RedDoor")
    FName LightThrowableItemSocket = FName("NAME_None");

	UPROPERTY(EditDefaultsOnly, Category="RedDoor")
    TObjectPtr<USoundBase> BagSound{nullptr};
	UPROPERTY(EditDefaultsOnly, Category="RedDoor")
    TObjectPtr<USoundAttenuation> BagSoundAttenuation{nullptr};

private:
	UPROPERTY(meta=(HideInDetailPanel))
    TObjectPtr<UStaticMeshComponent> HeavyItemComp;

	UPROPERTY(meta=(HideInDetailPanel))
    TObjectPtr<UStaticMeshComponent> LightThrowableItemComp;

	UPROPERTY(meta=(HideInDetailPanel))
    TObjectPtr<UStaticMeshComponent> ActiveInventoryItemComp;

	/* heavy item */
	UPROPERTY(Replicated)
	bool bIsCarryingHeavyItem{false};

	UPROPERTY(ReplicatedUsing = OnRep_HeavyItemData)
    FHeavyItemData HeavyItemData;

	UFUNCTION()
    void OnRep_HeavyItemData();
	/* end of heavy item*/

	/* light throwable item */
	UPROPERTY(Replicated)
	bool bIsCarryingLightThrowableItem{false};

	UPROPERTY(ReplicatedUsing = OnRep_LightThrowableItemData)
    FLightThrowableItemData LightThrowableItemData;

	UFUNCTION()
    void OnRep_LightThrowableItemData();
	/* end of light throwable item*/

	/* inventory slots */
	UPROPERTY(ReplicatedUsing = OnRep_InventoryData)
	TArray<FPickUpData> Inventory{};

	UPROPERTY(ReplicatedUsing = OnRep_ActiveIndexChanged)
	int32 InventoryActiveIndex{0};

	UFUNCTION()
    void OnRep_InventoryData();
	UFUNCTION()
    void OnRep_ActiveIndexChanged();

	void CheckActiveOrThrowableItemVisibility();
    /* end of inventory slots */

	void InitInventory();
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
};
