#include "DarkLandsEnemyCharacter.h"
#include "DarkLandsCombatAnimationComponent.h"
#include "DarkLandsCombatAudioComponent.h"
#include "DarkLandsHealthComponent.h"
#include "DarkLandsMeleeComponent.h"
#include "DarkLandsHitFeedbackComponent.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "DrawDebugHelpers.h"
#include "UObject/ConstructorHelpers.h"

ADarkLandsEnemyCharacter::ADarkLandsEnemyCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    AIControllerClass = AAIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    bUseControllerRotationYaw = false;
    GetCapsuleComponent()->InitCapsuleSize(35.f,90.f);
    GetCapsuleComponent()->SetCanEverAffectNavigation(false);
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0,500,0);
    GetCharacterMovement()->MaxWalkSpeed = MovementSpeed;
    // Path following must accelerate like player input, or the locomotion graph sees no acceleration and keeps idling.
    GetCharacterMovement()->GetNavMovementProperties()->bUseAccelerationForPaths = true;
    GetCharacterMovement()->MaxAcceleration = 1500.f;
    GetMesh()->SetCanEverAffectNavigation(false);
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    GetMesh()->SetRelativeLocation(FVector(0,0,-90));
    GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
    static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshAsset(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple"));
    static ConstructorHelpers::FClassFinder<UAnimInstance> AnimClass(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
    GetMesh()->SetSkeletalMesh(MeshAsset.Object);
    GetMesh()->SetAnimInstanceClass(AnimClass.Class);
    Health = CreateDefaultSubobject<UDarkLandsHealthComponent>(TEXT("Health"));
    CreateDefaultSubobject<UDarkLandsHitFeedbackComponent>(TEXT("HitFeedback"));
    CreateDefaultSubobject<UDarkLandsCombatAnimationComponent>(TEXT("CombatAnimation"));
    CreateDefaultSubobject<UDarkLandsCombatAudioComponent>(TEXT("CombatAudio"));
    Health->MaxHealth = 75.f;
    Melee = CreateDefaultSubobject<UDarkLandsMeleeComponent>(TEXT("Melee"));
    Melee->AttackDamage = 10.f;
    Melee->AnimationStartTime = 0.32f;
    Melee->AnimationEndTime = 0.50f;
    Melee->bDrawDebug = false;
    DebugText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("DebugText"));
    DebugText->SetupAttachment(GetRootComponent());
    DebugText->SetRelativeLocation(FVector(0,0,125));
    DebugText->SetHorizontalAlignment(EHTA_Center);
    DebugText->SetWorldSize(18.f);
    DebugText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ADarkLandsEnemyCharacter::BeginPlay()
{
    Super::BeginPlay();
    SpawnTransform = GetActorTransform();
    BaseAttackDamage = Melee->AttackDamage;
    LivingMeshTransform = GetMesh()->GetRelativeTransform();
    GetCharacterMovement()->MaxWalkSpeed = MovementSpeed;
    Health->OnDeath.AddDynamic(this, &ADarkLandsEnemyCharacter::HandleDeath);
    Health->OnHealthChanged.AddDynamic(this, &ADarkLandsEnemyCharacter::HealthChanged);
    if (!Health->IsAlive()) HandleDeath();
    else SetState(EDarkLandsEnemyState::Idle);
}

bool ADarkLandsEnemyCharacter::HasLineOfSight(APawn* Other) const
{
    if (!Other) return false;
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemySight), false, this);
    GetWorld()->LineTraceSingleByChannel(Hit, GetPawnViewLocation(), Other->GetPawnViewLocation(), ECC_Visibility, Params);
    return !Hit.bBlockingHit || Hit.GetActor() == Other;
}

