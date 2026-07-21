// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "Interfaces/NotificationObjectiveInterface.h"
#include "RDGameState.generated.h"

class UNiagaraSystem;

DECLARE_DELEGATE_ThreeParams(FOnToggleNotificationSignature, const ENotificationType Type, const FString& HeadText,
                             const FString& DescriptionText);
DECLARE_DELEGATE_OneParam(FOnObjectivesChangedSignature, TArray<FObjectiveData> ObjectiveData);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayersDataChangedSignature, const TArray<FPlayerData>&, PlayersData);

UCLASS()
class RD_PROJECT_API ARDGameState : public AGameStateBase, public INotificationObjectiveInterface
{
    GENERATED_BODY()

  public:
    /*  INotificationObjectiveInterface   */
    virtual void SendGlobalNotification_Implementation(const ENotificationType Type, const FString& HeadText,
                                                       const FString& DescriptionText) override;
    virtual void OpenCloseRedDoorRequest_Implementation(const bool bNeedToOpen) override;
    virtual void ChangeObjective_Implementation(  //
        EObjectiveType Type,                      //
        bool RestartProgress = false,             //
        bool SetIsAchieved = false,               //
        bool IncrementProgress = true,            //
        int32 SetNewProgress = 0) override;

    virtual void RequestPlaySoundAtLocationOnAllClients_Implementation(FVector SoundLocation, USoundBase* Sound, USoundAttenuation* AttenuationSettings) override;
    virtual void RequestPlayVFXAndSoundAtLocationOnAllClients_Implementation(FVector Location, UNiagaraSystem* Niagara, USoundBase* Sound, USoundAttenuation* AttenuationSettings) override;
    /*  END INotificationObjectiveInterface   */

    UFUNCTION(BlueprintCallable, BlueprintImplementableEvent)
    void MatchStarted();

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ObjectivesAndNotifications")
    TMap<EObjectiveType, FObjectiveData> ObjectiveTypesMap{};

    FOnToggleNotificationSignature OnToggleNotificationDelegate;
    FOnObjectivesChangedSignature OnCurrentObjectivesChangedDelegate;
    FOnObjectivesChangedSignature OnFinishedObjectivesChangedDelegate;
    UPROPERTY(BlueprintAssignable)
    FOnPlayersDataChangedSignature OnPlayersDataChangedSignature;

    UFUNCTION(BlueprintCallable, BlueprintPure)
    TArray<FPlayerData> GetPlayersData() const;

    template <typename T> 
    void CurrentPlayerDataChanged(const FString& NickName, T FPlayerData::* MemberPtr, const T& NewValue)
    {
        if (int32* IndexPtr = PlayerIndexMap.Find(NickName))
        {
            FPlayerData& ExistingData = PlayersData[*IndexPtr];
            ExistingData.ChangeValue(MemberPtr, NewValue);
        }
        else
        {
            FPlayerData NewData;
            NewData.ChangeValue(MemberPtr, NewValue);

            int32 NewIndex = PlayersData.Add(NewData);
            PlayerIndexMap.Add(NickName, NewIndex);
        }

        OnRep_PlayersDataChanged();
    }

  protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadWrite, ReplicatedUsing = OnRep_PlayersDataChanged)
    TArray<FPlayerData> PlayersData;

    UFUNCTION(BlueprintCallable)
    void OnRep_PlayersDataChanged();

  private:
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION(NetMulticast, Unreliable)
    void Multicast_ToggleNotification(const ENotificationType Type, const FString& HeadText, const FString& DescriptionText);

    UFUNCTION(NetMulticast, Unreliable)
    void Multicast_PlaySoundAtLocation(FVector SoundLocation, USoundBase* Sound, USoundAttenuation* AttenuationSettings);

    UFUNCTION(NetMulticast, Unreliable)
    void Multicast_PlayVFXAndSoundAtLocation(FVector Location,UNiagaraSystem* Niagara, USoundBase* Sound, USoundAttenuation* AttenuationSettings);

    UPROPERTY(ReplicatedUsing = OnRep_CurrentObjectivesChanged)
    TArray<FObjectiveData> CurrentObjectives{};

    UPROPERTY(ReplicatedUsing = OnRep_FinishedObjectivesChanged)
    TArray<FObjectiveData> FinishedObjectives{};

    UFUNCTION()
    void OnRep_CurrentObjectivesChanged();

    UFUNCTION()
    void OnRep_FinishedObjectivesChanged();

    UPROPERTY()
    TMap<FString, int32> PlayerIndexMap;
};
