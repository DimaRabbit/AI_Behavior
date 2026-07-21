// Fill out your copyright notice in the Description page of Project Settings.

#include "BaseCharacter.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AdditionalActors/BackTimer.h"
#include "AdditionalActors/RDBalloonBoard.h"
#include "AdditionalActors/RedDoor.h"
#include "BaseEnemy.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/WidgetComponent.h"
#include "Core/RDGameState.h"
#include "Core/RDHUD.h"
#include "Core/RDPlayerController.h"
#include "Core/RDPlayerState.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GAS/RDAbilitySystemComponent.h"
#include "GAS/RDGameplayAbility.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "Interfaces/InteractionInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Logging/StructuredLog.h"
#include "Net/UnrealNetwork.h"
#include "OnlineSubsystem.h"
#include "PhysicalMaterials/PhysicalMaterial.h"

// Sets default values
ABaseCharacter::ABaseCharacter()
{
    // Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
    PrimaryActorTick.bCanEverTick = false;

    // Set size for collision capsule
    GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

    // Don't rotate when the controller rotates. Let that just affect the camera.
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;

    // Configure character movement
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

    // Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
    // instead of recompiling to adjust them
    GetCharacterMovement()->JumpZVelocity = 500.f;
    GetCharacterMovement()->AirControl = 0.35f;
    GetCharacterMovement()->MaxWalkSpeed = 500.f;
    GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
    GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
    GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
    GetCharacterMovement()->SetIsReplicated(true);

    InventoryComponent = CreateDefaultSubobject<UInventoryComponent>("InventoryComponent");

    MainCameraSpringArm = CreateDefaultSubobject<USpringArmComponent>("MainSpringArm");
    MainCameraSpringArm->SetupAttachment(GetMesh(), FName("head"));

    NickNameWidget = CreateDefaultSubobject<UWidgetComponent>("NickNameWidget");
    NickNameWidget->SetupAttachment(GetRootComponent());

    MainCamera = CreateDefaultSubobject<UCameraComponent>("MainCamera");
    MainCamera->SetupAttachment(MainCameraSpringArm);

    InteractCollision = CreateDefaultSubobject<UBoxComponent>("InteractCollision");
    InteractCollision->SetupAttachment(MainCamera);
    InteractCollision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    InteractCollision->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
    InteractCollision->SetCollisionResponseToChannel(INTERACTION_COLLISION, ECollisionResponse::ECR_Overlap);
}

UAbilitySystemComponent* ABaseCharacter::GetAbilitySystemComponent() const
{
    return RDAbilitySystemComponent.Get();
}

void ABaseCharacter::PossessedBy(AController* NewController)
{
    Super::PossessedBy(NewController);

    if (!GetPlayerState() || GetLocalRole() != ROLE_Authority)
        return;

    if (ARDPlayerState* RDPS = Cast<ARDPlayerState>(GetPlayerState()))
    {
        RDAbilitySystemComponent = RDPS->AbilitySystemComponent;

        // Set the Owner and Avatar actor for the Ability System Component. (On the Server)
        RDAbilitySystemComponent->InitAbilityActorInfo(RDPS, this);

        RDAttributeSet = RDPS->RDAttributes;

        // TODO: Need reinitialize abilities, for PC UnPossess and Possess correct logic
        RDAbilitySystemComponent->ClearAllAbilities();

        GiveDefaultAbilities();
        ApplyDefaultEffects();

        InitializeHUDandNickname();
        InteractWithBoardBalloon();
        InteractWithBackTimer();
    }

    // local debug
    if (IsLocallyControlled() && bEnableDebug)
    {
        EnableDebugWidget();
    }
}

void ABaseCharacter::CancelAbilitiesByTags(const FGameplayTagContainer& WithTags, const FGameplayTagContainer& WithoutTags,
                                           UGameplayAbility* Ignore)
{
    if (RDAbilitySystemComponent.IsValid())
    {
        RDAbilitySystemComponent->CancelAbilities(&WithTags, &WithoutTags, Ignore);
    }
}

UInventoryComponent* ABaseCharacter::GetInventoryComponent() const
{
    return InventoryComponent;
}

