#include "DarkLandsHealthComponent.h"
#include "GameFramework/Actor.h"

UDarkLandsHealthComponent::UDarkLandsHealthComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UDarkLandsHealthComponent::BeginPlay()
{
    Super::BeginPlay();
    ResetHealth();
    if (FMath::IsFinite(InitialHealth) && InitialHealth >= 0.f) ReceiveDamage(MaxHealth - FMath::Clamp(InitialHealth, 0.f, MaxHealth));
    GetOwner()->OnTakeAnyDamage.AddDynamic(this, &UDarkLandsHealthComponent::HandleAnyDamage);
}

void UDarkLandsHealthComponent::HandleAnyDamage(AActor*, float Damage, const UDamageType*, AController*, AActor*)
{
    ReceiveDamage(Damage);
}

void UDarkLandsHealthComponent::ReceiveDamage(float Amount)
{
    if (!IsAlive() || !FMath::IsFinite(Amount) || Amount <= 0.f) return;
    const float Previous = CurrentHealth;
    CurrentHealth = FMath::Clamp(CurrentHealth - Amount, 0.f, MaxHealth);
    // Commit the death before notifying listeners. Subsequent damage cannot kill again.
    const bool bDied = CurrentHealth == 0.f;
    OnHealthChanged.Broadcast(CurrentHealth, CurrentHealth - Previous);
    if (bDied) OnDeath.Broadcast();
}

void UDarkLandsHealthComponent::RestoreHealth(float Amount)
{
    if (!IsAlive() || !FMath::IsFinite(Amount) || Amount <= 0.f) return;
    const float Previous = CurrentHealth;
    CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.f, MaxHealth);
    if (CurrentHealth != Previous) OnHealthChanged.Broadcast(CurrentHealth, CurrentHealth - Previous);
}

void UDarkLandsHealthComponent::ResetHealth()
{
    MaxHealth = FMath::IsFinite(MaxHealth) ? FMath::Max(1.f, MaxHealth) : 100.f;
    const float Previous = CurrentHealth;
    CurrentHealth = MaxHealth;
    OnHealthChanged.Broadcast(CurrentHealth, CurrentHealth - Previous);
    OnReset.Broadcast();
}
