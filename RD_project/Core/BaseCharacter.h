// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagsSettings.h"
#include "GameFramework/Character.h"
#include "StateTreeEvaluator_Noise.h"
#include "AbilitySystemInterface.h"
#include "GAS/RDAttributeSet.h"
#include "RD_project.h"
#include "BaseCharacter.generated.h"

class UInputAction;
class URDAbilitySystemComponent;
class UInventoryComponent;
class ARDPlayerController;
class URDGameplayAbility;
class UBoxComponent;
class USpringArmComponent;
class UCameraComponent;
class ABackTimer;
struct FInputActionValue;
class UWidgetComponent;

DECLARE_DYNAMIC_DELEGATE_OneParam(FOnInventoryChangedSignature, const TArray<FInventoryUIData>&, Data);
DECLARE_DYNAMIC_DELEGATE_OneParam(FOnInventoryActiveSlotChangedSignature, int32, NewSlotIndex);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FOnHeavyItemChangedSignature, FText, HeavyItemName, bool, bIsCarrying);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FOnLightItemChangedSignature, FText, LightItemName, bool, bIsCarrying);
DECLARE_DYNAMIC_DELEGATE_TwoParams(FOnInventoryActiveModeChangedSignature, int32, NewSlotIndex, EPickUpItemMode, NewMode);


UCLASS()
class  RD_PROJECT_API ABaseCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()	

