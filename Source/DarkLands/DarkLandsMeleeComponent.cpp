#include "DarkLandsReadinessComponent.h"
#include "DarkLandsStaminaComponent.h"
#include "DarkLandsMeleeComponent.h"
#include "DarkLandsCombatAnimationComponent.h"
#include "DarkLandsCombatAudioComponent.h"
#include "DarkLandsHealthComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Sound/SoundBase.h"
#include "DarkLandsDefenseComponent.h"
#include "DarkLandsEnemyCharacter.h"

UDarkLandsMeleeComponent::UDarkLandsMeleeComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = true;
    PrimaryComponentTick.TickGroup = TG_PostPhysics;
    static ConstructorHelpers::FObjectFinder<UAnimSequence> Strike(TEXT("/Game/DarkLands/Animations/A_PrototypeStrike"));
    AttackAnimation = Strike.Object;
}

bool UDarkLandsMeleeComponent::StartAttack()
{
    if (bAttacking || !GetOwner() || !GetWorld()) return false;
    if (const auto* Readiness = GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>(); Readiness && !Readiness->CanUseCombat()) return false;
    if (GetParryRecoveryRemaining() > 0.f) return false;
    if (const auto* Defense=GetOwner()->FindComponentByClass<UDarkLandsDefenseComponent>(); Defense && !Defense->CanAttack()) { ClearBufferedAttack(); return false; }
    if (const auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>(); Health && !Health->IsAlive()) return false;
    if (auto* Stamina = GetOwner()->FindComponentByClass<UDarkLandsStaminaComponent>(); Stamina && !Stamina->TryConsume(Stamina->AttackCost, TEXT("Attack"))) { ClearBufferedAttack(); return false; }
    if(auto* Presentation=GetOwner()->FindComponentByClass<UDarkLandsCombatAnimationComponent>()) Presentation->PrepareAttack();
    bAttacking = true;
    bSwingEmitted = false;
    ++AttackCount;
    BufferExpiresAt = -1.f;
    HitstopRemaining = 0.f;
    bHitstopApplied = bDirectionCommitted = false;
    CurrentHitCount = 0;
    AssistedTarget.Reset();
    AppliedAssistAngle = 0.f;
    if (bEnableSoftTargeting) ApplySoftTargeting();
    AttackStartYaw = GetOwner()->GetActorRotation().Yaw;
    HitActors.Reset();
    Elapsed = PreviousTime = 0.f;
    PreviousOrigin = GetOwner()->GetActorLocation();
    PreviousRotation = GetOwner()->GetActorQuat();
    Duration = FMath::Max(0.1f, DebugAttackDuration);
    WatchdogDuration = Duration + 1.f;
    if (auto* Character = Cast<ACharacter>(GetOwner()))
    {
        ActiveAnimInstance = Character->GetMesh()->GetAnimInstance();
        if (ActiveAnimInstance && AttackAnimation)
        {
            const float Start = FMath::Clamp(AnimationStartTime, 0.f, FMath::Max(0.f, AttackAnimation->GetPlayLength()-0.01f));
            const float Rate = FMath::Max(0.01f, AttackPlayRate);
            ActiveMontage = ActiveAnimInstance->PlaySlotAnimationAsDynamicMontage(AttackAnimation, AttackSlot, 0.05f, 0.1f, Rate, 1, -1.f, Start);
            if (ActiveMontage)
            {
                Duration = ActiveMontage->GetPlayLength();
                if (AnimationEndTime > Start) Duration = FMath::Min(Duration, AnimationEndTime);
                PreviousTime = Start;
                WatchdogDuration = (Duration - Start) / Rate + 1.f;
                FOnMontageBlendingOutStarted Blend;
                Blend.BindUObject(this, &UDarkLandsMeleeComponent::MontageBlendingOut);
                ActiveAnimInstance->Montage_SetBlendingOutDelegate(Blend, ActiveMontage);
                FOnMontageEnded End;
                End.BindUObject(this, &UDarkLandsMeleeComponent::MontageEnded);
                ActiveAnimInstance->Montage_SetEndDelegate(End, ActiveMontage);
            }
        }
    }
    WindowStart = FMath::Clamp(DamageWindowStart, 0.f, Duration);
    WindowEnd = FMath::Clamp(DamageWindowEnd, WindowStart, Duration);
    if (bUsePhaseTiming)
    {
        if (ActiveMontage)
        {
            RateWindup = FMath::Max(0.01f, WindowStart - PreviousTime) / FMath::Max(0.01f, Windup.Duration);
            RateActive = FMath::Max(0.01f, WindowEnd - WindowStart) / FMath::Max(0.01f, Active.Duration);
            RateRecovery = FMath::Max(0.01f, Duration - WindowEnd) / FMath::Max(0.01f, Recovery.Duration);
        }
        else
        {
            WindowStart = FMath::Max(0.01f, Windup.Duration);
            WindowEnd = WindowStart + FMath::Max(0.01f, Active.Duration);
            Duration = WindowEnd + FMath::Max(0.01f, Recovery.Duration);
        }
        WatchdogDuration = FMath::Max(0.01f, Windup.Duration) + FMath::Max(0.01f, Active.Duration) + FMath::Max(0.01f, Recovery.Duration) + 1.f;
    }
    Phase = EDarkLandsAttackPhase::Neutral;
    UpdatePhase(PreviousTime);

    SetComponentTickEnabled(true);
    return true;
}

void UDarkLandsMeleeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime, TickType, TickFunction);
    DrawPhaseDebug();
    if (!HasBufferedAttack()) BufferExpiresAt = -1.f;
    if (!bAttacking) return;
    if (const auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>(); Health && !Health->IsAlive()) { CancelAttack(); return; }
    const auto* Character = Cast<ACharacter>(GetOwner());
    if (ActiveMontage && (!ActiveAnimInstance || !Character || Character->GetMesh()->GetAnimInstance() != ActiveAnimInstance)) { CancelAttack(); return; }
    if (HitstopRemaining > 0.f)
    {
        HitstopRemaining = FMath::Max(0.f, HitstopRemaining - DeltaTime);
        if (HitstopRemaining == 0.f && ActiveAnimInstance && ActiveMontage) ActiveAnimInstance->Montage_Resume(ActiveMontage);
        // Freeze only this attack's clock/montage; camera, movement physics and AI keep ticking.
        return;
    }
    Elapsed += DeltaTime;
    const float Time = FMath::Min(Duration, ActiveMontage ? ActiveAnimInstance->Montage_GetPosition(ActiveMontage) : Elapsed);
    UpdatePhase(Time);
    const FVector Origin = GetOwner()->GetActorLocation();
    const FQuat Rotation = GetOwner()->GetActorQuat();
    // Intersect the whole elapsed interval with the damage window. Even a frame
    // spanning both boundaries performs the hit query; no timer ordering races.
    if (Time >= WindowStart && PreviousTime <= WindowEnd && WindowEnd > WindowStart)
    {
        const float Span = FMath::Max(Time - PreviousTime, SMALL_NUMBER);
        const float A = FMath::Clamp((WindowStart - PreviousTime) / Span, 0.f, 1.f);
        const float B = FMath::Clamp((WindowEnd - PreviousTime) / Span, 0.f, 1.f);
        const float Travel = FVector::Dist(Origin, PreviousOrigin) + Reach * Rotation.AngularDistance(PreviousRotation);
        // A teleported owner must not sweep an entire level. Normal movement is
        // sampled every <=15 cm (including rotational tip travel).
        if (Travel > 480.f) { PreviousOrigin = Origin; PreviousRotation = Rotation; }
        const int32 Steps = FMath::Clamp(FMath::CeilToInt(Travel * (B-A) / 15.f), 1, 32);
        for (int32 I=0; I<=Steps; ++I)
        {
            const float Alpha = FMath::Lerp(A, B, float(I)/Steps);
            const FQuat SwingRotation = bUsePhaseTiming && bRestrictRotation && bCommitActiveDirection && bDirectionCommitted
                ? CommittedRotation : FQuat::Slerp(PreviousRotation, Rotation, Alpha);
            SweepAt(FMath::Lerp(PreviousOrigin, Origin, Alpha), SwingRotation);
            if (!bAttacking) return; // A parry may synchronously cancel this montage and sweep.
        }
    }
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    if (bDrawDebug && !ActiveMontage)
        DrawDebugDirectionalArrow(GetWorld(), Origin + FVector(0,0,40), Origin + Rotation.GetForwardVector()*Reach + FVector(0,0,40), 20.f, Time < WindowStart ? FColor::Yellow : FColor::Cyan, false, 0.f, 0, 3.f);