void ABaseCharacter::BeginPlay()
{
    Super::BeginPlay();

    if (NickNameWidget && IsLocallyControlled())
    {
        NickNameWidget->SetVisibility(false);
    }
    else
    {
        if (GetWorld())
        {
            GetWorld()->GetTimerManager().SetTimer(WidgetProxyVisibilityTimer, [this]() { CheckWidgetProxyVisibility(); }, 2.f, true);
        }
    }

    /*    CreateTimer locally   */
    if (GetWorld() && BackTimerClass)
    {
        BackTimer = GetWorld()->SpawnActor<ABackTimer>(BackTimerClass, FVector::ZeroVector, FRotator::ZeroRotator);
        if (BackTimer && GetMesh())
        {
            BackTimer->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, BackTimerSocketName);
        }
    }

    // only local interact
    if (IsLocallyControlled())
    {
        MyPC = Cast<ARDPlayerController>(GetController());
        InteractCollision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        if (GetWorld())
        {
            GetWorld()->GetTimerManager().SetTimer(InteractionTimer, this, &ABaseCharacter::ProcessInteractActors, InteractionLoopTime,
                                                   true);
        }

        SendMyselfToRedDoorPortal(MyPC);
    }
}

void ABaseCharacter::Move(const FInputActionValue& Value)
{
    // input is a Vector2D
    FVector2D MovementVector = Value.Get<FVector2D>();

    // route the input
    DoMove(MovementVector.X, MovementVector.Y);
}

void ABaseCharacter::Look(const FInputActionValue& Value)
{
    // input is a Vector2D
    FVector2D LookAxisVector = Value.Get<FVector2D>();

    // route the input
    DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void ABaseCharacter::DoMove(float Right, float Forward)
{
    if (GetController() != nullptr)
    {
        // find out which way is forward
        const FRotator Rotation = GetController()->GetControlRotation();
        const FRotator YawRotation(0, Rotation.Yaw, 0);

        // get forward vector
        const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

        // get right vector
        const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

        // add movement
        AddMovementInput(ForwardDirection, Forward);
        AddMovementInput(RightDirection, Right);
    }
}

void ABaseCharacter::DoLook(float Yaw, float Pitch)
{
    if (GetController() != nullptr)
    {
        // add yaw and pitch input to controller
        AddControllerYawInput(Yaw);
        AddControllerPitchInput(Pitch);
    }
}

void ABaseCharacter::DoJumpStart()
{
    Jump();
}

void ABaseCharacter::DoJumpEnd()
{
    StopJumping();
}

// Called every frame
void ABaseCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    bDidFootstepThisFrame = false;
}

// Called to bind functionality to input
void ABaseCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        // Jumping
        EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
        EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

        // Moving
        EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ABaseCharacter::Move);
        EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ABaseCharacter::Look);

        // Looking
        EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ABaseCharacter::Look);

        // use item
        EnhancedInputComponent->BindAction(UseItemAction, ETriggerEvent::Started, this, &ABaseCharacter::UseItem);
        EnhancedInputComponent->BindAction(UseItemAction, ETriggerEvent::Completed, this, &ABaseCharacter::ThrowItem);
        // change item mode
        EnhancedInputComponent->BindAction(ChangeItemModeAction, ETriggerEvent::Started, this, &ABaseCharacter::ChangeItemMode);

        // Sprinting
        EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &ABaseCharacter::StartSprint);
        EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &ABaseCharacter::StopSprint);

        // Crouch
        EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &ABaseCharacter::CrouchHandle);

        // Interacting
        EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &ABaseCharacter::StartInteract);
        EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Completed, this, &ABaseCharacter::StopInteract);

        // Dropping item
        EnhancedInputComponent->BindAction(DropItemAction, ETriggerEvent::Started, this, &ABaseCharacter::DropItem);

        // inventory scrolling
        EnhancedInputComponent->BindAction(ScrollInventoryAction, ETriggerEvent::Started, this, &ABaseCharacter::InventoryScrolling);
    }
    else
    {
    }

    BindAbilitySystemInput();
}

void ABaseCharacter::ReportFootStep()
{
    FVector Start = GetActorLocation();
    FVector End = Start - FVector(0, 0, 150);

    FHitResult Hit;
    FCollisionQueryParams CollisionParams;
    CollisionParams.AddIgnoredActor(this);

    bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, CollisionParams);
    float Loudness = 0.4f;

    if (bHit && Hit.PhysMaterial.IsValid())
    {
        EPhysicalSurface Surface = UGameplayStatics::GetSurfaceType(Hit);
        switch (Surface)
        {
            case SurfaceType1: Loudness = 0.2f; break;

            case SurfaceType2: Loudness = 1.2f; break;

            case SurfaceType3: Loudness = 0.7f; break;

            case SurfaceType4: Loudness = 0.1f; break;

            default: Loudness = 0.45f; break;
        }
    }
    float Speed = GetVelocity().Size();
    if (Speed > 500.f)
    {
        Loudness *= 2.0f;
    }
    else if (Speed > 250.f)
    {
        Loudness *= 1.3f;
    }
    CurrentFootstepLoudness = Loudness;
    LastFootstepLocation = GetActorLocation();
    // DrawDebugSphere(GetWorld(), LastFootstepLocation, 30.f, 12, FColor::Black, false, 1.f, 0, 2.f);
}