public:
	// Sets default values for this character's properties
	ABaseCharacter();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "StateTree")
	FStateTreeEvaluator_Noise StateTreeEvaluator_Noise;

	UAbilitySystemComponent* GetAbilitySystemComponent() const override;	

	/* Using this to Initialize GAS on server side*/
	virtual void PossessedBy(AController* NewController) override;

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();
	
	UFUNCTION(BlueprintCallable, Category = "Inventory") 
	void GetCurrentInventoryModes(int32& ActiveIndex, EPickUpItemMode& Mode);

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable)
	void ReportFootStep();

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bShowEnemyAlerts = false;

	UFUNCTION(BlueprintCallable)
	void ToggleEnemyAlerts();

	UFUNCTION(BlueprintCallable)
	void ToggleEvaluatorDebug();

	UPROPERTY()
	FOnInventoryChangedSignature OnInventoryChangedDelegate;
	UPROPERTY()
	FOnInventoryActiveSlotChangedSignature OnInventoryActiveSlotChangedDelegate;
	UPROPERTY()
    FOnHeavyItemChangedSignature OnHeavyItemChangeDelegate;
	UPROPERTY()
    FOnLightItemChangedSignature OnLightItemChangeDelegate;
	UPROPERTY()
	FOnInventoryActiveModeChangedSignature OnInventoryActiveModeChangedDelegate;

	UFUNCTION(BlueprintCallable)
    void CancelAbilitiesByTags(const FGameplayTagContainer& WithTags,
        const FGameplayTagContainer& WithoutTags,
        UGameplayAbility* Ignore = nullptr);

	UFUNCTION(BlueprintCallable, BlueprintPure)
    UInventoryComponent* GetInventoryComponent() const;
	/* end inventory */

	//for direct listen server usage
	UFUNCTION(BlueprintCallable)
    void OnRep_BackTimeColoring();

	UFUNCTION(BlueprintCallable)
    void RedToggle();

	UFUNCTION(BlueprintImplementableEvent, Category = "Visual")
    void SetNickName(const FString& ReplicatedNickname);

	/* method to visualize current inventory in ui, called from inventorycomponent on replication */
	void InventoryChanged(TArray<FPickUpData>& InventoryData);

	void FlushOnInteractActorCauseInventoryChanged();

  protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UFUNCTION(BlueprintCallable)
    void ChangeIndexByButtonRequest(int32 NewIndex);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collision")
	TObjectPtr<UBoxComponent> InteractCollision{nullptr};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Widget")
	TObjectPtr<UWidgetComponent> NickNameWidget{nullptr};

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Collision")
	TObjectPtr<USpringArmComponent> MainCameraSpringArm{nullptr};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<UInventoryComponent> InventoryComponent{nullptr};

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Collision")
	TObjectPtr<UCameraComponent> MainCamera{nullptr};

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

	/** Use item*/
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* UseItemAction;

	/** Change item mode */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ChangeItemModeAction;

	/** Sprint Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* SprintAction;

	/** Crouch Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* CrouchAction;

	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* InteractAction;

	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* DropItemAction;

	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ScrollInventoryAction;

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	
	void Look(const FInputActionValue& Value);

	UPROPERTY(BlueprintReadOnly)
	float CurrentFootstepLoudness = 0.f;

	UPROPERTY(BlueprintReadOnly)
	FVector LastFootstepLocation = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly)
	bool bDidFootstepThisFrame = false;

	/** Called on the client when the Character is assigned it's Player State.
	 Using to initialize GAS on client side */
	virtual void OnRep_PlayerState() override;

	UFUNCTION(BlueprintCallable, Category="Input")
	void StartInteract();

	UFUNCTION(BlueprintCallable, Category="Input")
	void StopInteract();

	UFUNCTION(BlueprintCallable, Category="Input")
	void DropItem();

	void ThrowItem();
	void StartSprint();
	void StopSprint();
	void CrouchHandle();

	UPROPERTY(EditDefaultsOnly, Category = "BackTimer")
    TSubclassOf<ABackTimer> BackTimerClass{nullptr};

	UPROPERTY(BlueprintReadOnly, Category = "BackTimer")
    TObjectPtr<ABackTimer> BackTimer{nullptr};

	UPROPERTY(EditDefaultsOnly, Category = "BackTimer")
    FName BackTimerSocketName{};

	/* GAS */

	/* The default Abilities this Character has access to. */
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Ability System")
	TArray<TSubclassOf<URDGameplayAbility>> DefaultAbilities;

	/* The default gameplay Effects this Character has when spawned.*/
	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Ability System")
	TArray<TSubclassOf<UGameplayEffect>> DefaultEffects;

	UPROPERTY(BlueprintReadOnly, EditAnywhere, Category = "Ability System")
    TMap<EPickType, ERDAbilityInputID> ItemsToAbilities;
    /* end of GAS */

	/* debug */
	UPROPERTY(EditDefaultsOnly, Category = "Debug")
    bool bEnableDebug{false};

	UFUNCTION(BlueprintImplementableEvent, Category = "Debug")
    void EnableDebugWidget();
	/* end of debug */
	
  private:
    void UseItem();
    void ChangeItemMode();
	void InventoryScrolling(const FInputActionValue& Value);
    void SendMyselfToRedDoorPortal(ARDPlayerController* PC);

	void GiveDefaultAbilities();
    void ApplyDefaultEffects();

	UPROPERTY()
	TObjectPtr<ARDPlayerController> MyPC;

	UPROPERTY()
	TWeakObjectPtr<class URDAbilitySystemComponent> RDAbilitySystemComponent;

	UPROPERTY()
	TWeakObjectPtr<class URDAttributeSet> RDAttributeSet;

	void InitializeHUDandNickname();

	/* Global cooldowns for scrolling and item ussage */
	float LastInventoryChangeTime{0.0f};
	float ScrollingTrashhold{0.2f};
	float LastItemUseTime{0.0f};
	float UsingTrashhold{0.25f};

	/**this is tricky - we need to store active index and active mode on server because all logic happens on the server
	* we can change active inventory on server every time when switching - but this is to much, especially when scrolling with mouse wheel :(
	*/
    int32 ServerActiveIndexBeforeUseItem{-1};
	EPickUpItemMode ServerActiveItemModeBeforeUseItem = EPickUpItemMode::GeneralMode;

    UFUNCTION(Server, Reliable)
    void Server_SaveIndexAndMode(int32 Index, EPickUpItemMode Mode);

	UFUNCTION(Server, Reliable)
    void Server_ChangeActiveIndexByScrolling(float Value);

	/* To call by 1,2,3,4,5 keys */
	UFUNCTION(Server, Reliable)
    void Server_ChangeActiveIndexBySlot(int32 NewDesiredSlot);
	/* end inventory */

	/* interaction */
	FTimerHandle InteractionTimer;

	UPROPERTY(EditDefaultsOnly, Category = "Interaction", meta = (AllowPrivateAccess = "true"))
	float InteractionLoopTime{0.5f};

	void ProcessInteractActors();

	AActor* FindBestActorToInteract(TArray<AActor*> OverlappingActors);

	UPROPERTY()
	TWeakObjectPtr<AActor> LastInteractedActor;
	/* end interaction */

	/* GAS */
    UPROPERTY(ReplicatedUsing = OnRep_BackTimeColoring)
    int32 BackTimerColoring{0};

	bool bisCrouch{false};

	void BindAbilitySystemInput();
	void SendInputToAbilitySystemComponent(bool bIsPressed, const ERDAbilityInputID InputType);
	
	void InteractWithBoardBalloon() const;
    void InteractWithBackTimer() const;
	/* end of GAS */

	/* nickname widget */
    void CheckWidgetProxyVisibility();

	FTimerHandle WidgetProxyVisibilityTimer;
    float WidgetVisibilityDistance{2500.f};
	/*end nickname widget */


};
