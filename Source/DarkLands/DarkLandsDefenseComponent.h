#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DarkLandsDefenseComponent.generated.h"

class UDarkLandsMeleeComponent;
class UTextRenderComponent;
UENUM(BlueprintType)
enum class EDarkLandsDefenseState : uint8 { Neutral, GuardStartup, Parrying, Blocking, Dodging, DodgeRecovery, Dead };
UENUM(BlueprintType)
enum class EDarkLandsDefenseResult : uint8 { None, Hit, Block, Parry, Evade };

/** Player defense arbitration and mitigation; health remains owned by HealthComponent. */
UCLASS(ClassGroup=(DarkLands), meta=(BlueprintSpawnableComponent))
class DARKLANDS_API UDarkLandsDefenseComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UDarkLandsDefenseComponent();
    UFUNCTION(BlueprintCallable, Category="Defense") bool BeginGuard();
    UFUNCTION(BlueprintCallable, Category="Defense") void EndGuard();
    UFUNCTION(BlueprintCallable, Category="Defense") bool RequestDodge();
    UFUNCTION(BlueprintCallable, Category="Defense") void ClearDefense(bool bDead = false);
    UFUNCTION(BlueprintPure, Category="Defense") bool CanAttack() const;
    UFUNCTION(BlueprintPure, Category="Defense") bool IsInvulnerable() const;
    UFUNCTION(BlueprintPure, Category="Defense") bool IsParryWindowOpen() const;
    UFUNCTION(BlueprintPure, Category="Defense") float GetMovementMultiplier() const;
    bool IsDodging() const { return State == EDarkLandsDefenseState::Dodging; }
    bool IsJumpAllowed() const { return State == EDarkLandsDefenseState::Neutral; }
    float GetDodgeSpeed() const;
    float ResolveAttack(UDarkLandsMeleeComponent* Attack, float Damage, const FVector& AttackOrigin, const FVector& AttackDirection);

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Defense|State") EDarkLandsDefenseState State = EDarkLandsDefenseState::Neutral;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Defense|State") EDarkLandsDefenseResult LastResult = EDarkLandsDefenseResult::None;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Defense|State") float LastIncomingDamage = 0.f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Defense|State") float LastFinalDamage = 0.f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Defense|State") int32 ResolvedAttackCount = 0;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Defense|State") FVector DodgeDirection = FVector::ZeroVector;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Block", meta=(ClampMin="0",ClampMax="1")) float BlockDamageReduction = 0.70f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Block", meta=(ClampMin="0",ClampMax="360")) float FrontalArc = 120.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Block", meta=(ClampMin="0")) float BlockMovementMultiplier = 0.50f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Block", meta=(ClampMin="0")) float GuardStartupDelay = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Parry", meta=(ClampMin="0")) float ParryWindow = 0.18f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Parry", meta=(ClampMin="0",ClampMax="1")) float ParryDamageReduction = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Parry", meta=(ClampMin="0")) float AttackerRecovery = 0.65f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Parry", meta=(ClampMin="0")) float ParryMinimumInterval = 0.60f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Dodge", meta=(ClampMin="0")) float DodgeDistance = 180.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Dodge", meta=(ClampMin="0.01")) float DodgeDuration = 0.30f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Dodge", meta=(ClampMin="0")) float DodgeRecoveryDuration = 0.20f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Dodge", meta=(ClampMin="0")) float DodgeRecoveryMovementMultiplier = 0.50f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Dodge", meta=(ClampMin="0")) float InvulnerabilityDuration = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Dodge") bool bAvoidLedges = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Feedback") bool bShowFeedback = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Feedback", meta=(ClampMin="0")) float FeedbackDuration = 0.65f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Defense|Debug") bool bShowDebug = false;
protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    bool IsAlive() const;
    void RefreshState();
    void UpdateFeedback();
    UPROPERTY(Transient) TObjectPtr<UTextRenderComponent> Feedback;
    double GuardReadyAt = 0.f;
    double ParryEndsAt = -1.f;
    double NextParryAt = 0.f;
    double DodgeStartedAt = 0.f;
    double DodgeEndsAt = 0.f;
    double RecoveryEndsAt = 0.f;
    double FeedbackEndsAt = 0.f;
    bool bGuardPressed = false;
};
