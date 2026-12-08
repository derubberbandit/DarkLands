#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DarkLandsReadinessComponent.generated.h"
class UAnimSequence;
UENUM(BlueprintType)
enum class EDarkLandsReadinessState : uint8 { Exploration, EnteringReadiness, CombatReady, LeavingReadiness };
UENUM(BlueprintType)
enum class EDarkLandsReadinessRequest : uint8 { None, Attack, Guard };
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDarkLandsReadinessChanged, EDarkLandsReadinessState, Previous, EDarkLandsReadinessState, Current);

/** Player intent only; attack/defense remain authoritative for action eligibility and expenditure. */
UCLASS(ClassGroup=(DarkLands), meta=(BlueprintSpawnableComponent))
class DARKLANDS_API UDarkLandsReadinessComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UDarkLandsReadinessComponent();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness") bool bEnabled = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Input") bool bToggleEnabled = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Input") bool bContextualAttack = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Input") bool bContextualGuard = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Transition", meta=(ClampMin="0")) float EntryDuration = .30f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Transition", meta=(ClampMin="0")) float ExitDuration = .25f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Movement", meta=(ClampMin="0")) float ForwardMultiplier = .75f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Movement", meta=(ClampMin="0")) float BackwardMultiplier = .60f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Movement", meta=(ClampMin="0")) float LateralMultiplier = .70f;
    /** Maximum neutral combat-facing turn rate, degrees/second. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Movement", meta=(ClampMin="0")) float TurnRate = 540.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Animation") TObjectPtr<UAnimSequence> FightingPose;
    /** Optional upper-body clips over the entry and exit transitions (weapon draw and sheathe). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Animation") TObjectPtr<UAnimSequence> EntryAnimation;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Animation") TObjectPtr<UAnimSequence> ExitAnimation;
    /** Brief blend out of the stance while airborne; transition posture follows Entry/ExitDuration. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Animation", meta=(ClampMin="0.01")) float AirborneBlendDuration = .12f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Readiness|Debug") bool bShowDebug = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Readiness") EDarkLandsReadinessState State = EDarkLandsReadinessState::Exploration;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Readiness") EDarkLandsReadinessRequest PendingRequest = EDarkLandsReadinessRequest::None;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Readiness") float PoseAlpha = 0.f;
    UPROPERTY(BlueprintAssignable, Category="Readiness") FDarkLandsReadinessChanged OnReadinessChanged;
    UFUNCTION(BlueprintCallable, Category="Readiness") bool ToggleReadiness();
    UFUNCTION(BlueprintCallable, Category="Readiness") void ResetReadiness();
    UFUNCTION(BlueprintCallable, Category="Readiness") void CancelTransition();
    UFUNCTION(BlueprintPure, Category="Readiness") bool CanUseCombat() const;
    UFUNCTION(BlueprintPure, Category="Readiness") bool IsTransitioning() const;
    /** 0..1 through the current entry or exit transition; 1 when not transitioning. */
    UFUNCTION(BlueprintPure, Category="Readiness") float GetTransitionProgress() const;
    UFUNCTION(BlueprintPure, Category="Readiness") bool UsesCombatLocomotion() const;
    UFUNCTION(BlueprintPure, Category="Readiness") float GetMovementMultiplier() const;
    bool RequestContextualAttack();
    bool RequestContextualGuard();
    void ReleaseGuard();
protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Function) override;
private:
    bool IsAlive() const;
    bool CanTransition() const;
    bool Queue(EDarkLandsReadinessRequest Request);
    void StartTransition(bool bEntering);
    void SetState(EDarkLandsReadinessState Next);
    void CompleteTransition();
    double TransitionStarted = 0;
    float TransitionDuration = 0;
    bool bGuardHeld = false;
};
