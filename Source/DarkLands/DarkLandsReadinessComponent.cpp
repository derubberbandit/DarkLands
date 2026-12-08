#include "DarkLandsReadinessComponent.h"
#include "DarkLandsHealthComponent.h"
#include "DarkLandsMeleeComponent.h"
#include "DarkLandsDefenseComponent.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

namespace { float SafeNonnegative(float Value) { return FMath::IsFinite(Value) ? FMath::Max(0.f,Value) : 0.f; } }
UDarkLandsReadinessComponent::UDarkLandsReadinessComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
    FightingPose = LoadObject<UAnimSequence>(nullptr,TEXT("/Game/DarkLands/Animations/Combat/Readiness/A_FightingIdle.A_FightingIdle"));
}
void UDarkLandsReadinessComponent::BeginPlay()
{
    Super::BeginPlay();
    ResetReadiness();
    if (auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>())
    {
        Health->OnDeath.AddDynamic(this,&UDarkLandsReadinessComponent::ResetReadiness);
        Health->OnReset.AddDynamic(this,&UDarkLandsReadinessComponent::ResetReadiness);
    }
    if (auto* Character = Cast<ACharacter>(GetOwner()))
    {
        Character->GetCharacterMovement()->AddTickPrerequisiteComponent(this);
    }
}
bool UDarkLandsReadinessComponent::IsAlive() const
{
    const auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>();
    return !Health || Health->IsAlive();
}
bool UDarkLandsReadinessComponent::CanUseCombat() const { return IsAlive() && (!bEnabled || State == EDarkLandsReadinessState::CombatReady); }
bool UDarkLandsReadinessComponent::IsTransitioning() const
{
    return bEnabled && (State == EDarkLandsReadinessState::EnteringReadiness || State == EDarkLandsReadinessState::LeavingReadiness);
}
bool UDarkLandsReadinessComponent::UsesCombatLocomotion() const { return bEnabled && IsAlive() && State == EDarkLandsReadinessState::CombatReady; }
bool UDarkLandsReadinessComponent::CanTransition() const
{
    if (!IsAlive()) return false;
    if (const auto* Melee = GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>(); Melee && (Melee->IsAttacking() || Melee->GetParryRecoveryRemaining() > 0.f)) return false;
    if (const auto* Defense = GetOwner()->FindComponentByClass<UDarkLandsDefenseComponent>(); Defense && Defense->State != EDarkLandsDefenseState::Neutral) return false;
    return true;
}
void UDarkLandsReadinessComponent::SetState(EDarkLandsReadinessState Next)
{
    if (State == Next) return;
    const auto Previous = State; State = Next;
    OnReadinessChanged.Broadcast(Previous,State);
}
void UDarkLandsReadinessComponent::ResetReadiness()
{
    PendingRequest = EDarkLandsReadinessRequest::None;
    bGuardHeld = false;
    PoseAlpha = 0.f;
    TransitionStarted = TransitionDuration = 0;
    SetState(EDarkLandsReadinessState::Exploration);
}
void UDarkLandsReadinessComponent::CancelTransition()
{
    if (IsTransitioning()) ResetReadiness();
}
void UDarkLandsReadinessComponent::StartTransition(bool bEntering)
{
    TransitionStarted = GetWorld()->GetTimeSeconds();
    TransitionDuration = SafeNonnegative(bEntering ? EntryDuration : ExitDuration);
    SetState(bEntering ? EDarkLandsReadinessState::EnteringReadiness : EDarkLandsReadinessState::LeavingReadiness);
    if (TransitionDuration <= 0.f) CompleteTransition();
}
bool UDarkLandsReadinessComponent::ToggleReadiness()
{
    if (!bEnabled || !bToggleEnabled || IsTransitioning() || !CanTransition()) return false;
    PendingRequest = EDarkLandsReadinessRequest::None;
    bGuardHeld = false;
    StartTransition(State == EDarkLandsReadinessState::Exploration);
    return true;
}
bool UDarkLandsReadinessComponent::Queue(EDarkLandsReadinessRequest Request)
{
    if (!bEnabled || !IsAlive() || State == EDarkLandsReadinessState::LeavingReadiness) return false;
    if (State != EDarkLandsReadinessState::Exploration && State != EDarkLandsReadinessState::EnteringReadiness) return false;
    if (State == EDarkLandsReadinessState::Exploration && !CanTransition()) return false;
    // One slot: the latest combat intent replaces the previous one; never an action chain.
    PendingRequest = Request;
    if (State == EDarkLandsReadinessState::Exploration) StartTransition(true);
    return true;
}
bool UDarkLandsReadinessComponent::RequestContextualAttack() { return bContextualAttack && Queue(EDarkLandsReadinessRequest::Attack); }
bool UDarkLandsReadinessComponent::RequestContextualGuard()
{
    if (!bContextualGuard) return false;
    bGuardHeld = true;
    if (Queue(EDarkLandsReadinessRequest::Guard)) return true;
    bGuardHeld = false;
    return false;
}
float UDarkLandsReadinessComponent::GetTransitionProgress() const
{
    if (!IsTransitioning()) return 1.f;
    return FMath::Clamp(static_cast<float>((GetWorld()->GetTimeSeconds()-TransitionStarted)/FMath::Max(.0001f,TransitionDuration)),0.f,1.f);
}
void UDarkLandsReadinessComponent::ReleaseGuard()
{
    bGuardHeld = false;
    if (PendingRequest == EDarkLandsReadinessRequest::Guard) PendingRequest = EDarkLandsReadinessRequest::None;
}
void UDarkLandsReadinessComponent::CompleteTransition()
{
    if (!bEnabled || !IsAlive()) { ResetReadiness(); return; }
    const bool bEntering = State == EDarkLandsReadinessState::EnteringReadiness;
    const auto Request = PendingRequest;
    PendingRequest = EDarkLandsReadinessRequest::None;
    PoseAlpha = bEntering ? 1.f : 0.f;
    SetState(bEntering ? EDarkLandsReadinessState::CombatReady : EDarkLandsReadinessState::Exploration);
    // Consume pending intent before callbacks. Normal action gates recheck health/defense/stamina.
    if (bEntering && CanUseCombat())
    {
        if (Request == EDarkLandsReadinessRequest::Attack)
        {
            if (auto* Melee = GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>()) Melee->RequestAttack();
        }
        else if (Request == EDarkLandsReadinessRequest::Guard && bGuardHeld)
        {
            if (auto* Defense = GetOwner()->FindComponentByClass<UDarkLandsDefenseComponent>()) Defense->BeginGuard();
        }
    }
    bGuardHeld = false;
}
void UDarkLandsReadinessComponent::TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Function)
{
    Super::TickComponent(Delta,Type,Function);
    if (!bEnabled || !IsAlive()) { if (State != EDarkLandsReadinessState::Exploration || PendingRequest != EDarkLandsReadinessRequest::None) ResetReadiness(); return; }
    if (!IsTransitioning()) return;
    const float Progress = FMath::Clamp(static_cast<float>((GetWorld()->GetTimeSeconds()-TransitionStarted)/FMath::Max(.0001f,TransitionDuration)),0.f,1.f);
    PoseAlpha = State == EDarkLandsReadinessState::EnteringReadiness ? Progress : 1.f-Progress;
    if (Progress >= 1.f) CompleteTransition();
}
float UDarkLandsReadinessComponent::GetMovementMultiplier() const
{
    if (!UsesCombatLocomotion()) return 1.f;
    const auto* Character = Cast<ACharacter>(GetOwner());
    if (!Character) return 1.f;
    FVector Direction = Character->GetCharacterMovement()->GetCurrentAcceleration().GetSafeNormal2D();
    if (Direction.IsNearlyZero()) Direction = Character->GetVelocity().GetSafeNormal2D();
    if (Direction.IsNearlyZero()) return SafeNonnegative(ForwardMultiplier);
    const float Forward = FVector::DotProduct(Direction,Character->GetActorForwardVector());
    const float Right = FVector::DotProduct(Direction,Character->GetActorRightVector());
    // Squared normalized direction weights interpolate cardinals without diagonal speed bonuses.
    return Forward*Forward*SafeNonnegative(Forward >= 0.f ? ForwardMultiplier : BackwardMultiplier) + Right*Right*SafeNonnegative(LateralMultiplier);
}
