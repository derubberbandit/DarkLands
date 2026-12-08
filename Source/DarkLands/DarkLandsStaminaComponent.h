#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DarkLandsStaminaComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDarkLandsStaminaChanged, float, Current, float, Maximum);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDarkLandsStaminaRefused, FName, Action, float, Required);

/** Optional owner resource. Combat actors without this component retain unrestricted actions. */
UCLASS(ClassGroup=(DarkLands), meta=(BlueprintSpawnableComponent))
class DARKLANDS_API UDarkLandsStaminaComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UDarkLandsStaminaComponent();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina") bool bEnabled = true;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stamina", meta=(ClampMin="0")) float MaxStamina = 100.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Stamina", meta=(ClampMin="0")) float InitialStamina = 100.f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Stamina") float CurrentStamina = 100.f;
    UPROPERTY(BlueprintAssignable, Category="Stamina") FDarkLandsStaminaChanged OnStaminaChanged;
    UPROPERTY(BlueprintAssignable, Category="Stamina") FDarkLandsStaminaRefused OnInsufficientStamina;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Regeneration", meta=(ClampMin="0")) float RegenerationRate = 20.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Regeneration", meta=(ClampMin="0")) float RegenerationDelay = 0.8f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Costs", meta=(ClampMin="0")) float AttackCost = 15.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Costs", meta=(ClampMin="0")) float DodgeCost = 20.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Costs", meta=(ClampMin="0")) float BlockBaseCost = 8.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Costs", meta=(ClampMin="0")) float BlockDamageMultiplier = 0.4f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Costs", meta=(ClampMin="0")) float ParryCost = 5.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Costs", meta=(ClampMin="0")) float JumpCost = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Feedback", meta=(ClampMin="0")) float FeedbackDuration = 0.8f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Regeneration") bool bRestrictDuringAttack = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Regeneration") bool bRestrictDuringGuard = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Regeneration") bool bRestrictDuringDodge = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Exhaustion") bool bDrainOnFailedBlock = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Stamina|Exhaustion") bool bExitGuardOnFailedBlock = true;
    UFUNCTION(BlueprintPure, Category="Stamina") bool CanAfford(float Amount) const;
    UFUNCTION(BlueprintCallable, Category="Stamina") bool TryConsume(float Amount, FName Action);
    UFUNCTION(BlueprintCallable, Category="Stamina") void RestoreStamina(float Amount);
    UFUNCTION(BlueprintCallable, Category="Stamina") void SetMaximumStamina(float Amount);
    UFUNCTION(BlueprintCallable, Category="Stamina") void ResetStamina();
    UFUNCTION(BlueprintCallable, Category="Stamina") void SetRegenerationRestricted(FName Reason, bool bRestricted);
    UFUNCTION(BlueprintPure, Category="Stamina") bool IsRegenerationRestricted() const;
    UFUNCTION(BlueprintPure, Category="Stamina") bool HasInsufficientFeedback() const;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Stamina|Feedback") FName LastRefusedAction;
    float GetBlockCost(float Damage) const;
protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
private:
    void SetCurrent(float Amount);
    UFUNCTION() void HandleDeath();
    TSet<FName> Restrictions;
    double LastExpenditure = -1.e20;
    double FeedbackUntil = -1.e20;
};
