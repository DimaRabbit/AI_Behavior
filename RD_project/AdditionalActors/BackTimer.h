// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BackTimer.generated.h"

class UWidgetComponent;

UCLASS()
class RD_PROJECT_API ABackTimer : public AActor
{
	GENERATED_BODY()
	
public:	
	ABackTimer();

	UFUNCTION(BlueprintImplementableEvent)
    void ChangeTimerTime(const float Time);

	UFUNCTION(BlueprintImplementableEvent)
    void RedToggle();
  protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RD")
    TObjectPtr<USkeletalMeshComponent> TimerMesh{nullptr};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RD")
    TObjectPtr<UWidgetComponent> TimerWidget{nullptr};

  private:

};