void ABaseCharacter::ToggleEnemyAlerts()
{
    bShowEnemyAlerts = !bShowEnemyAlerts;
}

void ABaseCharacter::ToggleEvaluatorDebug()
{
    TArray<AActor*> Enemies;

    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ABaseEnemy::StaticClass(), Enemies);

    for (AActor* Actor : Enemies)
    {
        if (ABaseEnemy* Enemy = Cast<ABaseEnemy>(Actor))
        {
            Enemy->bDebugVision = !Enemy->bDebugVision;
        }
    }
}

void ABaseCharacter::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();

    if (ARDPlayerState* RDPS = Cast<ARDPlayerState>(GetPlayerState()))
    {
        RDAbilitySystemComponent = RDPS->AbilitySystemComponent;
        RDAbilitySystemComponent->InitAbilityActorInfo(RDPS, this);
        RDAttributeSet = RDPS->RDAttributes;

        InitializeHUDandNickname();
        InteractWithBoardBalloon();
        InteractWithBackTimer();
    }

    // local debug
    if (IsLocallyControlled() && bEnableDebug)
    {
        EnableDebugWidget();
    }
}

void ABaseCharacter::StartInteract()
{
    if (LastInteractedActor.IsValid())
    {
        IInteractionInterface::Execute_RequestInteract(LastInteractedActor.Get(), this);
    }
}

void ABaseCharacter::StopInteract()
{
    if (LastInteractedActor.IsValid())
    {
        IInteractionInterface::Execute_CancelInteractionByCharacter(LastInteractedActor.Get());
    }
}

void ABaseCharacter::DropItem()
{
    if (!MyPC || !InventoryComponent)
        return;

    MyPC->DropItemRequest(this, InventoryComponent->GetActiveInventorySlot());
}

void ABaseCharacter::ThrowItem()
{
    if (!InventoryComponent || !InventoryComponent->IsCharacterCarryingLightThrowableItem())
        return;

    SendInputToAbilitySystemComponent(true, ERDAbilityInputID::AbilityThrow);
}

void ABaseCharacter::StartSprint()
{
    SendInputToAbilitySystemComponent(true, ERDAbilityInputID::AbilitySprint);
}

void ABaseCharacter::StopSprint()
{
    SendInputToAbilitySystemComponent(false, ERDAbilityInputID::AbilitySprint);
}

void ABaseCharacter::CrouchHandle()
{
    if (!bisCrouch)
    {
        SendInputToAbilitySystemComponent(true, ERDAbilityInputID::AbilityCrouch);
        bisCrouch = true;
    }
    else
    {
        FGameplayTag Tag = FGameplayTag::RequestGameplayTag("Ability.Character.CrouchEnd");
        FGameplayEventData EventData;
        UAbilitySystemBlueprintLibrary::SendGameplayEventToActor(this, Tag, EventData);
        bisCrouch = false;
    }
}

void ABaseCharacter::UseItem()
{
    // global cooldown for ability
    if (GetWorld())
    {
        const float CurrrentTime = GetWorld()->GetTimeSeconds();
        if (CurrrentTime - LastItemUseTime < UsingTrashhold)
        {
            return;
        }
        LastItemUseTime = CurrrentTime;
    }

    if (!InventoryComponent ||                                 //
        InventoryComponent->IsCharacterCarryingHeavyItem() ||  //)
        InventoryComponent->IsCharacterCarryingLightThrowableItem())
        return;

    // UE_LOGFMT(LogTemp, Display, "type = {t}", Inventory[ActiveInventorySlot - 1].ItemNameText.ToString());

    int32 ActiveSlot = InventoryComponent->GetActiveInventorySlot();
    FPickUpData& Data = InventoryComponent->GetInventoryDataByIndex(ActiveSlot);
    if (Data.Type == EPickType::None)
        return;

    if (ItemsToAbilities.Contains(Data.Type))
    {
        if (Data.bIsAlreadyUsed)
            return;

        // first save data
        Server_SaveIndexAndMode(ActiveSlot, Data.ActiveMode);

        SendInputToAbilitySystemComponent(true, ItemsToAbilities[Data.Type]);
    }
}

