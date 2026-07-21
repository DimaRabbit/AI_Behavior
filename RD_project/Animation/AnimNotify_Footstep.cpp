// Fill out your copyright notice in the Description page of Project Settings.

#include "AnimNotify_Footstep.h"
#include "BaseCharacter.h"

void UAnimNotify_Footstep::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                  const FAnimNotifyEventReference& EventReference)
{
    Super::Notify(MeshComp, Animation, EventReference);

    if (!MeshComp)
        return;

    ABaseCharacter* Character = Cast<ABaseCharacter>(MeshComp->GetOwner());

    if (!Character)
        return;

    Character->ReportFootStep();
}
