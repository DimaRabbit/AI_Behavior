// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RedDoor.generated.h"

class USceneCaptureComponent2D;
class UTextureRenderTarget2D;
class ARDPlayerController;
class ABaseCharacter;
class UBoxComponent;

UCLASS()
class RD_PROJECT_API ARedDoor : public AActor
{
	GENERATED_BODY()
	
public:	
	ARedDoor();

	UFUNCTION(BlueprintPure)
	bool IsActive() const;

	//deactivate tp for preventing looping teleports
	UFUNCTION(BlueprintPure)
	bool GetIsInFront() const;

	UFUNCTION(BlueprintCallable)
	void SetActive(bool NewActive);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void SetRenderTarget(UTexture* RenderTexture);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void ClearRenderTarget();

	UFUNCTION(BlueprintNativeEvent)
	void ForceTick();

	UFUNCTION(BlueprintPure)
	ARedDoor* GetLinkedPortal();

	UFUNCTION(BlueprintCallable)
	void SetLinkedPortal(ARedDoor* NewLinkedPortal);

	UFUNCTION(BlueprintCallable)
	bool IsPointInFrontOfPortal(FVector Point, FVector PortalLocation, FVector PortalNormal);

	UFUNCTION(BlueprintCallable)
	bool IsPointCrossingPortal(FVector Point, FVector PortalLocation, FVector PortalNormal);

	UFUNCTION(BlueprintCallable)
	void TeleportActor(AActor* ActorToTeleport);

	UFUNCTION(BlueprintCallable)
	void Update();

	// Save a reference to the PlayerController
	void SetNewControllerOwner(ARDPlayerController* NewOwnerController);

	UFUNCTION(BlueprintCallable)
	void SetLastInFront(bool IsInFront);

	float LastTeleportTime{0.f};

	UFUNCTION(BlueprintImplementableEvent)
    void DoorOpenCloseRequestFromCpp(const bool bNeedToOpen);
  protected:
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;


	UPROPERTY(BlueprintReadOnly)
    TObjectPtr<USceneComponent> PortalRootComponent{nullptr};

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UStaticMeshComponent> PlaneMeshCapturing;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UStaticMeshComponent> FrameMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<USkeletalMeshComponent> DoorMeshA;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<USkeletalMeshComponent> DoorMeshB;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	TObjectPtr<UBoxComponent> PortalAreaCollision;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly)
	TObjectPtr<ARedDoor> LinkedPortal;

	UPROPERTY(EditAnywhere)
	TObjectPtr<USceneCaptureComponent2D> SceneCapture{nullptr};

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
    TObjectPtr<UBoxComponent> BackCollisionVolume{nullptr};

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
    bool bDoorOpening{false};

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
    bool bDoorClosing{false};

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
    bool bDoorOpen{false};

  private:
	UPROPERTY()
	TObjectPtr<ARDPlayerController> OwnerRDPC{nullptr};

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> PortalTexture{nullptr};

	void GeneratePortalTexture();
	void UpdatePortal();
	void UpdateCapture();

	UFUNCTION(BlueprintCallable)
	void RequestTeleportByPortal(AActor* TargetToTeleport);

	UFUNCTION(BlueprintPure)
	bool IsPointInsideBox(FVector Point, class UBoxComponent* Box);

	bool bIsActive{false};
	FVector LastPosition;
    bool LastInFront{true};
    
	UPROPERTY()
	TObjectPtr<ABaseCharacter> PortalCharacter;

};