// server usage only method
void ABaseCharacter::GetCurrentInventoryModes(int32& ActiveIndex, EPickUpItemMode& Mode)
{
    if (!HasAuthority())
        return;

    ActiveIndex = ServerActiveIndexBeforeUseItem;
    Mode = ServerActiveItemModeBeforeUseItem;
}

void ABaseCharacter::ChangeItemMode()
{
    if (!InventoryComponent || InventoryComponent->IsCharacterCarryingHeavyItem())
        return;

    // UE_LOGFMT(LogTemp, Display, "type = {t}", Inventory[ActiveInventorySlot - 1].ItemNameText.ToString());

    int32 ActiveSlot = InventoryComponent->GetActiveInventorySlot();
    FPickUpData& Data = InventoryComponent->GetInventoryDataByIndex(ActiveSlot);
    if (Data.Type == EPickType::None)
        return;

    if (Data.bHasDifferentModes)
    {
        Data.ActiveMode =                                        //
            (Data.ActiveMode == EPickUpItemMode::GeneralMode) ?  //
                EPickUpItemMode::AlternativeMode
                                                              :  //
                EPickUpItemMode::GeneralMode;

        OnInventoryActiveModeChangedDelegate.ExecuteIfBound(ActiveSlot, Data.ActiveMode);
    }
}

void ABaseCharacter::InventoryScrolling(const FInputActionValue& Value)
{
    if (!InventoryComponent)
        return;

    if (GetWorld())
    {
        const float CurrrentTime = GetWorld()->GetTimeSeconds();
        if (CurrrentTime - LastInventoryChangeTime < ScrollingTrashhold)
        {
            return;
        }
        LastInventoryChangeTime = CurrrentTime;
    }

    const float ScrollValue = Value.Get<float>();
    Server_ChangeActiveIndexByScrolling(ScrollValue);
}

void ABaseCharacter::SendMyselfToRedDoorPortal(ARDPlayerController* PC)
{
    if (!PC)
        return;

    TArray<AActor*> RedDoors;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ARedDoor::StaticClass(), RedDoors);
    if (RedDoors.IsEmpty())
        return;

    for (auto& Door : RedDoors)
    {
        if (auto RD = Cast<ARedDoor>(Door))
        {
            RD->SetNewControllerOwner(PC);
        }
    }
}

void ABaseCharacter::GiveDefaultAbilities()
{
    if (GetLocalRole() != ROLE_Authority)
        return;

    for (TSubclassOf<URDGameplayAbility>& DefaultAbility : DefaultAbilities)
    {
        if (IsValid(DefaultAbility))
        {
            RDAbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(                 //
                DefaultAbility,                                                         //
                1,                                                                      //
                static_cast<int32>(DefaultAbility.GetDefaultObject()->AbilityInputID),  //
                this));
        }
    }
}

void ABaseCharacter::ApplyDefaultEffects()
{
    if (GetLocalRole() != ROLE_Authority)
        return;

    for (TSubclassOf<UGameplayEffect> Effect : DefaultEffects)
    {
        if (IsValid(Effect))
        {
            FGameplayEffectContextHandle EffectContextHandle = RDAbilitySystemComponent->MakeEffectContext();
            EffectContextHandle.AddSourceObject(this);

            FGameplayEffectSpecHandle GameplayEffectSpecHandle = RDAbilitySystemComponent->MakeOutgoingSpec(Effect, 1, EffectContextHandle);

            if (GameplayEffectSpecHandle.IsValid())
            {
                RDAbilitySystemComponent->ApplyGameplayEffectSpecToTarget(*GameplayEffectSpecHandle.Data.Get(),
                                                                          RDAbilitySystemComponent.Get());
            }
        }
    }
}

void ABaseCharacter::InitializeHUDandNickname()
{
    if (!GetWorld() || !RDAbilitySystemComponent.IsValid() || !RDAttributeSet.IsValid())
        return;

    if (!MyPC)
    {
        MyPC = Cast<ARDPlayerController>(GetController());
    }
    if (!MyPC)
        return;

    const auto& PS = GetPlayerState<ARDPlayerState>();

    const auto& GS = Cast<ARDGameState>(UGameplayStatics::GetGameState(this));

    const auto& HUD = Cast<ARDHUD>(MyPC->GetHUD());

    if (!PS || !GS || !HUD)
    {
        FTimerHandle HUDInitTimer;
        GetWorld()->GetTimerManager().SetTimer(HUDInitTimer, this, &ABaseCharacter::InitializeHUDandNickname, 0.1f, false);
        return;
    }

    HUD->InitHUDWidget(MyPC, PS, GS, this, RDAbilitySystemComponent.Get(), RDAttributeSet.Get());
}

