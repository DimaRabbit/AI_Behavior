// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/LocalPlayer.h"
#include "RDLocalPlayer.generated.h"

UCLASS()
class RD_PROJECT_API URDLocalPlayer : public ULocalPlayer
{
    GENERATED_BODY()

  public:
    URDLocalPlayer();
    virtual FSceneView* CalcSceneView(class FSceneViewFamily* ViewFamily, FVector& OutViewLocation, FRotator& OutViewRotation,
                                      FViewport* Viewport, class FViewElementDrawer* ViewDrawer = NULL,
                                      int32 StereoViewIndex = INDEX_NONE) override;
    void PerformCameraCut();

  private:
    bool bCameraCut;
};
