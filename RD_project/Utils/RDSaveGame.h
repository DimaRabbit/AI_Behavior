// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "RDSaveGame.generated.h"

UCLASS()
class RD_PROJECT_API URDSaveGame : public USaveGame
{
    GENERATED_BODY()

  public:
    URDSaveGame();

    UPROPERTY(VisibleAnywhere, Category = "Basic")
    FString SaveSlotPlayer;

    UPROPERTY(VisibleAnywhere, Category = "Player")
    FString PlayerNickName;
};