#endif
    PreviousTime = Time;
    PreviousOrigin = Origin;
    PreviousRotation = Rotation;
    if (Time >= Duration) FinishAttack(true);
    else if (Elapsed > WatchdogDuration) CancelAttack();
}

void UDarkLandsMeleeComponent::SweepAt(const FVector& Origin, const FQuat& Rotation)
{
    if (!bAttacking) return;
    const float OuterReach = FMath::Max(10.f, Reach);
    const float Radius = FMath::Clamp(SweepRadius, 1.f, OuterReach * 0.45f);
    const FVector Forward = Rotation.GetForwardVector();
    const FVector Center = Origin + FVector(0,0,HeightOffset);
    const FVector Start = Center + Forward * Radius;
    const FVector End = Center + Forward * (OuterReach - Radius);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(DarkLandsMelee), false, GetOwner());
    TArray<FHitResult> Hits;
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_Pawn);
    Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
    GetWorld()->SweepMultiByObjectType(Hits, Start, End, FQuat::Identity, Objects, FCollisionShape::MakeSphere(Radius), Params);
    for (const FHitResult& Hit : Hits)
    {
        AActor* Target = Hit.GetActor();
        if (!IsValid(Target) || Target == GetOwner() || HitActors.Contains(Target)) continue;
        if ((DamageTarget.IsValid() || DamageTarget.IsStale()) && DamageTarget.Get() != Target) continue;
        if (FVector::DotProduct(Target->GetActorLocation() - Origin, Forward) <= 0.f) continue;
        auto* Health = Target->FindComponentByClass<UDarkLandsHealthComponent>();
        if (!Health || !Health->IsAlive()) continue;
        FHitResult Obstacle;
        GetWorld()->LineTraceSingleByChannel(Obstacle, Center, Hit.ImpactPoint, ECC_Visibility, Params);
        if (Obstacle.bBlockingHit && Obstacle.GetActor() != Target) continue;
        HitActors.Add(Target);
        const float Before = Health->CurrentHealth;
        float FinalDamage = FMath::IsFinite(AttackDamage) ? FMath::Max(0.f,AttackDamage) : 0.f;
        bool bOrdinaryImpact = true;
        if (auto* Defense=Target->FindComponentByClass<UDarkLandsDefenseComponent>())
        {
            FinalDamage=Defense->ResolveAttack(this,FinalDamage,Origin,Forward);
            bOrdinaryImpact = Defense->LastResult == EDarkLandsDefenseResult::Hit;
        }
        else if (auto* GuardingEnemy = Cast<ADarkLandsEnemyCharacter>(Target))
        {
            const float Unblocked = FinalDamage;
            FinalDamage = GuardingEnemy->ResolveIncomingHit(FinalDamage, Origin);
            bOrdinaryImpact = FinalDamage >= Unblocked; // A blocked hit does not stagger.
        }
        if (FinalDamage > 0.f) UGameplayStatics::ApplyPointDamage(Target, FinalDamage, Forward, Hit, GetOwner()->GetInstigatorController(), GetOwner(), nullptr);
        if (!bAttacking) return; // No later target or delayed hit from an interrupted attack.
        if (Health->CurrentHealth < Before) ConfirmHit(Target, Before - Health->CurrentHealth, Hit.ImpactPoint, bOrdinaryImpact);
        if (bOrdinaryImpact && StaggerDuration > 0.f && Health->CurrentHealth < Before && Health->IsAlive())
            if (auto* Enemy = Cast<ADarkLandsEnemyCharacter>(Target)) Enemy->Stagger(StaggerDuration);
    }
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    if (bDrawDebug)
        DrawDebugCapsule(GetWorld(), (Start+End)*0.5f, FVector::Dist(Start,End)*0.5f+Radius, Radius, FQuat::FindBetweenNormals(FVector::UpVector, Forward), FColor::Cyan, false, 0.08f, 0, 1.5f);
