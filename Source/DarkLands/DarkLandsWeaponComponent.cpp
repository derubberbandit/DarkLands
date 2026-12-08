#include "DarkLandsWeaponComponent.h"
#include "DarkLandsWeaponDefinition.h"
#include "DarkLandsMeleeComponent.h"
#include "DarkLandsDefenseComponent.h"
#include "DarkLandsStaminaComponent.h"
#include "DarkLandsHealthComponent.h"
#include "DarkLandsCombatAnimationComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"

UDarkLandsWeaponComponent::UDarkLandsWeaponComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrototypeSword = TSoftObjectPtr<UDarkLandsWeaponDefinition>(FSoftObjectPath(TEXT("/Game/DarkLands/Weapons/DA_PrototypeSword.DA_PrototypeSword")));
}
void UDarkLandsWeaponComponent::BeginPlay()
{
    Super::BeginPlay();
    auto* Character = Cast<ACharacter>(GetOwner());
    if (!Character) return;
    WeaponMesh = NewObject<UStaticMeshComponent>(GetOwner(), TEXT("EquippedWeaponMesh"));
    GetOwner()->AddInstanceComponent(WeaponMesh);
    WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    WeaponMesh->SetGenerateOverlapEvents(false);
    WeaponMesh->SetCanEverAffectNavigation(false);
    WeaponMesh->SetupAttachment(Character->GetMesh());
    WeaponMesh->RegisterComponent();
    WeaponMesh->SetVisibility(false);
    CaptureUnarmed();
    if (auto* Ready = GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>())
        Ready->OnReadinessChanged.AddDynamic(this, &UDarkLandsWeaponComponent::ReadinessChanged);
    if (auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>())
    {
        Health->OnDeath.AddDynamic(this, &UDarkLandsWeaponComponent::HandleDeath);
        Health->OnReset.AddDynamic(this, &UDarkLandsWeaponComponent::HandleReset);
    }
}
void UDarkLandsWeaponComponent::CaptureUnarmed()
{
    auto* Melee = GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>();
    if (!Melee) return;
    if (!Unarmed) Unarmed = NewObject<UDarkLandsWeaponDefinition>(this);
    Unarmed->Damage = Melee->AttackDamage; Unarmed->Reach = Melee->Reach; Unarmed->StaggerDuration = Melee->StaggerDuration;
    Unarmed->WindupDuration = Melee->Windup.Duration; Unarmed->ActiveDuration = Melee->Active.Duration; Unarmed->RecoveryDuration = Melee->Recovery.Duration;
    Unarmed->AttackAnimation = Melee->AttackAnimation;
    Unarmed->DamageWindowStart = Melee->DamageWindowStart; Unarmed->DamageWindowEnd = Melee->DamageWindowEnd;
    bUnarmedPhaseTiming = Melee->bUsePhaseTiming;
    UnarmedStart = Melee->AnimationStartTime; UnarmedEnd = Melee->AnimationEndTime; UnarmedPlayRate = Melee->AttackPlayRate;
    if (auto* Stamina = GetOwner()->FindComponentByClass<UDarkLandsStaminaComponent>()) Unarmed->StaminaCost = Stamina->AttackCost;
    if (auto* Ready = GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>())
    {
        Unarmed->ReadyPose = Ready->FightingPose;
        Unarmed->DrawDuration = Ready->EntryDuration; Unarmed->SheatheDuration = Ready->ExitDuration;
    }
    if (auto* Presentation = GetOwner()->FindComponentByClass<UDarkLandsCombatAnimationComponent>())
    {
        Unarmed->Guard = Presentation->Guard; Unarmed->Parry = Presentation->Parry; Unarmed->ParrySuccess = Presentation->ParrySuccess;
        Unarmed->Hit = Presentation->Hit; Unarmed->Death = Presentation->Death;
    }
}
bool UDarkLandsWeaponComponent::CanSwitchWeapon() const
{
    if (!Unarmed || !WeaponMesh) return false;
    const auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>();
    const auto* Melee = GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>();
    const auto* Defense = GetOwner()->FindComponentByClass<UDarkLandsDefenseComponent>();
    const auto* Ready = GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>();
    return Health && Health->IsAlive() && Melee && !Melee->IsAttacking() && !Melee->HasBufferedAttack() && Melee->GetParryRecoveryRemaining() <= 0.f
        && (!Defense || Defense->State == EDarkLandsDefenseState::Neutral)
        && (!Ready || (!Ready->IsTransitioning() && Ready->PendingRequest == EDarkLandsReadinessRequest::None));
}
bool UDarkLandsWeaponComponent::EquipSword() { auto* Sword = PrototypeSword.LoadSynchronous(); return Sword && EquipWeapon(Sword); }
bool UDarkLandsWeaponComponent::EquipUnarmed() { return EquipWeapon(nullptr); }
bool UDarkLandsWeaponComponent::EquipWeapon(UDarkLandsWeaponDefinition* Weapon)
{
    if (!CanSwitchWeapon()) return false;
    if (Weapon == CurrentWeapon) return true;
    auto* Character = Cast<ACharacter>(GetOwner());
    if (Weapon && (!Weapon->Mesh || !Weapon->AttackAnimation || !Weapon->ReadyPose || !Character
        || !Character->GetMesh()->DoesSocketExist(Weapon->HandSocket) || !Character->GetMesh()->DoesSocketExist(Weapon->CarrySocket))) return false;
    if (!CurrentWeapon) CaptureUnarmed(); // Preserve live Blueprint/development tuning before the first equip.
    ApplyWeapon(Weapon);
    if (auto* Presentation = GetOwner()->FindComponentByClass<UDarkLandsCombatAnimationComponent>()) Presentation->PrepareAttack();
    return true;
}
void UDarkLandsWeaponComponent::ApplyWeapon(UDarkLandsWeaponDefinition* Weapon)
{
    const auto* Config = Weapon ? Weapon : Unarmed.Get();
    auto* Melee = GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>();
    if (!Config || !Melee) return;
    CurrentWeapon = Weapon;
    Melee->AttackDamage = Config->Damage; Melee->Reach = Config->Reach; Melee->StaggerDuration = Config->StaggerDuration;
    Melee->Windup.Duration = Config->WindupDuration; Melee->Active.Duration = Config->ActiveDuration; Melee->Recovery.Duration = Config->RecoveryDuration;
    Melee->AttackAnimation = Config->AttackAnimation;
    Melee->DamageWindowStart = Config->DamageWindowStart; Melee->DamageWindowEnd = Config->DamageWindowEnd;
    Melee->bUsePhaseTiming = Weapon ? true : bUnarmedPhaseTiming;
    Melee->AnimationStartTime = Weapon ? 0.f : UnarmedStart; Melee->AnimationEndTime = Weapon ? 0.f : UnarmedEnd; Melee->AttackPlayRate = Weapon ? 1.f : UnarmedPlayRate;
    if (auto* Stamina = GetOwner()->FindComponentByClass<UDarkLandsStaminaComponent>()) Stamina->AttackCost = Config->StaminaCost;
    if (auto* Ready = GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>())
    {
        Ready->FightingPose = Config->ReadyPose;
        Ready->EntryAnimation = Config->DrawAnimation; Ready->ExitAnimation = Config->SheatheAnimation;
        Ready->EntryDuration = Config->DrawAnimation ? Config->DrawDuration : Unarmed->DrawDuration;
        Ready->ExitDuration = Config->SheatheAnimation ? Config->SheatheDuration : Unarmed->SheatheDuration;
    }
    if (auto* Presentation = GetOwner()->FindComponentByClass<UDarkLandsCombatAnimationComponent>())
    {
        auto Pick = [Weapon](UAnimSequence* Override, UAnimSequence* Default) { return Weapon && Override ? Override : Default; };
        Presentation->Guard = Pick(Weapon ? Weapon->Guard.Get() : nullptr, Unarmed->Guard);
        Presentation->Parry = Pick(Weapon ? Weapon->Parry.Get() : nullptr, Unarmed->Parry);
        Presentation->ParrySuccess = Pick(Weapon ? Weapon->ParrySuccess.Get() : nullptr, Unarmed->ParrySuccess);
        Presentation->Hit = Pick(Weapon ? Weapon->Hit.Get() : nullptr, Unarmed->Hit);
        Presentation->Death = Pick(Weapon ? Weapon->Death.Get() : nullptr, Unarmed->Death);
    }
    WeaponMesh->SetStaticMesh(Weapon ? Weapon->Mesh.Get() : nullptr);
    UpdateAttachment();
}
void UDarkLandsWeaponComponent::UpdateAttachment()
{
    if (!WeaponMesh) return;
    const auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>();
    const bool bVisible = CurrentWeapon && Health && Health->IsAlive();
    WeaponMesh->SetVisibility(bVisible);
    if (!bVisible) return;
    auto* Character = Cast<ACharacter>(GetOwner());
    const auto* Ready = GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>();
    // Draw at entry start; retain the hand attachment during lowering and stow at exploration.
    bool bInHand = Ready && (!Ready->bEnabled || Ready->State != EDarkLandsReadinessState::Exploration);
    // With draw/sheathe clips the weapon changes hands mid-transition, when the hand reaches the hip.
    if (Ready && Ready->bEnabled && Ready->State == EDarkLandsReadinessState::EnteringReadiness && CurrentWeapon->DrawAnimation)
        bInHand = Ready->GetTransitionProgress() >= CurrentWeapon->DrawGrabFraction;
    if (Ready && Ready->bEnabled && Ready->State == EDarkLandsReadinessState::LeavingReadiness && CurrentWeapon->SheatheAnimation)
        bInHand = Ready->GetTransitionProgress() < CurrentWeapon->SheatheReleaseFraction;
    WeaponMesh->AttachToComponent(Character->GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale,
        bInHand ? CurrentWeapon->HandSocket : CurrentWeapon->CarrySocket);
    WeaponMesh->SetRelativeTransform(bInHand ? CurrentWeapon->HandTransform : CurrentWeapon->CarryTransform);
}
void UDarkLandsWeaponComponent::ReadinessChanged(EDarkLandsReadinessState Previous, EDarkLandsReadinessState Current) { UpdateAttachment(); }
void UDarkLandsWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime, TickType, TickFunction);
    if (const auto* Ready = GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>(); Ready && Ready->IsTransitioning()) UpdateAttachment();
}
void UDarkLandsWeaponComponent::HandleDeath() { UpdateAttachment(); }
void UDarkLandsWeaponComponent::HandleReset() { ApplyWeapon(nullptr); }