bool ADarkLandsEnemyCharacter::IsTargetValid() const
{
    if (!Target.IsValid()) return false;
    const auto* TargetHealth = Target->FindComponentByClass<UDarkLandsHealthComponent>();
    return TargetHealth && TargetHealth->IsAlive()
        && FVector::Dist(Target->GetActorLocation(), SpawnTransform.GetLocation()) <= MaximumPursuitDistance
        && FVector::Dist(GetActorLocation(), SpawnTransform.GetLocation()) <= MaximumPursuitDistance;
}

void ADarkLandsEnemyCharacter::StopNavigation()
{
    if (auto* AI = Cast<AAIController>(GetController())) { AI->StopMovement(); AI->ClearFocus(EAIFocusPriority::Gameplay); }
    GetCharacterMovement()->StopMovementImmediately();
}

void ADarkLandsEnemyCharacter::NavigateTo(const FVector& Destination, float AcceptanceRadius)
{
    const float Now = GetWorld()->GetTimeSeconds();
    if (Now < NextPathTime) return;
    NextPathTime = Now + 0.35f;
    if (auto* AI = Cast<AAIController>(GetController()))
        AI->MoveToLocation(Destination, AcceptanceRadius, false, true, true, false, nullptr, false);
}

void ADarkLandsEnemyCharacter::SetState(EDarkLandsEnemyState NewState)
{
    State = NewState;
    StateStarted = GetWorld()->GetTimeSeconds();
    if(auto* Presentation=FindComponentByClass<UDarkLandsCombatAnimationComponent>()) Presentation->EnemyStateChanged(State);
    GetCharacterMovement()->bOrientRotationToMovement = State == EDarkLandsEnemyState::Pursuing || State == EDarkLandsEnemyState::Returning;
    GetCharacterMovement()->MaxWalkSpeed = State == EDarkLandsEnemyState::Pursuing ? ChaseSpeed : MovementSpeed;
    RefreshFeedback();
}

void ADarkLandsEnemyCharacter::FaceTarget()
{
    if (Target.IsValid())
    {
        const FVector Delta = Target->GetActorLocation() - GetActorLocation();
        SetActorRotation(FRotator(0,Delta.Rotation().Yaw,0));
    }
}

void ADarkLandsEnemyCharacter::BeginStrike()
{
    // Direction is fixed here. Neither navigation nor focus rotates the active strike.
    FaceTarget();
    Melee->DamageTarget = Target.Get();
    Melee->Reach = AttackRange;
    Melee->AttackDamage = BaseAttackDamage * (bQuickAttack ? QuickDamageMultiplier : 1.f);
    if (Melee->AttackAnimation)
    {
        Melee->AttackPlayRate = FMath::Max(0.01f, Melee->AnimationEndTime - Melee->AnimationStartTime) / FMath::Max(0.05f, ActiveStrikeDuration);
        Melee->DamageWindowStart = Melee->AnimationStartTime;
        Melee->DamageWindowEnd = Melee->AnimationEndTime;
    }
    else
    {
        Melee->DebugAttackDuration = FMath::Max(0.05f, ActiveStrikeDuration);
        Melee->DamageWindowStart = 0.f;
        Melee->DamageWindowEnd = Melee->DebugAttackDuration;
    }
    if (Melee->StartAttack()) SetState(EDarkLandsEnemyState::Attacking);
    else SetState(EDarkLandsEnemyState::AttackRecovery);
}

void ADarkLandsEnemyCharacter::BeginReturn()
{
    Melee->CancelAttack();
    Melee->DamageTarget.Reset();
    Target.Reset();
    StopNavigation();
    NextPathTime = 0.f;
    SetState(EDarkLandsEnemyState::Returning);
}

void ADarkLandsEnemyCharacter::HandleParried()
{
    if (!Health->IsAlive()) return;
    StopNavigation();
    Melee->DamageTarget.Reset();
    SetState(EDarkLandsEnemyState::Parried);
}

