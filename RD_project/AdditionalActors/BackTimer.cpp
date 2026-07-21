// Fill out your copyright notice in the Description page of Project Settings.


#include "AdditionalActors/BackTimer.h"
#include "Components/WidgetComponent.h"  
#include "Components/SkeletalMeshComponent.h"

ABackTimer::ABackTimer()
{
	PrimaryActorTick.bCanEverTick = false;

	TimerMesh = CreateDefaultSubobject<USkeletalMeshComponent>("TimerMesh");
    SetRootComponent(TimerMesh);
	
	TimerWidget = CreateDefaultSubobject<UWidgetComponent>("TimerWidget");
	TimerWidget->SetupAttachment(TimerMesh);
}

void ABackTimer::BeginPlay()
{
	Super::BeginPlay();
}

