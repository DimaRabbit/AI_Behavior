// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/Widgets/RDView.h"
#include "UI/WidgetControllers/RDWidgetController.h"

void URDView::SetWidgetController(URDWidgetController* WC)
{
    WidgetController = WC;
    WidgetControllerInitialized();
}
