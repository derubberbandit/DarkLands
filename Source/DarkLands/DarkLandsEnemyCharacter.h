#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "DarkLandsEnemyCharacter.generated.h"

class UDarkLandsHealthComponent;
class UDarkLandsMeleeComponent;
class UTextRenderComponent;

UENUM(BlueprintType)
enum class EDarkLandsEnemyState : uint8
{
    Idle, Pursuing, AttackWindup, Attacking, AttackRecovery, Returning, Dead, Parried, Staggered, Blocking, Evading
};

/** Small local encounter state machine. Mesh/animation/attack geometry are replaceable. */
UCLASS(Blueprintable)
class DARKLANDS_API ADarkLandsEnemyCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    ADarkLandsEnemyCharacter();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Enemy") TObjectPtr<UDarkLandsHealthComponent> Health;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Enemy") TObjectPtr<UDarkLandsMeleeComponent> Melee;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Enemy") TObjectPtr<UTextRenderComponent> DebugText;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy") FString EnemyName = TEXT("WEAK ENEMY");
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy", meta=(ClampMin="1")) float MovementSpeed = 250.f;
    /** Speed while chasing a detected player (the run clip plays at about 600). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy", meta=(ClampMin="1")) float ChaseSpeed = 550.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI", meta=(ClampMin="0")) float DetectionRadius = 800.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI", meta=(ClampMin="1")) float MaximumPursuitDistance = 2000.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|AI") bool bReturnToSpawn = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Attack", meta=(ClampMin="10")) float AttackRange = 150.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Attack", meta=(ClampMin="0.05")) float WindupDuration = 0.8f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Attack", meta=(ClampMin="0.05")) float ActiveStrikeDuration = 0.25f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Attack", meta=(ClampMin="0")) float RecoveryDuration = 0.7f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Attack", meta=(ClampMin="0")) float AttackInterval = 2.5f;
    /** Chance to use the quick attack instead of the standard one. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Attack", meta=(ClampMin="0",ClampMax="1")) float QuickAttackChance = 0.35f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Attack", meta=(ClampMin="0.05")) float QuickWindupDuration = 0.4f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Attack", meta=(ClampMin="0")) float QuickDamageMultiplier = 0.6f;
    /** When the player starts a swing within ReactionRange, the enemy may block or sidestep (one roll per swing). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Defense", meta=(ClampMin="0")) float ReactionRange = 260.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Defense", meta=(ClampMin="0",ClampMax="1")) float BlockChance = 0.3f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Defense", meta=(ClampMin="0.05")) float BlockDuration = 0.9f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Defense", meta=(ClampMin="0",ClampMax="1")) float BlockDamageReduction = 0.75f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Defense", meta=(ClampMin="0",ClampMax="1")) float EvadeChance = 0.2f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Defense", meta=(ClampMin="0")) float EvadeDistance = 200.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Defense", meta=(ClampMin="0.05")) float EvadeDuration = 0.35f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Debug") bool bShowDebugText = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Enemy|Debug") bool bDrawDebugRanges = false;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Enemy|AI") EDarkLandsEnemyState State = EDarkLandsEnemyState::Idle;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Enemy|AI") FTransform SpawnTransform;
    UFUNCTION(BlueprintCallable, Category="Enemy") void ResetEnemy();
    void HandleParried();
    /** Interrupts any attack and holds the enemy in place for Duration seconds. */
    void Stagger(float Duration);
    float GetStaggerRemaining() const;
    /** Applies the enemy's guard to an incoming hit and returns the damage that gets through. */
    float ResolveIncomingHit(float Damage, const FVector& AttackOrigin);
    float GetCurrentWindup() const { return bQuickAttack ? QuickWindupDuration : WindupDuration; }
    bool IsQuickAttack() const { return bQuickAttack; }
    /** -1 left, +1 right, 0 backward. */
    int32 GetEvadeSide() const { return EvadeSide; }
protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void SetState(EDarkLandsEnemyState NewState);
    bool HasLineOfSight(APawn* Other) const;
    bool IsTargetValid() const;
    void BeginReturn();
    void StopNavigation();
    void NavigateTo(const FVector& Destination, float AcceptanceRadius);
    void FaceTarget();
    void BeginStrike();
    void RefreshFeedback();
    UFUNCTION() void HandleDeath();
    UFUNCTION() void HealthChanged(float Current, float Delta);
    float StaggerUntil = 0.f;
    void BeginWindup(bool bQuick);
    void ReactToTargetSwing();
    bool bQuickAttack = false;
    bool bSwingSeen = false;
    float BaseAttackDamage = 0.f;
    FVector EvadeDirection = FVector::ZeroVector;
    int32 EvadeSide = 0;
    TWeakObjectPtr<APawn> Target;
    FTransform LivingMeshTransform;
    float StateStarted = 0.f;
    float NextAttackTime = 0.f;
    float NextPathTime = 0.f;
    float HitFlashUntil = 0.f;
    float DetectionAllowedTime = 0.f;
};
