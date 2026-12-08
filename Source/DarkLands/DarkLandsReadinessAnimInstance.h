#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "DarkLandsReadinessAnimInstance.generated.h"
/** Supplies presentation data to the existing ABP; never accepts combat actions. */
UCLASS(Transient, Blueprintable)
class DARKLANDS_API UDarkLandsReadinessAnimInstance : public UAnimInstance
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly, Category="Readiness") bool bReadinessOrientToMovement = true;
    UPROPERTY(BlueprintReadOnly, Category="Readiness") FVector ReadinessLocalVelocity = FVector::ZeroVector;
    virtual void NativeUpdateAnimation(float DeltaSeconds) override;
};
