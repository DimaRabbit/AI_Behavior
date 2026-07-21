// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "RDView.generated.h"

class URDWidgetController;

UCLASS()
class RD_PROJECT_API URDView : public UUserWidget
{
    GENERATED_BODY()

  public:
    void SetWidgetController(URDWidgetController* WC);

  protected:
    UPROPERTY(BlueprintReadOnly)
    TObjectPtr<URDWidgetController> WidgetController;

    UFUNCTION(BlueprintImplementableEvent)
    void WidgetControllerInitialized();
};