void ABaseCharacter::Server_ChangeActiveIndexByScrolling_Implementation(float Value)
{
    if (!InventoryComponent)
        return;

    InventoryComponent->ChangeIndexByScrolling(Value);
}

void ABaseCharacter::InventoryChanged(TArray<FPickUpData>& InventoryData)
{
    // send new data to ui
    if (!IsLocallyControlled())
        return;

    TArray<FInventoryUIData> UIData;
    for (int i = 0; i < InventoryData.Num(); ++i)
    {
        FInventoryUIData Data;
        Data.InventorySlot = i;
        Data.InventorySprite = InventoryData[i].PickUpSprite;
        Data.ItemNameText = InventoryData[i].ItemNameText;
        Data.ItemDescriptionText = InventoryData[i].ItemDescriptionText;
        Data.bHasCrossHair = InventoryData[i].bHasCrossHair;
        Data.bHasDifferentModes = InventoryData[i].bHasDifferentModes;
        Data.ActiveMode = InventoryData[i].ActiveMode;
        Data.bIsStackable = InventoryData[i].bIsStackable;
        Data.ItemsPileSize = InventoryData[i].ItemsPileSize;
        UIData.Add(Data);
    }

    OnInventoryChangedDelegate.ExecuteIfBound(UIData);
}

void ABaseCharacter::FlushOnInteractActorCauseInventoryChanged()
{
    if (LastInteractedActor.IsValid())
    {
        IInteractionInterface::Execute_SomethingInInventoryChanged(LastInteractedActor.Get(), this);
    }
}

void ABaseCharacter::Server_SaveIndexAndMode_Implementation(int32 Index, EPickUpItemMode Mode)
{
    ServerActiveIndexBeforeUseItem = Index;
    ServerActiveItemModeBeforeUseItem = Mode;
}

void ABaseCharacter::Server_ChangeActiveIndexBySlot_Implementation(int32 NewDesiredSlot)
{
    if (!InventoryComponent)
        return;

    InventoryComponent->SetActiveInventorySlot(NewDesiredSlot);
}

void ABaseCharacter::ProcessInteractActors()
{
    TArray<AActor*> OverlappingActors;
    InteractCollision->GetOverlappingActors(OverlappingActors);

    if (OverlappingActors.IsEmpty())
    {
        if (LastInteractedActor.IsValid())
        {
            IInteractionInterface::Execute_LookOut(LastInteractedActor.Get());
            LastInteractedActor.Reset();
        }
        return;
    }

    AActor* BestActorToInteract = FindBestActorToInteract(OverlappingActors);
    if (!BestActorToInteract)
        return;

    if (LastInteractedActor.Get() == BestActorToInteract)
        return;

    if (LastInteractedActor.IsValid() && LastInteractedActor->Implements<UInteractionInterface>())
    {
        IInteractionInterface::Execute_LookOut(LastInteractedActor.Get());
        LastInteractedActor.Reset();
    }

    if (BestActorToInteract->Implements<UInteractionInterface>())
    {
        LastInteractedActor = BestActorToInteract;
        IInteractionInterface::Execute_LookAt(LastInteractedActor.Get(), this);
    }
}

AActor* ABaseCharacter::FindBestActorToInteract(TArray<AActor*> OverlappingActors)
{
    AActor* BestTarget{nullptr};
    float MInDistanceToAxis = FLT_MAX;
    FVector ClosestPointOnLine = FVector::ZeroVector;
    const FVector CameraLoc = MainCamera->GetComponentLocation();

    for (const auto& Actor : OverlappingActors)
    {
        if (!Actor)
            continue;

        if (!IInteractionInterface::Execute_CanActorInteract(Actor))
            continue;

        const FVector ActorLoc = Actor->GetActorLocation();

        // check trace for targets hidden besides walls or actors
        FHitResult HitResult;
        FCollisionQueryParams Params;
        Params.AddIgnoredActor(this);
        const bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, CameraLoc, ActorLoc, ECC_Visibility, Params);

        if (!bHit || HitResult.GetActor() != Actor)
            continue;

        const FVector CurrentClosestPointOnLine =
            UKismetMathLibrary::FindClosestPointOnLine(ActorLoc, CameraLoc, MainCamera->GetForwardVector());

        const float DistanceToAxis = FVector::Dist(ActorLoc, CurrentClosestPointOnLine);

        if (DistanceToAxis < MInDistanceToAxis)
        {
            MInDistanceToAxis = DistanceToAxis;
            BestTarget = Actor;
            ClosestPointOnLine = CurrentClosestPointOnLine;
        }
    }

    return BestTarget;
}

