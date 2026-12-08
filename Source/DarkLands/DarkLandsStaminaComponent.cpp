#include "DarkLandsStaminaComponent.h"
#include "DarkLandsHealthComponent.h"
#include "DarkLandsMeleeComponent.h"
#include "DarkLandsDefenseComponent.h"
#include "Engine/World.h"

namespace { float Nonnegative(float Value) { return FMath::IsFinite(Value) ? FMath::Max(0.f, Value) : 0.f; } }
UDarkLandsStaminaComponent::UDarkLandsStaminaComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}
void UDarkLandsStaminaComponent::BeginPlay()
{
    Super::BeginPlay();
    MaxStamina = Nonnegative(MaxStamina);
    SetCurrent(Nonnegative(InitialStamina));
    if (auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>())
    {
        Health->OnDeath.AddDynamic(this, &UDarkLandsStaminaComponent::HandleDeath);
        Health->OnReset.AddDynamic(this, &UDarkLandsStaminaComponent::ResetStamina);
    }
}
void UDarkLandsStaminaComponent::SetCurrent(float Amount)
{
    const float Previous = CurrentStamina;
    CurrentStamina = FMath::Clamp(Nonnegative(Amount), 0.f, Nonnegative(MaxStamina));
    if (Previous != CurrentStamina) OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
}
bool UDarkLandsStaminaComponent::CanAfford(float Amount) const
{
    return FMath::IsFinite(Amount) && Amount >= 0.f && (!bEnabled || Amount <= CurrentStamina);
}
bool UDarkLandsStaminaComponent::TryConsume(float Amount, FName Action)
{
    if (!FMath::IsFinite(Amount) || Amount < 0.f) return false;
    if (!CanAfford(Amount))
    {
        LastRefusedAction = Action;
        FeedbackUntil = GetWorld()->GetTimeSeconds() + Nonnegative(FeedbackDuration);
        OnInsufficientStamina.Broadcast(Action, Amount);
        return false;
    }
    if (bEnabled && Amount > 0.f)
    {
        LastExpenditure = GetWorld()->GetTimeSeconds();
        SetCurrent(CurrentStamina - Amount);
    }
    return true;
}
void UDarkLandsStaminaComponent::RestoreStamina(float Amount)
{
    if (FMath::IsFinite(Amount) && Amount > 0.f) SetCurrent(static_cast<float>(FMath::Min(static_cast<double>(CurrentStamina) + Amount, static_cast<double>(Nonnegative(MaxStamina)))));
}
void UDarkLandsStaminaComponent::SetMaximumStamina(float Amount)
{
    if (!FMath::IsFinite(Amount) || Amount < 0.f) return;
    MaxStamina = Amount;
    SetCurrent(CurrentStamina);
    OnStaminaChanged.Broadcast(CurrentStamina, MaxStamina);
}
void UDarkLandsStaminaComponent::ResetStamina()
{
    Restrictions.Reset();
    LastExpenditure = FeedbackUntil = -1.e20;
    LastRefusedAction = NAME_None;
    SetCurrent(MaxStamina);
}
void UDarkLandsStaminaComponent::HandleDeath()
{
    Restrictions.Reset();
    FeedbackUntil = -1.e20;
}
void UDarkLandsStaminaComponent::SetRegenerationRestricted(FName Reason, bool bRestricted)
{
    if (Reason.IsNone()) return;
    if (bRestricted) Restrictions.Add(Reason); else Restrictions.Remove(Reason);
}
bool UDarkLandsStaminaComponent::IsRegenerationRestricted() const
{
    if (const auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>(); Health && !Health->IsAlive()) return true;
    if (!Restrictions.IsEmpty()) return true;
    if (const auto* Melee = GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>(); bRestrictDuringAttack && Melee && Melee->IsAttacking()) return true;
    if (const auto* Defense = GetOwner()->FindComponentByClass<UDarkLandsDefenseComponent>())
    {
        const auto State = Defense->State;
        if (bRestrictDuringDodge && (State == EDarkLandsDefenseState::Dodging || State == EDarkLandsDefenseState::DodgeRecovery)) return true;
        if (bRestrictDuringGuard && (State == EDarkLandsDefenseState::GuardStartup || State == EDarkLandsDefenseState::Parrying || State == EDarkLandsDefenseState::Blocking)) return true;
    }
    return false;
}
bool UDarkLandsStaminaComponent::HasInsufficientFeedback() const
{
    return bEnabled && GetWorld() && GetWorld()->GetTimeSeconds() < FeedbackUntil;
}
float UDarkLandsStaminaComponent::GetBlockCost(float Damage) const
{
    return Nonnegative(BlockBaseCost) + Nonnegative(BlockDamageMultiplier) * Nonnegative(Damage);
}
void UDarkLandsStaminaComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime, TickType, TickFunction);
    if (!bEnabled || IsRegenerationRestricted()) return;
    // Integrate only the part of this frame after the expenditure delay expires.
    const double Now = GetWorld()->GetTimeSeconds();
    const float EligibleTime = static_cast<float>(FMath::Clamp(Now - LastExpenditure - Nonnegative(RegenerationDelay), 0.0, static_cast<double>(Nonnegative(DeltaTime))));
    RestoreStamina(Nonnegative(RegenerationRate) * EligibleTime);
}
