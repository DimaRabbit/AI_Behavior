#pragma once

#include "CoreMinimal.h"

class RD_PROJECT_API URDStaticCppLib
{
  public:
    URDStaticCppLib();
    ~URDStaticCppLib();

    static FVector ConvertLocationToActorSpace(FVector Location, AActor* Reference, AActor* Target);
    static FRotator ConvertRotationToActorSpace(FRotator Rotation, AActor* Reference, AActor* Target);
    static FVector ConvertVelocityToActorSpace(FVector Velocity, AActor* Reference, AActor* Target);
    static FVector ConvertCameraLocation(FVector Location, AActor* Reference, AActor* Target);
};