#endif
}

void UDarkLandsMeleeComponent::MontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
    if (Montage == ActiveMontage && bInterrupted) FinishAttack();
}
void UDarkLandsMeleeComponent::MontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
    if (Montage == ActiveMontage) FinishAttack(!bInterrupted);
}
void UDarkLandsMeleeComponent::FinishAttack(bool bAllowBuffered)
{
    const bool bStartBuffered = bAllowBuffered && HasBufferedAttack();
    if (!bAllowBuffered)
        if (auto* Audio=GetOwner()->FindComponentByClass<UDarkLandsCombatAudioComponent>()) Audio->StopAttackAudio();
    auto* Anim = ActiveAnimInstance.Get();
    auto* Montage = ActiveMontage.Get();
    if (Anim && Montage && HitstopRemaining > 0.f) Anim->Montage_Resume(Montage);
    HitstopRemaining = 0.f;
    BufferExpiresAt = -1.f;
    LastAttackHitCount = CurrentHitCount;
    bAttacking = false;
    Phase = EDarkLandsAttackPhase::Neutral;
    bDirectionCommitted = false;
    ActiveMontage = nullptr;
    ActiveAnimInstance = nullptr;
    HitActors.Reset();
    if (Anim && Montage) Anim->Montage_Stop(0.1f, Montage);
    if (bStartBuffered) StartAttack();
}
void UDarkLandsMeleeComponent::CancelAttack()
{
    FinishAttack();
    ParryRecoveryUntil = 0.f;
    CurrentHitCount = LastAttackHitCount = 0;
    AssistedTarget.Reset();
    AppliedAssistAngle = 0.f;
}
void UDarkLandsMeleeComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    CancelAttack();
    Super::EndPlay(Reason);
}

bool UDarkLandsMeleeComponent::RequestAttack()
{
    if (auto* Readiness = GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>(); Readiness && !Readiness->CanUseCombat()) return Readiness->RequestContextualAttack();
    if (const auto* Defense=GetOwner()->FindComponentByClass<UDarkLandsDefenseComponent>(); Defense && !Defense->CanAttack()) { ClearBufferedAttack(); return false; }
    if (!bAttacking) return StartAttack();
    if (bEnableInputBuffer && InputBufferDuration > 0.f)
    {
        if (const auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>(); Health && !Health->IsAlive()) return false;
        BufferExpiresAt = GetWorld()->GetTimeSeconds() + FMath::Clamp(InputBufferDuration,0.f,0.5f);
        return true;
    }
    return false;
}

float UDarkLandsMeleeComponent::GetParryRecoveryRemaining() const
{
    return GetWorld() ? FMath::Max(0.f,ParryRecoveryUntil-GetWorld()->GetTimeSeconds()) : 0.f;
}
void UDarkLandsMeleeComponent::InterruptByParry(float RecoveryTime)
{
    CancelAttack();
    ParryRecoveryUntil = GetWorld()->GetTimeSeconds()+FMath::Max(0.f,RecoveryTime);
    if (auto* Enemy=Cast<ADarkLandsEnemyCharacter>(GetOwner())) Enemy->HandleParried();
}

bool UDarkLandsMeleeComponent::HasBufferedAttack() const
{
    return bEnableInputBuffer && GetWorld() && BufferExpiresAt >= GetWorld()->GetTimeSeconds();
}

const FDarkLandsAttackPhaseTuning* UDarkLandsMeleeComponent::GetPhaseTuning() const
{
    switch (Phase)
    {
    case EDarkLandsAttackPhase::Windup:return &Windup;
    case EDarkLandsAttackPhase::Active:return &Active;
    case EDarkLandsAttackPhase::Recovery:return &Recovery;
    default:return nullptr;
    }
}

float UDarkLandsMeleeComponent::GetMovementMultiplier() const
{
    const auto* Tuning = GetPhaseTuning();
    return bUsePhaseTiming && bRestrictMovement && Tuning ? FMath::Max(0.f,Tuning->MovementMultiplier) : 1.f;
}

