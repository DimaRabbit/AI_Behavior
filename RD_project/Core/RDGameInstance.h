// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "RDGameInstance.generated.h"

UCLASS()
class RD_PROJECT_API URDGameInstance : public UGameInstance
{
    GENERATED_BODY()

  public:
    URDGameInstance();

    virtual void Init() override;

    IOnlineSessionPtr OnlineSessionPtr;

    FDelegateHandle CreateSessionCompleteHandle;

    UFUNCTION(BlueprintCallable)
    void CreateSession();

    UFUNCTION(BlueprintCallable)
    void FindSession();

    FOnCreateSessionCompleteDelegate OnCreateSessionCompleteDelegate;

    void OnSessionCreated(FName InSessionName, bool InWasCreated);

    void OnSessionFound(bool InWasFound);

    void OnJoinSession(const FName SessionName, EOnJoinSessionCompleteResult::Type ResultType);

    FOnFindSessionsCompleteDelegate OnFindSessionsCompleteDelegate;

    FOnJoinSessionCompleteDelegate OnJoinSessionCompleteDelegate;

    TSharedPtr<FOnlineSessionSearch> SessionSearch;

    /* player data */
    UFUNCTION(BlueprintCallable)
    void LoadPlayerData();

    UFUNCTION(BlueprintCallable)
    void SavePlayerData();

    UFUNCTION(BlueprintCallable, Category = "PlayerData")
    FString GetNickName() const
    {
        return NickName;
    }
    UFUNCTION(BlueprintCallable, Category = "PlayerData")
    void SetNickName(FString NewickName)
    {
        NickName = NewickName;
    }

    /* end player data */
  private:
    UPROPERTY()
    FString NickName{""};
};
