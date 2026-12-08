#include "DarkLandsReadinessComponent.h"
#include "DarkLandsStaminaComponent.h"
#include "DarkLandsDefenseComponent.h"
#include "DarkLandsCombatAudioComponent.h"
#include "DarkLandsHealthComponent.h"
#include "DarkLandsMeleeComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/TextRenderComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

UDarkLandsDefenseComponent::UDarkLandsDefenseComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PrePhysics;
}
void UDarkLandsDefenseComponent::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Character = Cast<ACharacter>(GetOwner())) Character->GetCharacterMovement()->AddTickPrerequisiteComponent(this);
    Feedback = NewObject<UTextRenderComponent>(GetOwner());
    Feedback->SetupAttachment(GetOwner()->GetRootComponent());
    Feedback->SetRelativeLocation(FVector(0,0,130));
    Feedback->SetWorldSize(22.f);
    Feedback->SetHorizontalAlignment(EHTA_Center);
    Feedback->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Feedback->SetCanEverAffectNavigation(false);
    Feedback->RegisterComponent();
    Feedback->SetVisibility(false);
}
bool UDarkLandsDefenseComponent::IsAlive() const
{
    const auto* Health = GetOwner() ? GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>() : nullptr;
    return Health && Health->IsAlive();
}
bool UDarkLandsDefenseComponent::CanAttack() const { return State == EDarkLandsDefenseState::Neutral && IsAlive(); }
bool UDarkLandsDefenseComponent::IsParryWindowOpen() const
{
    return IsAlive() && State == EDarkLandsDefenseState::Parrying && GetWorld()->GetTimeSeconds() >= GuardReadyAt && GetWorld()->GetTimeSeconds() < ParryEndsAt;
}
bool UDarkLandsDefenseComponent::IsInvulnerable() const
{
    return IsAlive() && IsDodging() && GetWorld()->GetTimeSeconds() < FMath::Min(DodgeEndsAt,DodgeStartedAt + FMath::Max(0.f,InvulnerabilityDuration));
}
bool UDarkLandsDefenseComponent::BeginGuard()
{
    if (auto* Readiness = GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>(); Readiness && !Readiness->CanUseCombat()) return Readiness->RequestContextualGuard();
    if (bGuardPressed) return false;
    bGuardPressed = true; // Rejected presses are not queued behind an attack/dodge.
    RefreshState();
    auto* Melee = GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>();
    if (!CanAttack() || (Melee && (Melee->IsAttacking() || Melee->GetParryRecoveryRemaining() > 0.f))) return false;
    if (Melee) Melee->ClearBufferedAttack();
    const double Now = GetWorld()->GetTimeSeconds();
    GuardReadyAt = Now + FMath::Max(0.f,GuardStartupDelay);
    ParryEndsAt = -1.f;
    if (Now >= NextParryAt && ParryWindow > 0.f)
    {
        // Window starts at the press, not after startup. Long startup can consume it.
        ParryEndsAt = Now + ParryWindow;
        NextParryAt = Now + FMath::Max(FMath::Max(0.f,ParryMinimumInterval),ParryWindow);
    }
    State = EDarkLandsDefenseState::GuardStartup;
    RefreshState();
    return true;
}
void UDarkLandsDefenseComponent::EndGuard()
{
    if (auto* Readiness = GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>()) Readiness->ReleaseGuard();
    bGuardPressed = false;
    ParryEndsAt = -1.f;
    if (State == EDarkLandsDefenseState::GuardStartup || State == EDarkLandsDefenseState::Parrying || State == EDarkLandsDefenseState::Blocking) State = EDarkLandsDefenseState::Neutral;
}
bool UDarkLandsDefenseComponent::RequestDodge()
{
    if (const auto* Readiness = GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>(); Readiness && Readiness->IsTransitioning()) return false;
    RefreshState();
    auto* Character = Cast<ACharacter>(GetOwner());
    auto* Melee = GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>();
    if (!Character || !IsAlive() || !Character->GetCharacterMovement()->IsMovingOnGround()
        || IsDodging() || State == EDarkLandsDefenseState::DodgeRecovery
        || (Melee && (Melee->IsAttacking() || Melee->GetParryRecoveryRemaining() > 0.f))) return false;
    if (auto* Stamina = GetOwner()->FindComponentByClass<UDarkLandsStaminaComponent>(); Stamina && !Stamina->TryConsume(Stamina->DodgeCost, TEXT("Dodge"))) return false;
    FVector Direction = Character->GetPendingMovementInputVector();
    if (Direction.IsNearlyZero()) Direction = Character->GetLastMovementInputVector();
    Direction = Direction.GetSafeNormal2D();
    if (Direction.IsNearlyZero()) Direction = -Character->GetActorForwardVector().GetSafeNormal2D();
    EndGuard();
    if (Melee) Melee->ClearBufferedAttack();
    DodgeDirection = Direction;
    DodgeStartedAt = GetWorld()->GetTimeSeconds();
    DodgeEndsAt = DodgeStartedAt + FMath::Max(0.01f,DodgeDuration);
    RecoveryEndsAt = DodgeEndsAt + FMath::Max(0.f,DodgeRecoveryDuration);
    Character->GetCharacterMovement()->StopMovementImmediately();
    State = EDarkLandsDefenseState::Dodging;
    if (auto* Audio=GetOwner()->FindComponentByClass<UDarkLandsCombatAudioComponent>()) Audio->Emit(EDarkLandsAudioEvent::Dodge,GetOwner()->GetActorLocation());
    return true;
}
float UDarkLandsDefenseComponent::GetDodgeSpeed() const { return FMath::Max(0.f,DodgeDistance)/FMath::Max(0.01f,DodgeDuration); }
float UDarkLandsDefenseComponent::GetMovementMultiplier() const
{
    switch (State)
    {
    case EDarkLandsDefenseState::GuardStartup:
    case EDarkLandsDefenseState::Parrying:
    case EDarkLandsDefenseState::Blocking:return FMath::Max(0.f,BlockMovementMultiplier);
    case EDarkLandsDefenseState::DodgeRecovery:return FMath::Max(0.f,DodgeRecoveryMovementMultiplier);
    default:return 1.f;
    }
}
void UDarkLandsDefenseComponent::RefreshState()
{
    if (!IsAlive()) { if (State != EDarkLandsDefenseState::Dead) ClearDefense(true); return; }
    const double Now = GetWorld()->GetTimeSeconds();
    if (State == EDarkLandsDefenseState::GuardStartup || State == EDarkLandsDefenseState::Parrying || State == EDarkLandsDefenseState::Blocking)
        State = Now < GuardReadyAt ? EDarkLandsDefenseState::GuardStartup : Now < ParryEndsAt ? EDarkLandsDefenseState::Parrying : EDarkLandsDefenseState::Blocking;
    if (IsDodging())
    {
        auto* Character = Cast<ACharacter>(GetOwner());
        if (Now >= DodgeEndsAt || !Character || !Character->GetCharacterMovement()->IsMovingOnGround())
        {
            State = EDarkLandsDefenseState::DodgeRecovery;
            RecoveryEndsAt = Now + FMath::Max(0.f,DodgeRecoveryDuration);
            if (Character) { Character->GetCharacterMovement()->Velocity.X = 0.f; Character->GetCharacterMovement()->Velocity.Y = 0.f; }
        }
    }
    if (State == EDarkLandsDefenseState::DodgeRecovery && Now >= RecoveryEndsAt) State = EDarkLandsDefenseState::Neutral;
}
float UDarkLandsDefenseComponent::ResolveAttack(UDarkLandsMeleeComponent* Attack, float Damage, const FVector& AttackOrigin, const FVector& AttackDirection)
{
    if (!Attack || !Attack->IsAttacking() || !IsAlive() || !FMath::IsFinite(Damage) || Damage <= 0.f) return 0.f;
    RefreshState();
    LastIncomingDamage = LastFinalDamage = Damage;
    LastResult = EDarkLandsDefenseResult::Hit;
    ++ResolvedAttackCount;
    FVector ToAttacker = (AttackOrigin-GetOwner()->GetActorLocation()).GetSafeNormal2D();
    if (ToAttacker.IsNearlyZero()) ToAttacker = -AttackDirection.GetSafeNormal2D();
    const bool bInArc = !ToAttacker.IsNearlyZero() && FVector::DotProduct(GetOwner()->GetActorForwardVector().GetSafeNormal2D(),ToAttacker)
        >= FMath::Cos(FMath::DegreesToRadians(FMath::Clamp(FrontalArc,0.f,360.f)*0.5f));
    auto* Stamina = GetOwner()->FindComponentByClass<UDarkLandsStaminaComponent>();
    if (IsInvulnerable() && !Attack->bBypassDodgeInvulnerability)
    {
        LastResult = EDarkLandsDefenseResult::Evade;
        LastFinalDamage = 0.f;
    }
    else if (bInArc && Attack->bParryable && IsParryWindowOpen()
        && (!Stamina || Stamina->TryConsume(Stamina->ParryCost, TEXT("Parry"))))
    {
        LastResult = EDarkLandsDefenseResult::Parry;
        LastFinalDamage = Damage * (1.f-FMath::Clamp(ParryDamageReduction,0.f,1.f));
        ParryEndsAt = -1.f;
        State = EDarkLandsDefenseState::Blocking;
        Attack->InterruptByParry(FMath::Max(0.f,AttackerRecovery));
    }
    else if (bInArc && Attack->bBlockable && (State == EDarkLandsDefenseState::Blocking || IsParryWindowOpen()))
    {
        if (!Stamina || Stamina->TryConsume(Stamina->GetBlockCost(Damage), TEXT("Block")))
        {
            LastResult = EDarkLandsDefenseResult::Block;
            LastFinalDamage = Damage * (1.f-FMath::Clamp(BlockDamageReduction,0.f,1.f));
        }
        else
        {
            if (Stamina->bDrainOnFailedBlock) Stamina->TryConsume(Stamina->CurrentStamina, TEXT("Block"));
            if (Stamina->bExitGuardOnFailedBlock)
            {
                EndGuard();
                bGuardPressed = true; // Require release followed by a fresh press after exhaustion.
            }
        }
    }
    if (auto* Audio=GetOwner()->FindComponentByClass<UDarkLandsCombatAudioComponent>())
    {
        if (LastResult==EDarkLandsDefenseResult::Parry) Audio->Emit(EDarkLandsAudioEvent::Parry,GetOwner()->GetActorLocation());
        else if (LastResult==EDarkLandsDefenseResult::Block) Audio->Emit(EDarkLandsAudioEvent::Block,GetOwner()->GetActorLocation());
    }
    FeedbackEndsAt = GetWorld()->GetTimeSeconds()+FMath::Max(0.f,FeedbackDuration);
    UpdateFeedback();
    return LastFinalDamage;
}
void UDarkLandsDefenseComponent::ClearDefense(bool bDead)
{
    if (IsDodging())
        if (auto* Character = Cast<ACharacter>(GetOwner())) { Character->GetCharacterMovement()->Velocity.X=0.f; Character->GetCharacterMovement()->Velocity.Y=0.f; }
    State = bDead ? EDarkLandsDefenseState::Dead : EDarkLandsDefenseState::Neutral;
    bGuardPressed = false;
    GuardReadyAt = NextParryAt = DodgeStartedAt = DodgeEndsAt = RecoveryEndsAt = FeedbackEndsAt = 0.f;
    ParryEndsAt = -1.f;
    DodgeDirection = FVector::ZeroVector;
    LastResult = EDarkLandsDefenseResult::None;
    LastIncomingDamage = LastFinalDamage = 0.f;
    if (auto* Melee = GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>()) Melee->ClearBufferedAttack();
    if (Feedback) Feedback->SetVisibility(false);
}
void UDarkLandsDefenseComponent::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime,TickType,TickFunction);
    RefreshState();
    UpdateFeedback();
}
void UDarkLandsDefenseComponent::UpdateFeedback()
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    if (!Feedback) return;
    FString Label;
    FColor Color = FColor::Cyan;
    if (State == EDarkLandsDefenseState::GuardStartup) Label = TEXT("GUARD STARTUP");
    if (State == EDarkLandsDefenseState::Parrying) Label = TEXT("PARRY READY");
    if (State == EDarkLandsDefenseState::Blocking) { Label = TEXT("BLOCKING"); Color=FColor::Yellow; }
    if (IsDodging()) Label = IsInvulnerable() ? TEXT("DODGE — INVULNERABLE") : TEXT("DODGING");
    if (State == EDarkLandsDefenseState::DodgeRecovery) Label = TEXT("DODGE RECOVERY");
    if (GetWorld()->GetTimeSeconds() < FeedbackEndsAt && LastResult != EDarkLandsDefenseResult::Hit && LastResult != EDarkLandsDefenseResult::None)
    {
        Label += FString::Printf(TEXT("\n%s %.0f -> %.1f"),*StaticEnum<EDarkLandsDefenseResult>()->GetNameStringByValue(static_cast<int64>(LastResult)),LastIncomingDamage,LastFinalDamage);
        if (LastResult == EDarkLandsDefenseResult::Parry) Color=FColor::Green;
    }
    Feedback->SetVisibility(bShowFeedback && !Label.IsEmpty());
    Feedback->SetText(FText::FromString(Label));
    Feedback->SetTextRenderColor(Color);
    if (auto* Camera=UGameplayStatics::GetPlayerCameraManager(this,0)) Feedback->SetWorldRotation((Camera->GetCameraLocation()-Feedback->GetComponentLocation()).Rotation());
    if (bShowDebug)
    {
        const FVector Origin=GetOwner()->GetActorLocation()+FVector(0,0,20);
        const float Half=FMath::Clamp(FrontalArc,0.f,360.f)*0.5f;
        FVector Previous=Origin+GetOwner()->GetActorForwardVector().RotateAngleAxis(-Half,FVector::UpVector)*120.f;
        DrawDebugLine(GetWorld(),Origin,Previous,Color,false,0.f);
        for (int32 I=1;I<=24;++I)
        {
            const FVector Next=Origin+GetOwner()->GetActorForwardVector().RotateAngleAxis(-Half+2.f*Half*I/24.f,FVector::UpVector)*120.f;
            DrawDebugLine(GetWorld(),Previous,Next,Color,false,0.f);Previous=Next;
        }
        DrawDebugLine(GetWorld(),Origin,Previous,Color,false,0.f);
        DrawDebugString(GetWorld(),Origin+FVector(0,0,165),FString::Printf(TEXT("%s | parry %d | invulnerable %d\n%s %.1f -> %.1f"),*StaticEnum<EDarkLandsDefenseState>()->GetNameStringByValue(static_cast<int64>(State)),IsParryWindowOpen(),IsInvulnerable(),*StaticEnum<EDarkLandsDefenseResult>()->GetNameStringByValue(static_cast<int64>(LastResult)),LastIncomingDamage,LastFinalDamage),nullptr,Color,0.f,true);
    }
#endif
}
void UDarkLandsDefenseComponent::EndPlay(const EEndPlayReason::Type Reason) { ClearDefense(); Super::EndPlay(Reason); }
