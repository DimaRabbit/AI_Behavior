// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/RDGameState.h"
#include "AdditionalActors/RedDoor.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "Net/UnrealNetwork.h"

void ARDGameState::SendGlobalNotification_Implementation(const ENotificationType Type, const FString& HeadText,
                                                         const FString& DescriptionText)
{
    if (!HasAuthority())
        return;

    Multicast_ToggleNotification(Type, HeadText, DescriptionText);
}

void ARDGameState::OpenCloseRedDoorRequest_Implementation(const bool bNeedToOpen)
{
    if (!HasAuthority())
        return;

    TArray<AActor*> RedDoorActors;
    UGameplayStatics::GetAllActorsOfClass(this, ARedDoor::StaticClass(), RedDoorActors);

    if (RedDoorActors.IsEmpty())
    {
        return;
    }

    for (auto& Actor : RedDoorActors)
    {
        if (auto RD = Cast<ARedDoor>(Actor))
        {
            RD->DoorOpenCloseRequestFromCpp(bNeedToOpen);
        }
    }
}

void ARDGameState::ChangeObjective_Implementation(EObjectiveType Type, bool RestartProgress, bool SetIsAchieved, bool IncrementProgress,
                                                  int32 SetNewProgress)
{
    if (!HasAuthority() || !ObjectiveTypesMap.Contains(Type))
        return;

    FObjectiveData* FinishedObjective =
        FinishedObjectives.FindByPredicate([Type](const FObjectiveData& Obj) { return Obj.ObjectiveType == Type; });

    if (FinishedObjective)
    {
        // sanity check
        // UE_LOGFMT(LogTemp, Warning, "Objective {0} is already finished, ignoring ChangeObjective call", *UEnum::GetValueAsString(Type));
        return;
    }

    FObjectiveData* ExistingObjective =
        CurrentObjectives.FindByPredicate([Type](const FObjectiveData& Obj) { return Obj.ObjectiveType == Type; });

    // creating new if not find
    if (!ExistingObjective)
    {
        FObjectiveData NewObjective = ObjectiveTypesMap[Type];
        NewObjective.ObjectiveType = Type;
        CurrentObjectives.Add(NewObjective);
        ExistingObjective = &CurrentObjectives.Last();
    }

    if (RestartProgress)
    {
        ExistingObjective->ProgressValue = 0;
    }

    if (SetIsAchieved)
    {
        ExistingObjective->bIsObjectiveAchieved = true;
    }

    if (IncrementProgress)
    {
        ExistingObjective->ProgressValue++;
    }

    if (SetNewProgress > 0)
    {
        ExistingObjective->ProgressValue = SetNewProgress;
    }

    // reached maximum
    if (ExistingObjective->ProgressValue >= ExistingObjective->FinalValue)
    {
        ExistingObjective->bIsObjectiveAchieved = true;

        FObjectiveData CompletedObjective = *ExistingObjective;  // safe copy

        FinishedObjectives.Add(CompletedObjective);
        CurrentObjectives.Remove(CompletedObjective);
    }

    // trigger replication
    CurrentObjectives = CurrentObjectives;
    FinishedObjectives = FinishedObjectives;

    // for listen server
    OnRep_CurrentObjectivesChanged();
    OnRep_FinishedObjectivesChanged();
}

void ARDGameState::RequestPlaySoundAtLocationOnAllClients_Implementation(FVector SoundLocation, USoundBase* Sound, USoundAttenuation* AttenuationSettings)
{
    if (!HasAuthority() || !Sound)
        return;

    Multicast_PlaySoundAtLocation(SoundLocation, Sound, AttenuationSettings);
}

void ARDGameState::RequestPlayVFXAndSoundAtLocationOnAllClients_Implementation(FVector Location, UNiagaraSystem* Niagara,
                                                                               USoundBase* Sound, USoundAttenuation* AttenuationSettings)
{
    if (!HasAuthority() || !Niagara)
        return;

    Multicast_PlayVFXAndSoundAtLocation(Location, Niagara, Sound, AttenuationSettings);
}

void ARDGameState::Multicast_ToggleNotification_Implementation(const ENotificationType Type, const FString& HeadText,
                                                               const FString& DescriptionText)
{
    OnToggleNotificationDelegate.ExecuteIfBound(Type, HeadText, DescriptionText);
}

TArray<FPlayerData> ARDGameState::GetPlayersData() const
{
    return PlayersData;
}

void ARDGameState::OnRep_PlayersDataChanged()
{
    OnPlayersDataChangedSignature.Broadcast(PlayersData);
}

void ARDGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ARDGameState, CurrentObjectives);
    DOREPLIFETIME(ARDGameState, FinishedObjectives);
    DOREPLIFETIME(ARDGameState, PlayersData);
}

void ARDGameState::Multicast_PlayVFXAndSoundAtLocation_Implementation(FVector Location, UNiagaraSystem* Niagara, USoundBase* Sound,
                                                       USoundAttenuation* AttenuationSettings)
{
    if (!GetWorld())
        return;

    if (Niagara)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), Niagara, Location);
    }

    if (Sound)
    {
        UGameplayStatics::PlaySoundAtLocation(GetWorld(), Sound, Location, 1.f, 1.f, 0.f, AttenuationSettings);
    }
}

void ARDGameState::Multicast_PlaySoundAtLocation_Implementation(FVector SoundLocation, USoundBase* Sound, USoundAttenuation* AttenuationSettings)
{
    if (!GetWorld() || !Sound)
        return;

    UGameplayStatics::PlaySoundAtLocation(GetWorld(), Sound, SoundLocation, 1.f, 1.f, 0.f, AttenuationSettings);
}

void ARDGameState::OnRep_CurrentObjectivesChanged()
{
    OnCurrentObjectivesChangedDelegate.ExecuteIfBound(CurrentObjectives);
}

void ARDGameState::OnRep_FinishedObjectivesChanged()
{
    OnFinishedObjectivesChangedDelegate.ExecuteIfBound(FinishedObjectives);
}
