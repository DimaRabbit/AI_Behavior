// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "PaperSprite.h"
#include "GameplayEffect.h"
#include "RD_project.generated.h"

#define TRAVERSABLE_COLLISION	ECollisionChannel::ECC_GameTraceChannel1
#define INTERACTION_COLLISION	ECollisionChannel::ECC_GameTraceChannel2

UENUM(BlueprintType)
enum class EPickType : uint8
{
	None,
	TimeChipBasic,
	TimeChipRare,
	TimeChipEpic,
	TimeChipBroken,
	CasinoRoyale,
	TimerSwap,
	Dilemma,
	TimeVoucher,
	Thief,
	Parasite,
	Adrenaline,
	BoltCutter,
	Medkit,
	MedPack,
	Bag,
};

UENUM(BlueprintType)
enum class EPickRarity : uint8
{
	Base,
	Rare,
	Epic,
	Legend,
};

UENUM(BlueprintType)
enum class ELightThrowableItemType : uint8
{
	None,
	Bottle,
	Brick,
};

UENUM(BlueprintType)
enum class EHeavyItemType : uint8
{
	None,
	EnergyBattery,
};

UENUM(BlueprintType)
enum class EPickUpItemMode : uint8
{
	GeneralMode,
	AlternativeMode,
};

UENUM(BlueprintType)
enum class ENotificationType : uint8
{
	None,
	TestNotification,
	PowerStationDiscrovered,
	RedDoorOpened,
	RedDoorClosed,
	TimeGain,
	TimeRemove,
};

UENUM(BlueprintType)
enum class EObjectiveType : uint8
{
	None,
	TestObjective,
	BatteryInstalled,
};

UENUM(BlueprintType)
enum class EPlayerStatus : uint8
{
	None,
	Alive,
	Knocked,
	Dead
};

UENUM(BlueprintType)
enum class ERDAbilityInputID : uint8
{
	// 0 None
	None							UMETA(DisplayName = "None"),
	// 1 confirm ability
	Confirm							UMETA(DisplayName = "Confirm"),
	// 2 cancel ability
	Cancel							UMETA(DisplayName = "Cancel"),
	// 3 sprint ability
	AbilitySprint					UMETA(DisplayName = "AbilitySprint"),
	// 4 crouch abilitity
	AbilityCrouch					UMETA(DisplayName = "AbilityCrouch"),
	// 5 timer swap abilitity
	AbilityTimerSwap				UMETA(DisplayName = "AbilityTimerSwap"),
	// 6 dilemma abilitity
	AbilityDilemma				UMETA(DisplayName = "AbilityDilemma"),
	// 7 thief abilitity
	AbilityThief				UMETA(DisplayName = "AbilityThief"),
	// 8 parasite abilitity
	AbilityParasite				UMETA(DisplayName = "AbilityParasite"),
	// 9 timer voucher ability
	AbilityTimerVoucher				UMETA(DisplayName = "AbilityTimerVoucher"),
	// 10 casino royale ability 
	AbilityCasinoRoyale				UMETA(DisplayName = "AbilityCasinoRoyale"),
	// 11 adrenaline ability 
	AbilityAdrenaline				UMETA(DisplayName = "AbilityAdrenaline"),
	// 12 Medkit ability 
	AbilityMedkit				UMETA(DisplayName = "AbilityMedkit"),
	// 13 Medpack ability 
	AbilityMedpack				UMETA(DisplayName = "AbilityMedpack"),
	// 14 Throw ability 
	AbilityThrow				UMETA(DisplayName = "AbilityThrow"),
};

USTRUCT(BlueprintType)
struct FInstantPickUpEffectAndNotificationData
{
    GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UGameplayEffect> InstantEffect{nullptr};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    ENotificationType NotificationType = ENotificationType::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FString NotificationFirstHead{""};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FString NotificationFirstDescription{""};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FString NotificationSecondHead{""};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FString NotificationSecondDescription{""};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    int32 TimeTotal{0};
};

USTRUCT(BlueprintType)
struct FPickUpData
{
    GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    EPickType Type = EPickType::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    EPickRarity Rarity = EPickRarity::Base;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    bool bIsIllegal{false};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<UStaticMesh> PickUpMesh{ nullptr };

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FText ItemNameText = FText::FromString("None");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FText ItemDescriptionText = FText::FromString("None");

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	TObjectPtr<UPaperSprite> PickUpSprite{nullptr};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    bool bHasDifferentModes{false};

	UPROPERTY(BlueprintReadWrite)
    EPickUpItemMode ActiveMode = EPickUpItemMode::GeneralMode;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    bool bHasCrossHair{false};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    bool bIsSingleInventoryCopy{true};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    bool bIsInstant{false};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta=(EditCondition="bIsInstant"))
    TArray<FInstantPickUpEffectAndNotificationData> InstantData;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    bool bIsAlreadyUsed{false};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta=(EditCondition="bIsSingleInventoryCopy == false"))
    bool bIsStackable{false};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta=(EditCondition="bIsStackable", ClampMin="0", ClampMax="3"))
    int32 ItemsPileSize{1};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, meta=(EditCondition="bIsStackable", ClampMin="1"))
    int32 MaxPileSize{3};

};

USTRUCT(BlueprintType)
struct FInventoryUIData
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UPaperSprite> InventorySprite{nullptr};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 InventorySlot{0};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText ItemNameText = FText::FromString("None");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText ItemDescriptionText = FText::FromString("None");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    bool bHasDifferentModes{false};

	UPROPERTY(BlueprintReadOnly)
    EPickUpItemMode ActiveMode = EPickUpItemMode::GeneralMode;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    bool bHasCrossHair{false};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    bool bIsStackable{false};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    int32 ItemsPileSize{1};
};


USTRUCT(BlueprintType)
struct FHeavyItemData
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    EHeavyItemType HeavyItemType = EHeavyItemType::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UStaticMesh> PickUpMesh{ nullptr };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText HeavyItemNameText = FText::FromString("None");
};

USTRUCT(BlueprintType)
struct FLightThrowableItemData
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    ELightThrowableItemType ItemType = ELightThrowableItemType::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TObjectPtr<UStaticMesh> PickUpMesh{ nullptr };

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText LightThrowableItemNameText = FText::FromString("None");
};

USTRUCT(BlueprintType)
struct FObjectiveData
{
    GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    EObjectiveType ObjectiveType = EObjectiveType::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 ProgressValue{0};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	int32 FinalValue{0};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
    bool bIsObjectiveAchieved{false};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	FText ObjectiveText = FText::FromString("None");

	bool operator==(const FObjectiveData& Other) const
    {
        return ObjectiveType == Other.ObjectiveType &&
               ProgressValue == Other.ProgressValue &&
               FinalValue == Other.FinalValue &&
               bIsObjectiveAchieved == Other.bIsObjectiveAchieved &&
               ObjectiveText.EqualTo(Other.ObjectiveText);
    }
};

USTRUCT(BlueprintType)
struct FPlayerData
{
	GENERATED_BODY()

	template<typename T>
	void ChangeValue(T FPlayerData::* Member, T Value)
	{
		this->*Member = Value;
	}

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    EPlayerStatus Status = EPlayerStatus::Alive;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
    FString NickName = FString("None");
};