float UDarkLandsMeleeComponent::GetYawSpeedLimit() const
{
    if (!bUsePhaseTiming || !bRestrictRotation) return -1.f;
    if (Phase == EDarkLandsAttackPhase::Active && bCommitActiveDirection) return 0.f;
    const auto* Tuning = GetPhaseTuning();
    return Tuning ? Tuning->YawSpeedLimit : -1.f;
}

bool UDarkLandsMeleeComponent::IsJumpAllowed() const
{
    const auto* Tuning = GetPhaseTuning();
    return !bUsePhaseTiming || !Tuning || Tuning->bAllowJump;
}

FRotator UDarkLandsMeleeComponent::ConstrainFacing(const FRotator& Proposed) const
{
    if (!bUsePhaseTiming || !bRestrictRotation) return Proposed;
    FRotator Result = Proposed;
    if (Phase == EDarkLandsAttackPhase::Active && bCommitActiveDirection && bDirectionCommitted) Result.Yaw = CommittedRotation.Rotator().Yaw;
    else if (Phase == EDarkLandsAttackPhase::Windup)
        Result.Yaw = AttackStartYaw + FMath::Clamp(FMath::FindDeltaAngleDegrees(AttackStartYaw,Proposed.Yaw), -FMath::Clamp(MaximumWindupTurn,0.f,90.f), FMath::Clamp(MaximumWindupTurn,0.f,90.f));
    return Result;
}

void UDarkLandsMeleeComponent::UpdatePhase(float Time)
{
    // Same montage/elapsed clock as the authoritative strike. Handles skipped phase boundaries.
    if (!bSwingEmitted && bAttacking && Time >= WindowStart)
    {
        bSwingEmitted = true;
        if (auto* Audio=GetOwner()->FindComponentByClass<UDarkLandsCombatAudioComponent>())
        {
            Audio->Emit(EDarkLandsAudioEvent::Swing,GetOwner()->GetActorLocation(),SwingSound);
            Audio->Emit(EDarkLandsAudioEvent::Exertion,GetOwner()->GetActorLocation());
        }
    }
    if (!bDirectionCommitted && Time >= WindowStart)
    {
        CommittedRotation = GetOwner()->GetActorQuat();
        bDirectionCommitted = true;
    }
    const EDarkLandsAttackPhase Next = Time < WindowStart ? EDarkLandsAttackPhase::Windup : Time < WindowEnd ? EDarkLandsAttackPhase::Active : EDarkLandsAttackPhase::Recovery;
    if (Next == Phase) return;
    Phase = Next;
    if (bUsePhaseTiming && ActiveMontage && ActiveAnimInstance)
        ActiveAnimInstance->Montage_SetPlayRate(ActiveMontage, Phase == EDarkLandsAttackPhase::Windup ? RateWindup : Phase == EDarkLandsAttackPhase::Active ? RateActive : RateRecovery);
    if (GetMovementMultiplier() <= 0.f)
        if (auto* Character = Cast<ACharacter>(GetOwner()))
        { Character->GetCharacterMovement()->Velocity.X = Character->GetCharacterMovement()->Velocity.Y = 0.f; }
}

