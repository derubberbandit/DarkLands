#include "DarkLandsGaitComponent.h"
#include "DarkLandsStaminaComponent.h"
#include "DarkLandsMeleeComponent.h"
#include "DarkLandsDefenseComponent.h"
#include "DarkLandsHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

static const FName JogRestriction(TEXT("Jog"));

UDarkLandsGaitComponent::UDarkLandsGaitComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UDarkLandsGaitComponent::ToggleSprint()
{
    if (Gait == EDarkLandsGait::Exhausted) return;
    bSprintRequested = !bSprintRequested;
}

void UDarkLandsGaitComponent::ResetGait()
{
    bSprintRequested = false;
    Gait = EDarkLandsGait::Jog;
    if (auto* Stamina = GetOwner()->FindComponentByClass<UDarkLandsStaminaComponent>()) Stamina->SetRegenerationRestricted(JogRestriction, false);
}

void UDarkLandsGaitComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime, TickType, TickFunction);
    auto* Character = Cast<ACharacter>(GetOwner());
    auto* Movement = Character ? Character->GetCharacterMovement() : nullptr;
    auto* Stamina = GetOwner()->FindComponentByClass<UDarkLandsStaminaComponent>();
    if (!Movement || !Stamina || !Stamina->bEnabled) return;

    const bool bMoving = Movement->IsMovingOnGround() && Movement->Velocity.Size2D() > 10.f;
    if (Gait == EDarkLandsGait::Exhausted)
    {
        if (Stamina->CurrentStamina >= Stamina->MaxStamina - KINDA_SMALL_NUMBER) Gait = EDarkLandsGait::Jog;
    }
    else if (Stamina->CurrentStamina < 1.f)
    {
        Gait = EDarkLandsGait::Exhausted;
        bSprintRequested = false;
    }

    if (Gait != EDarkLandsGait::Exhausted)
    {
        // Fighting, guarding, dodging or stopping ends a sprint.
        const auto* Melee = GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>();
        const auto* Defense = GetOwner()->FindComponentByClass<UDarkLandsDefenseComponent>();
        const auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>();
        if ((Melee && Melee->IsAttacking()) || (Defense && Defense->State != EDarkLandsDefenseState::Neutral)
            || (Health && !Health->IsAlive()) || (Gait == EDarkLandsGait::Sprint && !bMoving))
            bSprintRequested = false;
        Gait = bSprintRequested ? EDarkLandsGait::Sprint : EDarkLandsGait::Jog;
    }

    if (Gait == EDarkLandsGait::Sprint && bMoving)
        Stamina->TryConsume(FMath::Min(SprintCostPerSecond * DeltaTime, Stamina->CurrentStamina), TEXT("Sprint"));
    Stamina->SetRegenerationRestricted(JogRestriction, bMoving && Gait != EDarkLandsGait::Exhausted);

    Movement->MaxWalkSpeed = Gait == EDarkLandsGait::Sprint ? SprintSpeed : Gait == EDarkLandsGait::Exhausted ? ExhaustedWalkSpeed : JogSpeed;
    if (auto* Mesh = Character->GetMesh())
        Mesh->GlobalAnimRateScale = (Gait == EDarkLandsGait::Sprint && bMoving) ? FMath::Max(1.f, Movement->Velocity.Size2D() / FastestClipSpeed) : 1.f;
}
