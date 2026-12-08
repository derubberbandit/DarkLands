#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DarkLandsGaitComponent.generated.h"

UENUM(BlueprintType)
enum class EDarkLandsGait : uint8 { Jog, Sprint, Exhausted };

/**
 * Player travel pace. Jogging is free but does not regenerate stamina; a toggled sprint drains it;
 * running dry forces a regenerating walk until stamina is full again. Standing still also regenerates.
 */
UCLASS(ClassGroup=(DarkLands), meta=(BlueprintSpawnableComponent))
class DARKLANDS_API UDarkLandsGaitComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UDarkLandsGaitComponent();
    UFUNCTION(BlueprintCallable, Category="Gait") void ToggleSprint();
    UFUNCTION(BlueprintCallable, Category="Gait") void ResetGait();
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Gait") EDarkLandsGait Gait = EDarkLandsGait::Jog;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gait", meta=(ClampMin="1")) float JogSpeed = 500.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gait", meta=(ClampMin="1")) float SprintSpeed = 750.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gait", meta=(ClampMin="1")) float ExhaustedWalkSpeed = 300.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gait", meta=(ClampMin="0")) float SprintCostPerSecond = 20.f;
    /** Ground speed of the fastest locomotion clip; sprinting faster than this speeds the animation up to match. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Gait", meta=(ClampMin="1")) float FastestClipSpeed = 600.f;
protected:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
private:
    bool bSprintRequested = false;
};
