#include "DarkLandsCombatAnimationComponent.h"
#include "DarkLandsReadinessComponent.h"
#include "DarkLandsDefenseComponent.h"
#include "DarkLandsMeleeComponent.h"
#include "DarkLandsHealthComponent.h"
#include "DarkLandsEnemyCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

UDarkLandsCombatAnimationComponent::UDarkLandsCombatAnimationComponent()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickGroup=TG_PrePhysics;
    static ConstructorHelpers::FClassFinder<UAnimInstance> BP(TEXT("/Game/DarkLands/Animations/Combat/ABP_DarkLandsCombat"));
    CombatAnimClass=BP.Class;
    auto Load=[](const TCHAR* Name){return LoadObject<UAnimSequence>(nullptr,*(FString(TEXT("/Game/DarkLands/Animations/Combat/"))+Name));};
    Guard=Load(TEXT("Defense/A_Guard"));Parry=Load(TEXT("Defense/A_Parry"));ParrySuccess=Load(TEXT("Defense/A_ParrySuccess"));
    Parried=Load(TEXT("Reactions/A_Parried"));Hit=Load(TEXT("Reactions/A_Hit"));Death=Load(TEXT("Reactions/A_Death"));
    DodgeForward=Load(TEXT("Defense/A_DodgeRoll"));DodgeBackward=Load(TEXT("Defense/A_DodgeBackward"));
    DodgeLeft=Load(TEXT("Defense/A_DodgeLeft"));DodgeRight=Load(TEXT("Defense/A_DodgeRight"));
}
UAnimInstance* UDarkLandsCombatAnimationComponent::Anim() const
{
    const auto* Character=Cast<ACharacter>(GetOwner());return Character ? Character->GetMesh()->GetAnimInstance():nullptr;
}
void UDarkLandsCombatAnimationComponent::BeginPlay()
{
    Super::BeginPlay();
    if(auto* Character=Cast<ACharacter>(GetOwner()))
    {
        // Register on each load, without modifying or saving the imported Skeleton asset.
        if(Guard && Guard->GetSkeleton())
        {Guard->GetSkeleton()->RegisterSlotNode(TEXT("DarkLandsUpperBody"));Guard->GetSkeleton()->SetSlotGroupName(TEXT("DarkLandsUpperBody"),TEXT("DarkLandsDefense"));}
        if(CombatAnimClass) Character->GetMesh()->SetAnimInstanceClass(CombatAnimClass);
    }
    if(auto* Health=GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>()) Health->OnHealthChanged.AddDynamic(this,&UDarkLandsCombatAnimationComponent::HealthChanged);
    if(auto* Defense=GetOwner()->FindComponentByClass<UDarkLandsDefenseComponent>()) AddTickPrerequisiteComponent(Defense);
    if(auto* Ready=GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>()) AddTickPrerequisiteComponent(Ready);
}
void UDarkLandsCombatAnimationComponent::Stop(bool bUpper,float Blend)
{
    auto& Montage=bUpper?UpperMontage:BodyMontage;
    if(Anim() && Montage) Anim()->Montage_Stop(Blend,Montage);
    Montage=nullptr;
    if(bUpper) bPlayingReadiness=false;
}
UAnimMontage* UDarkLandsCombatAnimationComponent::Play(UAnimSequence* Sequence,bool bUpper,float Duration,bool bLoop,bool bHold,float Start,float End,float BlendIn)
{
    if(!Anim() || !Sequence) return nullptr;
    Stop(bUpper,BlendTime);
    const float Finish=End>Start?FMath::Min(End,Sequence->GetPlayLength()):Sequence->GetPlayLength();
    const float Rate=Duration>0?FMath::Max(.01f,(Finish-Start)/Duration):1.f;
    auto* Montage=UAnimMontage::CreateSlotAnimationAsDynamicMontage(Sequence,bUpper?FName(TEXT("DarkLandsUpperBody")):FName(TEXT("DefaultSlot")),BlendIn>=0.f?BlendIn:BlendTime,BlendTime,Rate,bLoop?10000:1,-1,Start);
    if(Montage)
    {
        // Trim presentation segments only. The melee component owns its independent strike montage.
        auto& Segment=Montage->SlotAnimTracks[0].AnimTrack.AnimSegments[0];
        Segment.AnimStartTime=Start;Segment.AnimEndTime=Finish;
        Montage->SetCompositeLength(Montage->CalculateSequenceLength());
        Montage->bEnableAutoBlendOut=!bHold;
        Anim()->Montage_Play(Montage,Rate,EMontagePlayReturnType::MontageLength,0.f,false);
        (bUpper?UpperMontage:BodyMontage)=Montage;
    }
    return Montage;
}
void UDarkLandsCombatAnimationComponent::PrepareAttack()
{
    Stop(true,BlendTime);Stop(false,.03f);UpperUntil=0;
}
void UDarkLandsCombatAnimationComponent::ResetPresentation()
{
    Stop(true,0);Stop(false,0);bDead=false;LastDefenseState=-1;LastResolved=0;UpperUntil=0;
}
void UDarkLandsCombatAnimationComponent::PlayDeath()
{
    if(bDead)return;
    PrepareAttack();bDead=true;Play(Death,false,0,false,true);
}
void UDarkLandsCombatAnimationComponent::EnemyStateChanged(EDarkLandsEnemyState State)
{
    auto* Enemy=Cast<ADarkLandsEnemyCharacter>(GetOwner());if(!Enemy)return;
    if(State==EDarkLandsEnemyState::Dead){PlayDeath();return;}
    if(bDead)return;
    if(bEnemyGuard && State!=EDarkLandsEnemyState::Blocking){bEnemyGuard=false;Stop(true,BlendTime);}
    if(State==EDarkLandsEnemyState::AttackWindup)
    {Stop(true,BlendTime);Play(Enemy->Melee->AttackAnimation,false,Enemy->GetCurrentWindup(),false,true,0,Enemy->Melee->AnimationStartTime);}
    else if(State==EDarkLandsEnemyState::Blocking)
    {Stop(false,BlendTime);bEnemyGuard=true;UpperUntil=0;Play(Guard,true,0,true);}
    else if(State==EDarkLandsEnemyState::Evading)
    {Stop(true,BlendTime);const int32 Side=Enemy->GetEvadeSide();Play(Side<0?DodgeLeft:Side>0?DodgeRight:DodgeBackward,false,Enemy->EvadeDuration);}
    else if(State==EDarkLandsEnemyState::AttackRecovery)
        Play(Enemy->Melee->AttackAnimation,false,Enemy->RecoveryDuration,false,false,Enemy->Melee->AnimationEndTime);
    else if(State==EDarkLandsEnemyState::Staggered)
    {Stop(true,BlendTime);Play(Hit,false,FMath::Max(.05f,Enemy->GetStaggerRemaining()));}
    else if(State==EDarkLandsEnemyState::Parried)
    {Stop(true,BlendTime);Play(Parried,false,Enemy->Melee->GetParryRecoveryRemaining());}
    else if(State!=EDarkLandsEnemyState::Attacking) Stop(false,BlendTime);
}
void UDarkLandsCombatAnimationComponent::HealthChanged(float Current,float Delta)
{
    if(Current<=0 || Delta>=0 || bDead)return;
    if(const auto* Melee=GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>();Melee && Melee->IsAttacking())return;
    if(const auto* Enemy=Cast<ADarkLandsEnemyCharacter>(GetOwner());Enemy && (Enemy->State==EDarkLandsEnemyState::AttackWindup || Enemy->State==EDarkLandsEnemyState::Parried || Enemy->State==EDarkLandsEnemyState::Staggered || Enemy->State==EDarkLandsEnemyState::Blocking || Enemy->State==EDarkLandsEnemyState::Evading))return;
    if(const auto* Defense=GetOwner()->FindComponentByClass<UDarkLandsDefenseComponent>();Defense && Defense->State!=EDarkLandsDefenseState::Neutral)return;
    Play(Hit,true,.45f);UpperUntil=GetWorld()->GetTimeSeconds()+.45f;
}
void UDarkLandsCombatAnimationComponent::TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Function)
{
    Super::TickComponent(Delta,Type,Function);if(bDead)return;
    auto* Defense=GetOwner()->FindComponentByClass<UDarkLandsDefenseComponent>();if(!Defense)return;
    const double Now=GetWorld()->GetTimeSeconds();const int32 State=int32(Defense->State);
    if(Defense->ResolvedAttackCount!=LastResolved)
    {
        LastResolved=Defense->ResolvedAttackCount;
        if(Defense->LastResult==EDarkLandsDefenseResult::Parry)
        {Play(ParrySuccess,true,.30f);UpperUntil=Now+.30;}
    }
    if(State!=LastDefenseState)
    {
        LastDefenseState=State;
        if(Defense->State==EDarkLandsDefenseState::Parrying)
        {Play(Parry,true,Defense->ParryWindow);UpperUntil=Now+Defense->ParryWindow;}
        else if(Defense->State==EDarkLandsDefenseState::Dodging)
        {
            Stop(true,BlendTime);UpperUntil=0;
            const float Forward=FVector::DotProduct(Defense->DodgeDirection,GetOwner()->GetActorForwardVector());
            const float Right=FVector::DotProduct(Defense->DodgeDirection,GetOwner()->GetActorRightVector());
            auto* Sequence=FMath::Abs(Forward)>=FMath::Abs(Right)?(Forward>=0?DodgeForward.Get():DodgeBackward.Get()):(Right>=0?DodgeRight.Get():DodgeLeft.Get());
            Play(Sequence,false,Defense->DodgeDuration+Defense->DodgeRecoveryDuration);
        }
        else if(Defense->State==EDarkLandsDefenseState::Neutral)
        {Stop(false,BlendTime);if(Now>=UpperUntil)Stop(true,BlendTime);}
    }
    const bool bGuard=Defense->State==EDarkLandsDefenseState::Blocking || Defense->State==EDarkLandsDefenseState::GuardStartup;
    if(Now>=UpperUntil && bGuard && (!UpperMontage || !Anim()->Montage_IsPlaying(UpperMontage) || UpperMontage->SlotAnimTracks[0].AnimTrack.AnimSegments[0].GetAnimReference()!=Guard))
        Play(Guard,true,0,true);
    const auto* Ready=GetOwner()->FindComponentByClass<UDarkLandsReadinessComponent>();
    if(Ready && int32(Ready->State)!=LastReadyState)
    {
        LastReadyState=int32(Ready->State);
        // Weapon draw / sheathe over the readiness transition; legs keep their locomotion.
        UAnimSequence* Clip=Ready->State==EDarkLandsReadinessState::EnteringReadiness?Ready->EntryAnimation.Get():Ready->State==EDarkLandsReadinessState::LeavingReadiness?Ready->ExitAnimation.Get():nullptr;
        if(Clip)
        {
            const float Duration=Ready->State==EDarkLandsReadinessState::EnteringReadiness?Ready->EntryDuration:Ready->ExitDuration;
            Play(Clip,true,Duration);UpperUntil=Now+Duration;bPlayingReadiness=false;
        }
    }
    const auto* Melee=GetOwner()->FindComponentByClass<UDarkLandsMeleeComponent>();
    const auto* Character=Cast<ACharacter>(GetOwner());
    const bool bGrounded=Character && Character->GetCharacterMovement()->IsMovingOnGround();
    const bool bReadyPose=bGrounded && Ready && Ready->bEnabled && Ready->FightingPose
        && (Ready->State==EDarkLandsReadinessState::EnteringReadiness || Ready->State==EDarkLandsReadinessState::CombatReady)
        && Defense->State==EDarkLandsDefenseState::Neutral && (!Melee || (!Melee->IsAttacking() && Melee->GetParryRecoveryRemaining()<=0.f));
    if(!bGuard && Defense->State!=EDarkLandsDefenseState::Parrying && Now>=UpperUntil)
    {
        if(bReadyPose)
        {
            if(!bPlayingReadiness || !UpperMontage || !Anim()->Montage_IsPlaying(UpperMontage))
            {
                const float Blend=Ready->State==EDarkLandsReadinessState::EnteringReadiness ? FMath::Max(0.f,Ready->EntryDuration) : BlendTime;
                bPlayingReadiness=Play(Ready->FightingPose,true,0,true,false,0,-1,Blend)!=nullptr;
            }
        }
        else if(bPlayingReadiness)
            Stop(true,Ready && Ready->State==EDarkLandsReadinessState::LeavingReadiness ? FMath::Max(0.f,Ready->ExitDuration) : Ready && !bGrounded ? FMath::Max(.01f,Ready->AirborneBlendDuration) : BlendTime);
        else Stop(true,BlendTime);
    }
}
