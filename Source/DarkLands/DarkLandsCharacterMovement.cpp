#include "DarkLandsReadinessComponent.h"
#include "DarkLandsCharacterMovement.h"
#include "DarkLandsMeleeComponent.h"
#include "DarkLandsDefenseComponent.h"
#include "GameFramework/Character.h"

float UDarkLandsCharacterMovement::GetMaxSpeed() const
{
    float Base = Super::GetMaxSpeed();
    if (CharacterOwner && (IsMovingOnGround() || IsFalling()))
        if (const auto* Readiness = CharacterOwner->FindComponentByClass<UDarkLandsReadinessComponent>()) Base *= Readiness->GetMovementMultiplier();
    if (CharacterOwner && (IsMovingOnGround() || IsFalling()))
        if (const auto* Defense=CharacterOwner->FindComponentByClass<UDarkLandsDefenseComponent>())
        {
            if (Defense->IsDodging() && IsMovingOnGround()) return Defense->GetDodgeSpeed();
            Base *= Defense->GetMovementMultiplier();
        }
    if (CharacterOwner && (IsMovingOnGround() || IsFalling()))
        if (const auto* Melee = CharacterOwner->FindComponentByClass<UDarkLandsMeleeComponent>()) return Base * Melee->GetMovementMultiplier();
    return Base;
}

FRotator UDarkLandsCharacterMovement::GetDeltaRotation(float DeltaTime) const
{
    FRotator Result = Super::GetDeltaRotation(DeltaTime);
    if (CharacterOwner)
        if (const auto* Melee = CharacterOwner->FindComponentByClass<UDarkLandsMeleeComponent>())
            if (const float Limit = Melee->GetYawSpeedLimit(); Limit >= 0.f) Result.Yaw = FMath::Min(Result.Yaw, Limit * DeltaTime);
    return Result;
}

void UDarkLandsCharacterMovement::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
    Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
    if (CharacterOwner && (IsMovingOnGround() || IsFalling()))
        if (const auto* Melee = CharacterOwner->FindComponentByClass<UDarkLandsMeleeComponent>(); Melee && Melee->GetMovementMultiplier() <= 0.f)
        { Velocity.X = Velocity.Y = 0.f; Acceleration.X = Acceleration.Y = 0.f; }
}

void UDarkLandsCharacterMovement::PhysicsRotation(float DeltaTime)
{
    if (CharacterOwner)
        if (const auto* Defense=CharacterOwner->FindComponentByClass<UDarkLandsDefenseComponent>(); Defense && Defense->IsDodging()) return;
    const auto* Readiness = CharacterOwner ? CharacterOwner->FindComponentByClass<UDarkLandsReadinessComponent>() : nullptr;
    const auto* Melee = CharacterOwner ? CharacterOwner->FindComponentByClass<UDarkLandsMeleeComponent>() : nullptr;
    // Committed attacks keep the original windup/active/recovery facing path, including soft targeting.
    if (Readiness && Readiness->UsesCombatLocomotion() && CharacterOwner->Controller && (!Melee || (!Melee->IsAttacking() && Melee->GetParryRecoveryRemaining() <= 0.f)))
    {
        FRotator Facing = CharacterOwner->GetActorRotation();
        Facing.Yaw = FMath::FixedTurn(Facing.Yaw,CharacterOwner->GetControlRotation().Yaw,FMath::Max(0.f,Readiness->TurnRate)*DeltaTime);
        MoveUpdatedComponent(FVector::ZeroVector,Facing,true);
    }
    else Super::PhysicsRotation(DeltaTime);
    if (Melee) CharacterOwner->SetActorRotation(Melee->ConstrainFacing(CharacterOwner->GetActorRotation()));
}

void UDarkLandsCharacterMovement::CalcVelocity(float DeltaTime,float Friction,bool bFluid,float BrakingDeceleration)
{
    Super::CalcVelocity(DeltaTime,Friction,bFluid,BrakingDeceleration);
    if (CharacterOwner && IsMovingOnGround())
        if (const auto* Defense=CharacterOwner->FindComponentByClass<UDarkLandsDefenseComponent>(); Defense && Defense->IsDodging())
        {
            const FVector Travel=Defense->DodgeDirection*Defense->GetDodgeSpeed();
            Velocity.X=Travel.X; Velocity.Y=Travel.Y;
        }
}
bool UDarkLandsCharacterMovement::CanWalkOffLedges() const
{
    if (CharacterOwner)
        if (const auto* Defense=CharacterOwner->FindComponentByClass<UDarkLandsDefenseComponent>(); Defense && Defense->IsDodging() && Defense->bAvoidLedges) return false;
    return Super::CanWalkOffLedges();
}
