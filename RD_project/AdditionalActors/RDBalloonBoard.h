// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GAS/RDAttributeSet.h"
#include "RDBalloonBoard.generated.h"

class USplineComponent;
class UStaticMeshComponent;
class USceneComponent;

UCLASS()
class RD_PROJECT_API ARDBalloonBoard : public AActor
{
    GENERATED_BODY()

  public:
    ARDBalloonBoard();

    virtual void Tick(float DeltaTime) override;

    UFUNCTION(BlueprintCallable)
    bool GetSynchronizedWithTime() const;
    UFUNCTION(BlueprintCallable)
    void SetSynchronizedWithTime(bool NewSynch);

    void SubscribeOnTimeChanged(TWeakObjectPtr<class URDAttributeSet> RDAS);
  protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    TObjectPtr<USceneComponent> RootSceneComponent{nullptr};

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RD")
    TObjectPtr<UStaticMeshComponent> BaloonMesh{nullptr};

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "RD")
    TObjectPtr<USplineComponent> CircleSpline{nullptr};

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Meta = (ExposeOnSpawn = true), Category = "RD")
    float CircleRadius{500.f};

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Meta = (ExposeOnSpawn = true), Category = "RD")
    float Speed{100.f};

    UFUNCTION(BlueprintCallable)
    void GenerateCircleSpline();

    UFUNCTION(BlueprintNativeEvent)
    void PlayersTimeChanged(float NewCurrentTime);
  private:
    bool bLocallySynchronizedWithTime{false};
    UPROPERTY()
	TWeakObjectPtr<class URDAttributeSet> RDAttributeSet;
};