void ABaseCharacter::OnRep_BackTimeColoring()
{
    if (BackTimer)
    {
        BackTimer->RedToggle();
    }
}

// has authority
void ABaseCharacter::RedToggle()
{
    if (HasAuthority())
    {
        BackTimerColoring++;
    }
}

void ABaseCharacter::ChangeIndexByButtonRequest(int32 NewIndex)
{
    if (!InventoryComponent)
        return;

    if (NewIndex == InventoryComponent->GetActiveInventorySlot())
        return;

    // to prevent spam
    if (GetWorld())
    {
        const float CurrrentTime = GetWorld()->GetTimeSeconds();
        if (CurrrentTime - LastInventoryChangeTime < ScrollingTrashhold)
        {
            return;
        }
        LastInventoryChangeTime = CurrrentTime;
    }

    Server_ChangeActiveIndexBySlot(NewIndex);
}

void ABaseCharacter::BindAbilitySystemInput()
{
    if (RDAbilitySystemComponent.IsValid() && InputComponent)
    {
        FTopLevelAssetPath EnumAbilityInputs = FTopLevelAssetPath(FName("/Script/RD_project"), FName("ERDAbilityInputID"));
        FGameplayAbilityInputBinds AbilityInputBind(FString("ConfirmTarget"),                        //
                                                    FString("CancelTarget"),                         //
                                                    EnumAbilityInputs,                               //
                                                    static_cast<int32>(ERDAbilityInputID::Confirm),  //
                                                    static_cast<int32>(ERDAbilityInputID::Cancel));

        RDAbilitySystemComponent->BindAbilityActivationToInputComponent(InputComponent, AbilityInputBind);
    }
}

void ABaseCharacter::SendInputToAbilitySystemComponent(bool bIsPressed, const ERDAbilityInputID InputType)
{
    if (bIsPressed)
    {
        RDAbilitySystemComponent->AbilityLocalInputPressed(static_cast<int32>(InputType));
    }
    else
    {
        RDAbilitySystemComponent->AbilityLocalInputReleased(static_cast<int32>(InputType));
    }
}

void ABaseCharacter::InteractWithBoardBalloon() const
{
    if (!IsLocallyControlled() || !GetWorld() || !RDAttributeSet.IsValid())
        return;

    TArray<AActor*> Balloons;
    UGameplayStatics::GetAllActorsOfClass(GetWorld(), ARDBalloonBoard::StaticClass(), Balloons);

    if (Balloons.IsEmpty() || !Balloons[0])
        return;

    if (auto* BalloonBoard = Cast<ARDBalloonBoard>(Balloons[0]))
    {
        if (BalloonBoard->GetSynchronizedWithTime())
            return;

        BalloonBoard->SubscribeOnTimeChanged(RDAttributeSet);
    }
}

void ABaseCharacter::InteractWithBackTimer() const
{
    if (RDAbilitySystemComponent.IsValid() && RDAttributeSet.IsValid())
    {
        if (BackTimer)
        {
            BackTimer->ChangeTimerTime(RDAttributeSet->GetCurrentTime());
        }

        RDAbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(RDAttributeSet->GetCurrentTimeAttribute())
            .AddLambda(
                [this](const FOnAttributeChangeData& Data)
                {
                    if (BackTimer && IsValid(BackTimer))
                    {
                        BackTimer->ChangeTimerTime(Data.NewValue);
                    }
                });
    }
}

void ABaseCharacter::CheckWidgetProxyVisibility()
{
    if (!NickNameWidget || !GetWorld())
    {
        GetWorldTimerManager().ClearTimer(WidgetProxyVisibilityTimer);
        return;
    }

    APlayerController* LocalPC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    if (!LocalPC || !LocalPC->GetPawn())
        return;

    const bool bIsVisible = FVector::Dist(LocalPC->GetPawn()->GetActorLocation(), GetActorLocation()) <= WidgetVisibilityDistance;

    if (NickNameWidget->IsVisible() != bIsVisible)
    {
        NickNameWidget->SetVisibility(bIsVisible);
    }
}

void ABaseCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ABaseCharacter, BackTimerColoring);
}