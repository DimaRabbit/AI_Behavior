// Fill out your copyright notice in the Description page of Project Settings.

#include "AdditionalActors/RedDoor.h"
#include "BaseCharacter.h"
#include "Camera/CameraComponent.h"
#include "Net/UnrealNetwork.h"
#include "Components/BoxComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Logging/StructuredLog.h"
#include "RDPlayerController.h"
#include "Utils/RDStaticCppLib.h"

ARedDoor::ARedDoor()
{
    bReplicates = true;
    PrimaryActorTick.bCanEverTick = true;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootComponent"));
    RootComponent->Mobility = EComponentMobility::Static;

    PortalRootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("PortalRootComponent"));
    PortalRootComponent->SetupAttachment(GetRootComponent());
    PortalRootComponent->SetRelativeLocation(FVector(0.f, 0.f, 0.f));
    PortalRootComponent->SetRelativeRotation(FRotator(0.f, 0.f, 0.f));
    PortalRootComponent->Mobility = EComponentMobility::Movable;

    //frame
    FrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrameMesh"));
    FrameMesh->SetupAttachment(RootComponent);

    //DoorA
    DoorMeshA = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("DoorMeshA"));
    DoorMeshA->SetupAttachment(FrameMesh);

    //DoorB
    DoorMeshB = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("DoorMeshB"));
    DoorMeshB->SetupAttachment(FrameMesh);

    // Create Mesh Plane and Bounding Box
    PlaneMeshCapturing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaneMesh"));
    PlaneMeshCapturing->SetupAttachment(RootComponent);
    PlaneMeshCapturing->SetRelativeRotation(FRotator(90.f, 0.f, 90.f));
    PlaneMeshCapturing->SetRelativeScale3D(FVector(3.f, 3.f, 3.f));

    PortalAreaCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("PortalArea"));
    PortalAreaCollision->SetBoxExtent(FVector(50.f, 50.f, 32.f));
    PortalAreaCollision->SetupAttachment(PlaneMeshCapturing);

    BackCollisionVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("BackCollisionVolume"));
    BackCollisionVolume->SetupAttachment(RootComponent);
    BackCollisionVolume->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    BackCollisionVolume->SetCollisionResponseToAllChannels(ECR_Overlap);

    SceneCapture = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("PortalSceneCapture"));
    SceneCapture->SetIsReplicated(false);
    SceneCapture->bCaptureEveryFrame = false;
    SceneCapture->bCaptureOnMovement = false;
    SceneCapture->bEnableClipPlane = true;
    SceneCapture->bUseCustomProjectionMatrix = true;
    SceneCapture->CompositeMode = ESceneCaptureCompositeMode::SCCM_Overwrite;
    SceneCapture->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDRNoAlpha;

    SceneCapture->bAlwaysPersistRenderingState = false;
    SceneCapture->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_RenderScenePrimitives;

    // Post Processing
    FPostProcessSettings CaptureSettings;
    CaptureSettings.bOverride_AmbientOcclusionQuality = true;
    CaptureSettings.bOverride_MotionBlurAmount = true;
    CaptureSettings.bOverride_SceneFringeIntensity = true;
    CaptureSettings.bOverride_ScreenSpaceReflectionQuality = true;
    CaptureSettings.bOverride_AutoExposureMethod = true;
    CaptureSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Manual;
    CaptureSettings.AmbientOcclusionQuality = 0.f;
    CaptureSettings.MotionBlurAmount = 0.f;
    CaptureSettings.SceneFringeIntensity = 0.f;
    CaptureSettings.ScreenSpaceReflectionQuality = 0.f;
    SceneCapture->PostProcessSettings = CaptureSettings;

    // flags
    SceneCapture->ShowFlags.SetTemporalAA(false);
    SceneCapture->ShowFlags.SetMotionBlur(false);
    SceneCapture->ShowFlags.SetScreenSpaceReflections(false);
    SceneCapture->ShowFlags.SetPostProcessing(true);
    SceneCapture->ShowFlags.SetAmbientOcclusion(false);
    SceneCapture->ShowFlags.SetAntiAliasing(false);


}

void ARedDoor::BeginPlay()
{
    Super::BeginPlay();

    PrimaryActorTick.TickGroup = TG_PostUpdateWork;

    // Set ControllerOwner
    if (!OwnerRDPC || !PortalCharacter)
    {
        SetNewControllerOwner(Cast<ARDPlayerController>(UGameplayStatics::GetPlayerController(this, 0)));
    }

    GeneratePortalTexture();
    SceneCapture->TextureTarget = PortalTexture;

    ARedDoor* Target = GetLinkedPortal();
    if (Target)
    {
        FVector TargetNormal = Target->PlaneMeshCapturing->GetRightVector();
        SceneCapture->bEnableClipPlane = true;
        SceneCapture->ClipPlaneNormal = TargetNormal;
        SceneCapture->ClipPlaneBase = Target->GetActorLocation() + (SceneCapture->ClipPlaneNormal * -1.5f);
    }
}

void ARedDoor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
}

bool ARedDoor::IsActive() const
{
    return bIsActive;
}

