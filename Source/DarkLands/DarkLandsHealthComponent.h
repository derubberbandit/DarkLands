#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DarkLandsHealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDarkLandsHealthChanged, float, CurrentHealth, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDarkLandsDeath);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDarkLandsHealthReset);

/** Normal healing never resurrects. ResetHealth explicitly begins a new life. */
UCLASS(ClassGroup=(DarkLands), meta=(BlueprintSpawnableComponent))
class DARKLANDS_API UDarkLandsHealthComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UDarkLandsHealthComponent();
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Health", meta=(ClampMin="1")) float MaxHealth = 100.f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Health") float CurrentHealth = 100.f;
    /** Negative starts at maximum. ResetHealth always restores full health. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Health") float InitialHealth = -1.f;
    UPROPERTY(BlueprintAssignable, Category="Health") FDarkLandsHealthChanged OnHealthChanged;
    UPROPERTY(BlueprintAssignable, Category="Health") FDarkLandsDeath OnDeath;
    UPROPERTY(BlueprintAssignable, Category="Health") FDarkLandsHealthReset OnReset;
    UFUNCTION(BlueprintPure, Category="Health") bool IsAlive() const { return CurrentHealth > 0.f; }
    UFUNCTION(BlueprintCallable, Category="Health") void ReceiveDamage(float Amount);
    UFUNCTION(BlueprintCallable, Category="Health") void RestoreHealth(float Amount);
    UFUNCTION(BlueprintCallable, Category="Health") void ResetHealth();
protected:
    virtual void BeginPlay() override;
private:
    UFUNCTION() void HandleAnyDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType, AController* Instigator, AActor* Causer);
};
