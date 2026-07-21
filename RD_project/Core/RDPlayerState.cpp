// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/RDPlayerState.h"
#include "BaseCharacter.h"
#include "Core/RDGameState.h"
#include "GAS/RDAbilitySystemComponent.h"
#include "GAS/RDAttributeSet.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "RDGameInstance.h"

ARDPlayerState::ARDPlayerState()
{
    // If the NetUpdateFrequency is too low, there will be a delay on Ability activation / Effect application on the client.
    SetNetUpdateFrequency(100.0f);

    // Create the Ability System Component sub-object.
    AbilitySystemComponent = CreateDefaultSubobject<URDAbilitySystemComponent>(FName("Ability System Component"));
    check(AbilitySystemComponent);

    // Explicitly set the Ability System Component to replicate.
    AbilitySystemComponent->SetIsReplicated(true);

    // Sets the Ability System Component to use Full replication mode. This will replicate Gameplay Effects to everyone.
    AbilitySystemComponent->ReplicationMode = EGameplayEffectReplicationMode::Full;

    // Create the Health Attribute Set sub-object.
    RDAttributes = CreateDefaultSubobject<URDAttributeSet>(FName("RD Attributes"));
    check(RDAttributes);
}

FString ARDPlayerState::GetPlayerNickname_Implementation() const
{
    return PlayerNickName;
}

UAbilitySystemComponent* ARDPlayerState::GetAbilitySystemComponent() const
{
    return AbilitySystemComponent;
}

void ARDPlayerState::Server_RegisterLocalNickName_Implementation(const FString& NewNickName)
{
    PlayerNickName = NewNickName;

    if (auto RDGS = Cast<ARDGameState>(UGameplayStatics::GetGameState(this)))
    {
        RDGS->CurrentPlayerDataChanged(PlayerNickName, &FPlayerData::NickName, PlayerNickName);
    }

    // for listen server
    if (HasAuthority())
    {
        OnRep_PlayerNickName();
    }
}

const FString& ARDPlayerState::GetPlayerNickName() const
{
    return PlayerNickName;
}

void ARDPlayerState::BeginPlay()
{
    Super::BeginPlay();

    if (!IsLocalPlayerController() || !GetWorld())
        return;

    if (const auto RDGI = Cast<URDGameInstance>(UGameplayStatics::GetGameInstance(GetWorld())))
    {
        Server_RegisterLocalNickName(RDGI->GetNickName());
    }
}

void ARDPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ARDPlayerState, PlayerNickName);
}

void ARDPlayerState::OnRep_PlayerNickName()
{
    if (!GetPawn() || !GetPawn()->IsA<ABaseCharacter>())
    {
        // wait until character spawned
        FTimerHandle TimerHandle;
        GetWorldTimerManager().SetTimer(TimerHandle, [this]() { OnRep_PlayerNickName(); }, 0.5f, false);
    }
    else
    {
        auto Char = Cast<ABaseCharacter>(GetPawn());
        if (Char)
        {
            Char->SetNickName(PlayerNickName);
        }
    }
}

bool ARDPlayerState::IsLocalPlayerController() const
{
    if (APlayerController* PC = GetPlayerController())
    {
        return PC->IsLocalPlayerController();
    }
    return false;
}