bool ARedDoor::GetIsInFront() const
{
    return LastInFront;
}

void ARedDoor::SetActive(bool NewActive)
{
    bIsActive = NewActive;
}

void ARedDoor::SetRenderTarget_Implementation(UTexture* RenderTexture)
{
}

void ARedDoor::ClearRenderTarget_Implementation()
{
}

ARedDoor* ARedDoor::GetLinkedPortal()
{
    return LinkedPortal;
}

void ARedDoor::Update()
{
    // Update this portal
    // Update Capture

    UpdatePortal();
    UpdateCapture();
}

void ARedDoor::SetNewControllerOwner(ARDPlayerController* NewOwnerController)
{
    if (OwnerRDPC && PortalCharacter)
        return;

    if (!NewOwnerController)
        return;

    OwnerRDPC = NewOwnerController;
    PortalCharacter = Cast<ABaseCharacter>(NewOwnerController->GetPawn());
}

void ARedDoor::SetLastInFront(bool IsInFront)
{
    LastInFront = IsInFront;
}

void ARedDoor::SetLinkedPortal(ARedDoor* NewLinkedPortal)
{
    LinkedPortal = NewLinkedPortal;
}

bool ARedDoor::IsPointInFrontOfPortal(FVector Point, FVector PortalLocation, FVector PortalNormal)
{
    FPlane PortalPlane = FPlane(PortalLocation, PortalNormal);
    float PortalPointDistance = PortalPlane.PlaneDot(Point);

    // If < 0, Point is behind plane
    return PortalPointDistance >= 0;
}

bool ARedDoor::IsPointCrossingPortal(FVector Point, FVector PortalLocation, FVector PortalNormal)
{
    FVector IntersectionPoint;
    FPlane PortalPlane = FPlane(PortalLocation, PortalNormal);
    bool IsIntersect = FMath::SegmentPlaneIntersection(LastPosition, Point, PortalPlane, IntersectionPoint);

    LastPosition = Point;

    return IsIntersect;
}

void ARedDoor::TeleportActor(AActor* ActorToTeleport)
{
    if (!HasAuthority() || !LinkedPortal || !ActorToTeleport)
        return;

    float CurrentTime = GetWorld()->GetTimeSeconds();
    if (CurrentTime - LastTeleportTime < 0.2f)
    {
        return;
    }

    if (!LastInFront)
        return;

    LastTeleportTime = CurrentTime;
    LinkedPortal->LastTeleportTime = CurrentTime;

    APlayerController* TargetPC = nullptr;
    ABaseCharacter* Character = Cast<ABaseCharacter>(ActorToTeleport);
    if (!Character)
        return;

    TargetPC = Cast<APlayerController>(Character->GetController());

    if (TargetPC)
    {
        if (ARDPlayerController* RDPC = Cast<ARDPlayerController>(TargetPC))
        {
            RDPC->PerformCameraCut();
        }
    }

    FVector SavedVelocity = ActorToTeleport->GetVelocity();

    FHitResult HitResult;
    FVector NewLocation = URDStaticCppLib::ConvertLocationToActorSpace(ActorToTeleport->GetActorLocation(), this, LinkedPortal);

    ActorToTeleport->SetActorLocation(NewLocation, false, &HitResult, ETeleportType::TeleportPhysics);

    FRotator NewRotation = URDStaticCppLib::ConvertRotationToActorSpace(ActorToTeleport->GetActorRotation(), this, LinkedPortal);
    ActorToTeleport->SetActorRotation(NewRotation);

    if (Character)
    {
        if (TargetPC)
        {
            // Control rotation lcoal player
            FRotator CurrentControlRot = TargetPC->GetControlRotation();
            FRotator NewControlRotation = URDStaticCppLib::ConvertRotationToActorSpace(CurrentControlRot, this, LinkedPortal);
            TargetPC->SetControlRotation(NewControlRotation);
        }

        FVector NewVelocity = URDStaticCppLib::ConvertVelocityToActorSpace(SavedVelocity, this, LinkedPortal);
        Character->GetCharacterMovement()->Velocity = NewVelocity;
    }

    //Endless loop fix
    LastPosition = NewLocation;
    LinkedPortal->LastPosition = NewLocation;
    LinkedPortal->SetLastInFront(false);  
    LastInFront = false;
}