void UDarkLandsMeleeComponent::ApplySoftTargeting()
{
    const FVector Origin = GetOwner()->GetActorLocation();
    const FVector Forward = GetOwner()->GetActorForwardVector().GetSafeNormal2D();
    const float MaxAngle = FMath::Clamp(MaximumAssistAngle,0.f,89.f);
    if (AssistSearchDistance <= 0.f || MaxAngle <= 0.f) return;
    FCollisionObjectQueryParams Objects;
    Objects.AddObjectTypesToQuery(ECC_Pawn); Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(AttackAssist), false, GetOwner());
    TArray<FOverlapResult> Overlaps;
    GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, Objects, FCollisionShape::MakeSphere(AssistSearchDistance), Params);
    float BestScore = BIG_NUMBER;
    for (const auto& Overlap : Overlaps)
    {
        AActor* Candidate = Overlap.GetActor();
        if (!IsValid(Candidate) || Candidate == GetOwner()) continue;
        const auto* Health = Candidate->FindComponentByClass<UDarkLandsHealthComponent>();
        if (!Health || !Health->IsAlive()) continue;
        const FVector Delta = Candidate->GetActorLocation() - Origin;
        if (Delta.Size() > AssistSearchDistance || Delta.SizeSquared2D() < 1.f) continue;
        const float Dot = FVector::DotProduct(Forward,Delta.GetSafeNormal2D());
        const float Angle = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(Dot,-1.f,1.f)));
        if (Dot <= 0.f || Angle > MaxAngle) continue;
        FHitResult Obstacle;
        GetWorld()->LineTraceSingleByChannel(Obstacle, Origin+FVector(0,0,HeightOffset), Candidate->GetActorLocation()+FVector(0,0,HeightOffset), ECC_Visibility, Params);
        if (Obstacle.bBlockingHit && Obstacle.GetActor() != Candidate) continue;
        const float Score = Angle/MaxAngle + FMath::Max(0.f,AssistDistanceWeight)*Delta.Size()/AssistSearchDistance;
        if (Score < BestScore) { BestScore=Score; AssistedTarget=Candidate; }
    }
    if (AssistedTarget.IsValid())
    {
        FRotator Facing = GetOwner()->GetActorRotation();
        const float Desired = (AssistedTarget->GetActorLocation()-Origin).Rotation().Yaw;
        AppliedAssistAngle = FMath::Clamp(FMath::FindDeltaAngleDegrees(Facing.Yaw,Desired),-MaxAngle,MaxAngle);
        Facing.Yaw += AppliedAssistAngle;
        GetOwner()->SetActorRotation(Facing);
    }
}

void UDarkLandsMeleeComponent::ConfirmHit(AActor* Target, float Damage, const FVector& Position, bool bPlayImpact)
{
    ++CurrentHitCount;
    if (bPlayImpact)
        if (auto* Audio=GetOwner()->FindComponentByClass<UDarkLandsCombatAudioComponent>()) Audio->Emit(EDarkLandsAudioEvent::Impact,Position,ImpactSound);
    OnConfirmedHit.Broadcast(Target,Damage);
    if (bAttacking && bEnableHitstop && !bHitstopApplied && HitstopDuration > 0.f)
    {
        bHitstopApplied = true;
        HitstopRemaining = FMath::Clamp(HitstopDuration,0.f,0.2f);
        if (ActiveAnimInstance && ActiveMontage) ActiveAnimInstance->Montage_Pause(ActiveMontage);
    }
}

void UDarkLandsMeleeComponent::DrawPhaseDebug() const
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    if (!bShowPhaseDebug || !GetOwner()) return;
    const FVector Origin = GetOwner()->GetActorLocation();
    const FColor Color = Phase == EDarkLandsAttackPhase::Active ? FColor::Red : FColor::Yellow;
    DrawDebugDirectionalArrow(GetWorld(), Origin+FVector(0,0,HeightOffset), Origin+GetOwner()->GetActorForwardVector()*Reach+FVector(0,0,HeightOffset),20.f,Color,false,0.f,0,2.f);
    const FString Name = StaticEnum<EDarkLandsAttackPhase>()->GetNameStringByValue(static_cast<int64>(Phase));
    DrawDebugString(GetWorld(),Origin+FVector(0,0,210),FString::Printf(TEXT("%s | move %.2f | buffer %s\nassist %s %.1f deg | %s %d | hitstop %s"),*Name,GetMovementMultiplier(),HasBufferedAttack()?TEXT("YES"):TEXT("no"),*GetNameSafe(AssistedTarget.Get()),AppliedAssistAngle,bAttacking?TEXT("hits"):TEXT("last hits"),bAttacking?CurrentHitCount:LastAttackHitCount,IsInHitstop()?TEXT("YES"):TEXT("no")),nullptr,Color,0.f,true);
    if (AssistedTarget.IsValid()) DrawDebugLine(GetWorld(),Origin,AssistedTarget->GetActorLocation(),FColor::Green,false,0.f);
#endif
}
