// Fill out your copyright notice in the Description page of Project Settings.

#include "AdditionalActors/RDBalloonBoard.h"
#include "Components/SplineComponent.h"
#include "Kismet/KismetMathLibrary.h"

ARDBalloonBoard::ARDBalloonBoard()
{
    PrimaryActorTick.bCanEverTick = true;

    RootSceneComponent = CreateDefaultSubobject<USceneComponent>("Root");
    SetRootComponent(RootSceneComponent);
    check(RootSceneComponent);

    BaloonMesh = CreateDefaultSubobject<UStaticMeshComponent>("BaloonMesh");
    BaloonMesh->SetupAttachment(RootSceneComponent);
    check(BaloonMesh);

    CircleSpline = CreateDefaultSubobject<USplineComponent>("CircleSpline");
    CircleSpline->SetupAttachment(RootSceneComponent);
    CircleSpline->SetClosedLoop(true, true);
    check(CircleSpline);
}

void ARDBalloonBoard::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

bool ARDBalloonBoard::GetSynchronizedWithTime() const
{
    return bLocallySynchronizedWithTime;
}

void ARDBalloonBoard::SetSynchronizedWithTime(bool NewSynch)
{
    bLocallySynchronizedWithTime = NewSynch;
}

void ARDBalloonBoard::SubscribeOnTimeChanged(TWeakObjectPtr<class URDAttributeSet> RDAS)
{
    if (!RDAS.IsValid())
        return;

    RDAttributeSet = RDAS;

    if (const auto ASC = RDAttributeSet->GetOwningAbilitySystemComponent())
    {
        TWeakObjectPtr<ARDBalloonBoard> WeakThis(this);
        SetSynchronizedWithTime(true);

        ASC->GetGameplayAttributeValueChangeDelegate(RDAttributeSet->GetCurrentTimeAttribute())
            .AddLambda(
                [WeakThis](const FOnAttributeChangeData& Data)
                {
                    if (WeakThis.IsValid())
                        WeakThis->PlayersTimeChanged(Data.NewValue);
                });
    }
}

void ARDBalloonBoard::GenerateCircleSpline()
{
    CircleSpline->ClearSplinePoints(true);

    float Angle{0.f};
    float X{0.f};
    float Y{0.f};
    FVector PointLocation = FVector::ZeroVector;
    FVector Tangent = FVector::ZeroVector;

    // creating 4 points (N,E,S,W)
    for (int index = 0; index < 4; index++)
    {
        Angle = UKismetMathLibrary::DegreesToRadians(index * 90.f);
        X = CircleRadius * UKismetMathLibrary::Cos(Angle);
        Y = CircleRadius * UKismetMathLibrary::Sin(Angle);
        PointLocation = FVector(X, Y, 0.f);

        CircleSpline->AddSplinePoint(PointLocation, ESplineCoordinateSpace::Local, true);

        // 1.619 nearly equal (tan(45))
        switch (index)
        {
            case 0:
            {
                Tangent = FVector(0.f, CircleRadius * 1.619f, 0.f);
                break;
            }
            case 1:
            {
                Tangent = FVector(CircleRadius * (-1.619f), 0.f, 0.f);
                break;
            }
            case 2:
            {
                Tangent = FVector(0.f, CircleRadius * (-1.619f), 0.f);
                break;
            }
            case 3:
            {
                Tangent = FVector(CircleRadius * 1.619f, 0.f, 0.f);
                break;
            }
            default: break;
        }

        CircleSpline->SetTangentsAtSplinePoint(index, Tangent, Tangent, ESplineCoordinateSpace::Local, true);
    }
}

//lambda wrapper
void ARDBalloonBoard::PlayersTimeChanged_Implementation(float NewCurrentTime)
{
    //Realization in BP
}
