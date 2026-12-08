#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DarkLandsCombatAnimationComponent.generated.h"
class UAnimSequence;
class UAnimMontage;
class UAnimInstance;
enum class EDarkLandsEnemyState : uint8;

/** Presentation only. Combat components retain eligibility, damage and movement ownership. */
UCLASS(ClassGroup=(DarkLands), meta=(BlueprintSpawnableComponent))
class DARKLANDS_API UDarkLandsCombatAnimationComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UDarkLandsCombatAnimationComponent();
    UPROPERTY(EditAnywhere, Category="Combat Animation") TSubclassOf<UAnimInstance> CombatAnimClass;
    UPROPERTY(EditAnywhere, Category="Combat Animation") TObjectPtr<UAnimSequence> Guard;
    UPROPERTY(EditAnywhere, Category="Combat Animation") TObjectPtr<UAnimSequence> Parry;
    UPROPERTY(EditAnywhere, Category="Combat Animation") TObjectPtr<UAnimSequence> ParrySuccess;
    UPROPERTY(EditAnywhere, Category="Combat Animation") TObjectPtr<UAnimSequence> Parried;
    UPROPERTY(EditAnywhere, Category="Combat Animation") TObjectPtr<UAnimSequence> Hit;
    UPROPERTY(EditAnywhere, Category="Combat Animation") TObjectPtr<UAnimSequence> Death;
    UPROPERTY(EditAnywhere, Category="Combat Animation") TObjectPtr<UAnimSequence> DodgeForward;
    UPROPERTY(EditAnywhere, Category="Combat Animation") TObjectPtr<UAnimSequence> DodgeBackward;
    UPROPERTY(EditAnywhere, Category="Combat Animation") TObjectPtr<UAnimSequence> DodgeLeft;
    UPROPERTY(EditAnywhere, Category="Combat Animation") TObjectPtr<UAnimSequence> DodgeRight;
    UPROPERTY(EditAnywhere, Category="Combat Animation", meta=(ClampMin="0.01")) float BlendTime = .08f;
    UFUNCTION(BlueprintCallable, Category="Combat Animation") void ResetPresentation();
    void PrepareAttack();
    void EnemyStateChanged(EDarkLandsEnemyState State);
    void PlayDeath();
protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Function) override;
private:
    UAnimInstance* Anim() const;
    UAnimMontage* Play(UAnimSequence* Sequence, bool bUpper, float Duration, bool bLoop=false, bool bHold=false, float Start=0.f, float End=-1.f, float BlendIn=-1.f);
    void Stop(bool bUpper, float Blend);
    bool bEnemyGuard = false;
    UFUNCTION() void HealthChanged(float Current, float Delta);
    UPROPERTY(Transient) TObjectPtr<UAnimMontage> UpperMontage;
    UPROPERTY(Transient) TObjectPtr<UAnimMontage> BodyMontage;
    int32 LastDefenseState=-1;
    int32 LastResolved=0;
    double UpperUntil=0;
    bool bDead=false;
    bool bPlayingReadiness=false;
    int32 LastReadyState=-1;
};
