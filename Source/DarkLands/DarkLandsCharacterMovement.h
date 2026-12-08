#pragma once
#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "DarkLandsCharacterMovement.generated.h"

/** Evaluates temporary combat limits without writing MaxWalkSpeed/RotationRate. */
UCLASS()
class DARKLANDS_API UDarkLandsCharacterMovement : public UCharacterMovementComponent
{
    GENERATED_BODY()
public:
    virtual float GetMaxSpeed() const override;
    virtual FRotator GetDeltaRotation(float DeltaTime) const override;
    virtual bool CanWalkOffLedges() const override;
    virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
protected:
    virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
    virtual void PhysicsRotation(float DeltaTime) override;
};
