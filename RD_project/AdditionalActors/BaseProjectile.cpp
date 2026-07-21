// Fill out your copyright notice in the Description page of Project Settings.


#include "AdditionalActors/BaseProjectile.h"
#include "Components/SphereComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Logging/StructuredLog.h"

ABaseProjectile::ABaseProjectile()
{
	PrimaryActorTick.bCanEverTick = false;

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComponent"));
    CollisionComponent->InitSphereRadius(10.0f);
    RootComponent = CollisionComponent;

    ProjectileMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ProjectileMesh"));
    ProjectileMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ProjectileMesh->SetupAttachment(CollisionComponent);

    ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
    ProjectileMovementComponent->SetUpdatedComponent(CollisionComponent);
    ProjectileMovementComponent->InitialSpeed = 2000.0f;
    ProjectileMovementComponent->bRotationFollowsVelocity = false;
    ProjectileMovementComponent->bShouldBounce = true;
    ProjectileMovementComponent->ProjectileGravityScale = 1.0f;
    ProjectileMovementComponent->bInterpMovement = true;

    bReplicates = true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(50.0f);
}

void ABaseProjectile::SetProjectileVelocity(const FVector& Velocity)
{
    ProjectileMovementComponent->Velocity = Velocity;
}

void ABaseProjectile::BeginPlay()
{
	Super::BeginPlay();
	
    CollisionComponent->OnComponentHit.AddDynamic(this, &ThisClass::ComponentHit);
}

void ABaseProjectile::ComponentHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
                                   FVector NormalImpulse, const FHitResult& Hit)
{
    if (OtherActor != GetOwner() && Hit.bBlockingHit)
    {
        ProjectileHitEvent(Hit.ImpactPoint);
    }   
}