void ADarkLandsEnemyCharacter::Stagger(float Duration)
{
    if (!Health->IsAlive() || Duration <= 0.f) return;
    StopNavigation();
    Melee->CancelAttack();
    Melee->DamageTarget.Reset();
    StaggerUntil = GetWorld()->GetTimeSeconds() + Duration;
    SetState(EDarkLandsEnemyState::Staggered);
}

void ADarkLandsEnemyCharacter::BeginWindup(bool bQuick)
{
    StopNavigation();
    FaceTarget();
    bQuickAttack = bQuick;
    NextAttackTime = GetWorld()->GetTimeSeconds() + FMath::Max(0.f, AttackInterval);
    SetState(EDarkLandsEnemyState::AttackWindup);
}

void ADarkLandsEnemyCharacter::ReactToTargetSwing()
{
    const auto* TargetMelee = Target.IsValid() ? Target->FindComponentByClass<UDarkLandsMeleeComponent>() : nullptr;
    if (!TargetMelee || !TargetMelee->IsAttacking()) { bSwingSeen = false; return; }
    if (bSwingSeen) return;
    bSwingSeen = true; // One roll per player swing.
    // A wind-up can be abandoned to defend; a committed strike cannot.
    if (State != EDarkLandsEnemyState::Pursuing && State != EDarkLandsEnemyState::AttackRecovery && State != EDarkLandsEnemyState::AttackWindup) return;
    if (FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) > ReactionRange) return;
    const float Roll = FMath::FRand();
    if (Roll < BlockChance)
    {
        StopNavigation();
        FaceTarget();
        SetState(EDarkLandsEnemyState::Blocking);
    }
    else if (Roll < BlockChance + EvadeChance)
    {
        StopNavigation();
        FaceTarget();
        EvadeSide = FMath::RandRange(-1, 1);
        const FVector Back = -GetActorForwardVector();
        EvadeDirection = EvadeSide == 0 ? Back : (GetActorRightVector()*EvadeSide + Back*0.35f).GetSafeNormal2D();
        SetState(EDarkLandsEnemyState::Evading);
    }
}

float ADarkLandsEnemyCharacter::ResolveIncomingHit(float Damage, const FVector& AttackOrigin)
{
    if (State != EDarkLandsEnemyState::Blocking) return Damage;
    const FVector ToAttacker = (AttackOrigin - GetActorLocation()).GetSafeNormal2D();
    if (FVector::DotProduct(GetActorForwardVector(), ToAttacker) < 0.5f) return Damage; // Guard covers the front 120 degrees.
    return Damage * (1.f - BlockDamageReduction);
}

float ADarkLandsEnemyCharacter::GetStaggerRemaining() const { return FMath::Max(0.f, StaggerUntil - GetWorld()->GetTimeSeconds()); }

void ADarkLandsEnemyCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float Now = GetWorld()->GetTimeSeconds();
    if (State != EDarkLandsEnemyState::Dead)
    {
        if (State != EDarkLandsEnemyState::Idle && State != EDarkLandsEnemyState::Returning && !IsTargetValid()) BeginReturn();
        if (Target.IsValid()) ReactToTargetSwing();
        switch (State)
        {
        case EDarkLandsEnemyState::Idle:
            if (Now >= DetectionAllowedTime)
                if (APawn* Player = UGameplayStatics::GetPlayerPawn(this,0))
                    if (const auto* PlayerHealth = Player->FindComponentByClass<UDarkLandsHealthComponent>(); PlayerHealth && PlayerHealth->IsAlive())
                        if (FVector::Dist(GetActorLocation(), Player->GetActorLocation()) <= DetectionRadius && HasLineOfSight(Player))
                        { Target = Player; NextPathTime = 0.f; SetState(EDarkLandsEnemyState::Pursuing); }
            break;
        case EDarkLandsEnemyState::Pursuing:
            if (FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) <= AttackRange && HasLineOfSight(Target.Get()))
            {
                StopNavigation();
                if (Now >= NextAttackTime) BeginWindup(FMath::FRand() < QuickAttackChance);
            }
            else NavigateTo(Target->GetActorLocation(), FMath::Max(10.f, AttackRange*0.65f));
            break;
        case EDarkLandsEnemyState::AttackWindup:
            FaceTarget();
            if (Now - StateStarted >= FMath::Max(0.05f, GetCurrentWindup())) BeginStrike();
            break;
        case EDarkLandsEnemyState::Attacking:
            if (!Melee->IsAttacking()) SetState(EDarkLandsEnemyState::AttackRecovery);
            break;
        case EDarkLandsEnemyState::AttackRecovery:
            if (Now - StateStarted >= FMath::Max(0.f, RecoveryDuration)) { NextPathTime = 0.f; SetState(EDarkLandsEnemyState::Pursuing); }
            break;
        case EDarkLandsEnemyState::Parried:
            if (Melee->GetParryRecoveryRemaining() <= 0.f) { NextPathTime = 0.f; SetState(EDarkLandsEnemyState::Pursuing); }
            break;
        case EDarkLandsEnemyState::Staggered:
            if (Now >= StaggerUntil) { NextPathTime = 0.f; SetState(EDarkLandsEnemyState::Pursuing); }
            break;
        case EDarkLandsEnemyState::Blocking:
            FaceTarget();
            if (Now - StateStarted >= BlockDuration)
            {
                // Guarding a swing opens a quick counter when the player is still close.
                if (FVector::Dist2D(GetActorLocation(), Target->GetActorLocation()) <= AttackRange) BeginWindup(true);
                else { NextPathTime = 0.f; SetState(EDarkLandsEnemyState::Pursuing); }
            }
            break;
        case EDarkLandsEnemyState::Evading:
        {
            const FVector Step = EvadeDirection * (EvadeDistance / EvadeDuration) * DeltaSeconds;
            FHitResult Ground;
            const FVector Probe = GetActorLocation() + Step + EvadeDirection*40.f;
            FCollisionQueryParams Params(SCENE_QUERY_STAT(EnemyEvade), false, this);
            if (GetWorld()->LineTraceSingleByChannel(Ground, Probe, Probe - FVector(0,0,180), ECC_Visibility, Params))
                AddActorWorldOffset(Step, true); // Stop at walls and ledges.
            FaceTarget();
            if (Now - StateStarted >= EvadeDuration) { NextPathTime = 0.f; SetState(EDarkLandsEnemyState::Pursuing); }
            break;
        }
        case EDarkLandsEnemyState::Returning:
            if (!bReturnToSpawn || FVector::Dist2D(GetActorLocation(), SpawnTransform.GetLocation()) < 50.f)
            { StopNavigation(); SetActorRotation(SpawnTransform.Rotator()); DetectionAllowedTime = Now+0.5f; SetState(EDarkLandsEnemyState::Idle); }
            else NavigateTo(SpawnTransform.GetLocation(), 25.f);
            break;
        default: break;
        }
    }
    RefreshFeedback();
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    if (bDrawDebugRanges && State != EDarkLandsEnemyState::Dead)
    {
        DrawDebugCircle(GetWorld(), GetActorLocation(), DetectionRadius, 48, FColor::Green, false, 0.f, 0, 1.f, FVector::ForwardVector, FVector::RightVector, false);
        DrawDebugCircle(GetWorld(), SpawnTransform.GetLocation(), MaximumPursuitDistance, 64, FColor::Purple, false, 0.f, 0, 1.f, FVector::ForwardVector, FVector::RightVector, false);
        DrawDebugDirectionalArrow(GetWorld(), GetActorLocation(), GetActorLocation()+GetActorForwardVector()*AttackRange, 20.f, FColor::Red, false, 0.f, 0, 2.f);
    }
#endif
}