void ARedDoor::GeneratePortalTexture()
{
    int32 CurrentSizeX = 1920;
    int32 CurrentSizeY = 1080;

    FTransform BoundTransform;
    CurrentSizeX = FMath::FloorToInt32(PlaneMeshCapturing->CalcBounds(BoundTransform).BoxExtent.X);
    CurrentSizeY = FMath::FloorToInt32(PlaneMeshCapturing->CalcBounds(BoundTransform).BoxExtent.Y);
    float TextureScale = 1.f;
    if (CurrentSizeY < 2000.f)
    {
        TextureScale = 2000.f / CurrentSizeY;
    }
    if (TextureScale > 1.f)
    {
        CurrentSizeX = FMath::FloorToInt32(CurrentSizeX * TextureScale);
        CurrentSizeY = 2000;
    }

    if (!PortalTexture)
    {
        PortalTexture = NewObject<UTextureRenderTarget2D>(this, UTextureRenderTarget2D::StaticClass(), *FString("PortalRenderTarget"));
        check(PortalTexture);

        PortalTexture->RenderTargetFormat = ETextureRenderTargetFormat::RTF_RGBA16f;
        PortalTexture->Filter = TextureFilter::TF_Bilinear;
        PortalTexture->SizeX = CurrentSizeX;
        PortalTexture->SizeY = CurrentSizeY;
        PortalTexture->ClearColor = FLinearColor::Black;
        PortalTexture->TargetGamma = 2.2f;
        PortalTexture->bNeedsTwoCopies = false;
        PortalTexture->AddressX = TextureAddress::TA_Wrap;
        PortalTexture->AddressY = TextureAddress::TA_Wrap;
        PortalTexture->bAutoGenerateMips = true;

        PortalTexture->UpdateResource();
    }
}

void ARedDoor::UpdatePortal()
{
    if (!OwnerRDPC || !PortalCharacter)
    {
        return;
    }

    FVector PortalLocation = GetActorLocation();
    FVector PlayerLocation = PortalCharacter->GetActorLocation();

    float Distance = FMath::Abs(FVector::Dist(PlayerLocation, PortalLocation));
    // UE_LOG(LogTemp, Warning, TEXT("Distance is %.2f"), Distance);
    if (Distance <= 1000)
    {
        if (bIsActive == false)
        {
            SetActive(true);
            SetRenderTarget(PortalTexture);
        }
    }
    else
    {
        if (bIsActive)
        {
            SetActive(false);
            ClearRenderTarget();
        }
    }
}

void ARedDoor::ForceTick_Implementation()
{
}

void ARedDoor::UpdateCapture()
{
    if (!SceneCapture || !PortalTexture || !PortalCharacter || !bIsActive || !OwnerRDPC || !OwnerRDPC->PlayerCameraManager)
    {
        return;
    }

    ARedDoor* Target = GetLinkedPortal();

    // Place the SceneCapture to the linkedportal
    if (!Target)
        return;

    //hiding backwall
    SceneCapture->ClearHiddenComponents();
    if (Target->FrameMesh && Target->DoorMeshA && Target->DoorMeshB && Target->PlaneMeshCapturing)
    {
        SceneCapture->HideComponent(Target->FrameMesh);
        SceneCapture->HideComponent(Target->DoorMeshA);
        SceneCapture->HideComponent(Target->DoorMeshB);
        SceneCapture->HideComponent(Target->PlaneMeshCapturing);
    }

    //visual bug when something behind portal
    if (LinkedPortal->BackCollisionVolume)
    {
        SceneCapture->HiddenActors.Empty();
        TArray<AActor*> OverlappingActors;
        LinkedPortal->BackCollisionVolume->GetOverlappingActors(OverlappingActors);

        for (AActor* Actor : OverlappingActors)
        {
            if (Actor && Actor != this && Actor != LinkedPortal)
            {
                SceneCapture->HiddenActors.Add(Actor);
            }
        }
    }

    const APlayerCameraManager* CameraManager = OwnerRDPC->PlayerCameraManager;
    if (!CameraManager)
        return;

    FVector CameraLocation = CameraManager->GetCameraLocation();
    FRotator CameraRotation = CameraManager->GetCameraRotation();

    FVector NewLocation = URDStaticCppLib::ConvertCameraLocation(CameraLocation, this, Target);
    SceneCapture->SetWorldLocation(NewLocation);

    FRotator NewRotation = URDStaticCppLib::ConvertRotationToActorSpace(CameraRotation, this, Target);
    SceneCapture->SetWorldRotation(NewRotation);

    if (OwnerRDPC->GetCameraProjectionMatrix() != FMatrix::Identity)
    {
        SceneCapture->CustomProjectionMatrix = OwnerRDPC->GetCameraProjectionMatrix();
    }

    SceneCapture->CaptureScene();
}

void ARedDoor::RequestTeleportByPortal(AActor* TargetToTeleport)
{
    if (!TargetToTeleport)
        return;

    TeleportActor(TargetToTeleport);
    // Force Update
    UpdatePortal();
    ForceTick();
    UpdateCapture();

    if (bIsActive)
    {
        SetRenderTarget(PortalTexture);
    }
}

bool ARedDoor::IsPointInsideBox(FVector Point, UBoxComponent* Box)
{
    if (Box != nullptr)
    {
        FVector Center = Box->GetComponentLocation();
        FVector Half = Box->GetScaledBoxExtent();
        FVector DirectionX = Box->GetForwardVector();
        FVector DirectionY = Box->GetRightVector();
        FVector DirectionZ = Box->GetUpVector();

        FVector Direction = Point - Center;
        bool IsInside = FMath::Abs(FVector::DotProduct(Direction, DirectionX)) <= Half.X &&
                        FMath::Abs(FVector::DotProduct(Direction, DirectionY)) <= Half.Y &&
                        FMath::Abs(FVector::DotProduct(Direction, DirectionZ)) <= Half.Z;
        return IsInside;
    }
    else
    {
        return false;
    }
}
