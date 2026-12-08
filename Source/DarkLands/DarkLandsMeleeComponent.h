#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DarkLandsMeleeComponent.generated.h"

class UAnimSequence;
class UAnimMontage;
class UAnimInstance;
class USoundBase;

UENUM(BlueprintType)
enum class EDarkLandsAttackPhase : uint8 { Neutral, Windup, Active, Recovery };

USTRUCT(BlueprintType)
struct FDarkLandsAttackPhaseTuning
{
    GENERATED_BODY()
    FDarkLandsAttackPhaseTuning() = default;
    FDarkLandsAttackPhaseTuning(float InDuration, float InMovement, float InYaw, bool InJump)
        : Duration(InDuration), MovementMultiplier(InMovement), YawSpeedLimit(InYaw), bAllowJump(InJump) {}
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.01")) float Duration = 0.3f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0")) float MovementMultiplier = 0.5f;
    /** Degrees/second; negative preserves the normal movement rotation rate. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float YawSpeedLimit = 180.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAllowJump = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDarkLandsConfirmedHit, AActor*, Target, float, Damage);

/** One authoritative attack timeline, optional input buffer and swept hit detection. */
UCLASS(ClassGroup=(DarkLands), meta=(BlueprintSpawnableComponent))
class DARKLANDS_API UDarkLandsMeleeComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UDarkLandsMeleeComponent();
    UFUNCTION(BlueprintCallable, Category="Combat") bool StartAttack();
    /** Input entry point; StartAttack remains unbuffered for AI and explicit calls. */
    UFUNCTION(BlueprintCallable, Category="Combat") bool RequestAttack();
    UFUNCTION(BlueprintCallable, Category="Combat") void CancelAttack();
    UFUNCTION(BlueprintCallable, Category="Combat") void ClearBufferedAttack() { BufferExpiresAt = -1.f; }
    void InterruptByParry(float RecoveryTime);
    UFUNCTION(BlueprintPure, Category="Combat") float GetParryRecoveryRemaining() const;
    UFUNCTION(BlueprintPure, Category="Combat") bool IsAttacking() const { return bAttacking; }
    UFUNCTION(BlueprintPure, Category="Combat") bool HasBufferedAttack() const;
    UFUNCTION(BlueprintPure, Category="Combat") float GetMovementMultiplier() const;
    UFUNCTION(BlueprintPure, Category="Combat") bool IsJumpAllowed() const;
    UFUNCTION(BlueprintPure, Category="Combat") bool IsInHitstop() const { return HitstopRemaining > 0.f; }
    float GetYawSpeedLimit() const;
    FRotator ConstrainFacing(const FRotator& Proposed) const;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Combat|State") EDarkLandsAttackPhase Phase = EDarkLandsAttackPhase::Neutral;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Combat|State") int32 AttackCount = 0;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Combat|State") int32 LastAttackHitCount = 0;
    UPROPERTY(BlueprintAssignable, Category="Combat") FDarkLandsConfirmedHit OnConfirmedHit;
    /** Player phases retime the existing animation segments. AI keeps its existing timing. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Phases") bool bUsePhaseTiming = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Phases") FDarkLandsAttackPhaseTuning Windup = FDarkLandsAttackPhaseTuning(0.30f,0.5f,180.f,false);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Phases") FDarkLandsAttackPhaseTuning Active = FDarkLandsAttackPhaseTuning(0.15f,0.f,0.f,false);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Phases") FDarkLandsAttackPhaseTuning Recovery = FDarkLandsAttackPhaseTuning(0.40f,0.5f,-1.f,true);
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Commitment") bool bRestrictMovement = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Commitment") bool bRestrictRotation = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Commitment") bool bCommitActiveDirection = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Commitment", meta=(ClampMin="0",ClampMax="90")) float MaximumWindupTurn = 60.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Input") bool bEnableInputBuffer = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Input", meta=(ClampMin="0",ClampMax="0.5")) float InputBufferDuration = 0.15f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Assist") bool bEnableSoftTargeting = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Assist", meta=(ClampMin="0",ClampMax="89")) float MaximumAssistAngle = 25.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Assist", meta=(ClampMin="0")) float AssistSearchDistance = 200.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Assist", meta=(ClampMin="0")) float AssistDistanceWeight = 0.15f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Combat|Assist") TWeakObjectPtr<AActor> AssistedTarget;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Combat|Assist") float AppliedAssistAngle = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Feedback") TObjectPtr<USoundBase> ImpactSound;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Feedback") TObjectPtr<USoundBase> SwingSound;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Feedback") bool bEnableHitstop = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Feedback", meta=(ClampMin="0",ClampMax="0.2")) float HitstopDuration = 0.04f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Debug") bool bShowPhaseDebug = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat", meta=(ClampMin="0")) float AttackDamage = 25.f;
    /** Seconds an enemy is staggered (attack interrupted) by a landed, unblocked hit. Zero keeps the ordinary flinch. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat", meta=(ClampMin="0")) float StaggerDuration = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Defense") bool bBlockable = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Defense") bool bParryable = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Defense") bool bBypassDodgeInvulnerability = false;
    /** Maximum outer reach of the swept sphere, measured from the owner's center. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Geometry", meta=(ClampMin="10")) float Reach = 150.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Geometry", meta=(ClampMin="1")) float SweepRadius = 30.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Geometry") float HeightOffset = 30.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation") TObjectPtr<UAnimSequence> AttackAnimation;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation") FName AttackSlot = TEXT("DefaultSlot");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation", meta=(ClampMin="0.01")) float AttackPlayRate = 1.f;
    /** Optional clip of an existing animation. Zero EndTime plays through its end. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation", meta=(ClampMin="0")) float AnimationStartTime = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Animation", meta=(ClampMin="0")) float AnimationEndTime = 0.f;
    /** Optional single intended target; unset preserves the player's multi-target swing. */
    UPROPERTY(BlueprintReadWrite, Category="Combat") TWeakObjectPtr<AActor> DamageTarget;
    /** Times are animation seconds, sampled from montage position (not wall clock). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Timing", meta=(ClampMin="0")) float DamageWindowStart = 0.32f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Timing", meta=(ClampMin="0")) float DamageWindowEnd = 0.50f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Timing", meta=(ClampMin="0.1")) float DebugAttackDuration = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat|Debug") bool bDrawDebug = true;
protected:
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void SweepAt(const FVector& Origin, const FQuat& Rotation);
    void FinishAttack(bool bAllowBuffered = false);
    void UpdatePhase(float Time);
    void ApplySoftTargeting();
    void ConfirmHit(AActor* Target, float Damage, const FVector& Position, bool bPlayImpact);
    const FDarkLandsAttackPhaseTuning* GetPhaseTuning() const;
    void DrawPhaseDebug() const;
    void MontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);
    void MontageEnded(UAnimMontage* Montage, bool bInterrupted);
    UPROPERTY(Transient) TObjectPtr<UAnimMontage> ActiveMontage;
    UPROPERTY(Transient) TObjectPtr<UAnimInstance> ActiveAnimInstance;
    TSet<TWeakObjectPtr<AActor>> HitActors;
    bool bAttacking = false;
    bool bSwingEmitted = false;
    float PreviousTime = 0.f;
    float Duration = 0.f;
    float WindowStart = 0.f;
    float WindowEnd = 0.f;
    float Elapsed = 0.f;
    float WatchdogDuration = 0.f;
    float BufferExpiresAt = -1.f;
    float ParryRecoveryUntil = 0.f;
    float HitstopRemaining = 0.f;
    bool bHitstopApplied = false;
    bool bDirectionCommitted = false;
    float AttackStartYaw = 0.f;
    FQuat CommittedRotation = FQuat::Identity;
    float RateWindup = 1.f;
    float RateActive = 1.f;
    float RateRecovery = 1.f;
    int32 CurrentHitCount = 0;
    FVector PreviousOrigin;
    FQuat PreviousRotation;
};
