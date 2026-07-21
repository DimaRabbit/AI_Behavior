// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "AbilitySystemInterface.h"
#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/PlayerDataInterface.h"
#include "RDPlayerState.generated.h"

class URDAbilitySystemComponent;
class URDAttributeSet;

UCLASS(Blueprintable)
class RD_PROJECT_API ARDPlayerState : public APlayerState, public IAbilitySystemInterface, public IPlayerDataInterface
{
    GENERATED_BODY()

  public:
    ARDPlayerState();

    /* PlayerDataInterface */
    virtual FString GetPlayerNickname_Implementation() const override;
    /* End of PlayerDataInterface */

    UAbilitySystemComponent* GetAbilitySystemComponent() const override;

    UPROPERTY(BlueprintReadOnly, VisibleAnywhere, Category = "Ability System")
    URDAbilitySystemComponent* AbilitySystemComponent;

    UPROPERTY(BlueprintReadOnly, Category = "Ability System")
    URDAttributeSet* RDAttributes;

    UFUNCTION(BlueprintCallable, BlueprintPure)
    const FString& GetPlayerNickName() const;

  protected:
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    UFUNCTION(Server, Reliable)
    void Server_RegisterLocalNickName(const FString& NewNickName);

  private:
    UPROPERTY(ReplicatedUsing = OnRep_PlayerNickName)
    FString PlayerNickName{""};

    UFUNCTION()
    void OnRep_PlayerNickName();

    bool IsLocalPlayerController() const;
};