void ADarkLandsEnemyCharacter::HandleDeath()
{
    if (State == EDarkLandsEnemyState::Dead) return;
    StopNavigation();
    Melee->CancelAttack();
    Melee->DamageTarget.Reset();
    Target.Reset();
    GetCharacterMovement()->DisableMovement();
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    // Death presentation is started by SetState after gameplay cancellation.
    SetState(EDarkLandsEnemyState::Dead);
}

void ADarkLandsEnemyCharacter::HealthChanged(float, float Delta)
{
    if (Delta < 0.f) HitFlashUntil = GetWorld()->GetTimeSeconds()+0.2f;
    RefreshFeedback();
}

void ADarkLandsEnemyCharacter::RefreshFeedback()
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    DebugText->SetVisibility(bShowDebugText);
    const TCHAR* Phase = TEXT("IDLE");
    FColor Color = FColor::White;
    switch (State)
    {
    case EDarkLandsEnemyState::Pursuing: Phase=TEXT("PURSUING"); break;
    case EDarkLandsEnemyState::AttackWindup:
        if (bQuickAttack) { Phase=TEXT("QUICK STRIKE!"); Color=FColor::Magenta; }
        else { Phase=TEXT("WIND-UP — MOVE AWAY"); Color=FColor::Yellow; }
        break;
    case EDarkLandsEnemyState::Blocking: Phase=TEXT("BLOCKING"); Color=FColor(120,170,255); break;
    case EDarkLandsEnemyState::Evading: Phase=TEXT("SIDESTEP"); Color=FColor(120,170,255); break;
    case EDarkLandsEnemyState::Attacking: Phase=TEXT("STRIKE"); Color=FColor::Red; break;
    case EDarkLandsEnemyState::AttackRecovery: Phase=TEXT("RECOVERY"); Color=FColor::Cyan; break;
    case EDarkLandsEnemyState::Returning: Phase=TEXT("RETURNING"); break;
    case EDarkLandsEnemyState::Dead: Phase=TEXT("DEFEATED"); Color=FColor::Red; break;
    case EDarkLandsEnemyState::Parried: Phase=TEXT("PARRIED — COUNTER WINDOW"); Color=FColor::Green; break;
    case EDarkLandsEnemyState::Staggered: Phase=TEXT("STAGGERED"); Color=FColor::Orange; break;
    default:break;
    }
    if (Health->IsAlive() && GetWorld()->GetTimeSeconds() < HitFlashUntil) Color=FColor::Orange;
    DebugText->SetTextRenderColor(Color);
    DebugText->SetText(FText::FromString(FString::Printf(TEXT("%s\n%.0f / %.0f\n%s"), *EnemyName, Health->CurrentHealth, Health->MaxHealth, Phase)));
    if (auto* Camera = UGameplayStatics::GetPlayerCameraManager(this,0))
        DebugText->SetWorldRotation((Camera->GetCameraLocation()-DebugText->GetComponentLocation()).Rotation());
#else
    DebugText->SetVisibility(false);
#endif
}

void ADarkLandsEnemyCharacter::ResetEnemy()
{
    if(auto* Presentation=FindComponentByClass<UDarkLandsCombatAnimationComponent>()) Presentation->ResetPresentation();
    StopNavigation();
    Melee->CancelAttack();
    Melee->DamageTarget.Reset();
    Target.Reset();
    SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
    GetMesh()->SetRelativeTransform(LivingMeshTransform);
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    GetCharacterMovement()->MaxWalkSpeed = MovementSpeed;
    Health->ResetHealth();
    Melee->AttackDamage = BaseAttackDamage;
    bQuickAttack = bSwingSeen = false;
    NextPathTime = NextAttackTime = HitFlashUntil = 0.f;
    DetectionAllowedTime = GetWorld()->GetTimeSeconds()+0.5f;
    SetState(EDarkLandsEnemyState::Idle);
}

void ADarkLandsEnemyCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    Melee->CancelAttack();
    Super::EndPlay(Reason);
}
