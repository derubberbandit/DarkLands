#include "DarkLandsCombatAudioComponent.h"
#include "DarkLandsHealthComponent.h"
#include "DarkLandsMeleeComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundConcurrency.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

UDarkLandsCombatAudioComponent::UDarkLandsCombatAudioComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    for (uint8 I=0; I<=static_cast<uint8>(EDarkLandsAudioEvent::Footstep); ++I)
        Cues.Add(static_cast<EDarkLandsAudioEvent>(I));
    // Provisional existing project assets; audition/tune in the editor before acceptance.
    const auto Add = [this](EDarkLandsAudioEvent Event, const TCHAR* Path)
    {
        ConstructorHelpers::FObjectFinderOptional<USoundBase> Sound(Path);
        if (Sound.Get()) Cues.FindChecked(Event).Variants.Add(Sound.Get());
    };
    Add(EDarkLandsAudioEvent::Swing,TEXT("/Game/RPG_Fantasy_SFX/Swing/1__1_"));
    Add(EDarkLandsAudioEvent::Swing,TEXT("/Game/RPG_Fantasy_SFX/Swing/1__2_"));
    Add(EDarkLandsAudioEvent::Impact,TEXT("/Game/RPG_Fantasy_SFX/Combat/5__1_"));
    Add(EDarkLandsAudioEvent::Impact,TEXT("/Game/RPG_Fantasy_SFX/Combat/5__2_"));
    Add(EDarkLandsAudioEvent::Block,TEXT("/Game/RPG_Fantasy_SFX/Shields/10__1_"));
    Add(EDarkLandsAudioEvent::Parry,TEXT("/Game/RPG_Fantasy_SFX/Shields/10__2_"));
    Add(EDarkLandsAudioEvent::Dodge,TEXT("/Game/Essential_Foosteps_SK/WAV/Concrete/Footstep_Concrete_Boots_Jog_Stop_1"));
    Add(EDarkLandsAudioEvent::Pain,TEXT("/Game/HumanVocalizations/HumanMaleD/Wavs/voice_male_d_hurt_pain_01"));
    Add(EDarkLandsAudioEvent::Pain,TEXT("/Game/HumanVocalizations/HumanMaleD/Wavs/voice_male_d_hurt_pain_02"));
    Add(EDarkLandsAudioEvent::Death,TEXT("/Game/HumanVocalizations/HumanMaleD/Wavs/voice_male_d_death_01"));
    Add(EDarkLandsAudioEvent::Exertion,TEXT("/Game/HumanVocalizations/HumanMaleD/Wavs/voice_male_d_attack_groan_01"));
    Add(EDarkLandsAudioEvent::Footstep,TEXT("/Game/Essential_Foosteps_SK/WAV/Concrete/Footstep_Concrete_Boots_Walk_1"));
    Add(EDarkLandsAudioEvent::Footstep,TEXT("/Game/Essential_Foosteps_SK/WAV/Concrete/Footstep_Concrete_Boots_Walk_2"));
    Cues.FindChecked(EDarkLandsAudioEvent::Exertion).Volume=0.55f;
    Cues.FindChecked(EDarkLandsAudioEvent::Footstep).Volume=0.65f;
}
void UDarkLandsCombatAudioComponent::BeginPlay()
{
    Super::BeginPlay();
    if (!Attenuation)
    {
        Attenuation = NewObject<USoundAttenuation>(this);
        Attenuation->Attenuation.bAttenuate = true;
        Attenuation->Attenuation.bSpatialize = true;
        Attenuation->Attenuation.AttenuationShapeExtents = FVector(150.f,0.f,0.f);
        Attenuation->Attenuation.FalloffDistance = 1850.f;
    }
    if (!Concurrency)
    {
        Concurrency = NewObject<USoundConcurrency>(this);
        Concurrency->Concurrency.MaxCount = 4;
        Concurrency->Concurrency.bLimitToOwner = true;
        Concurrency->Concurrency.ResolutionRule = EMaxConcurrentResolutionRule::StopOldest;
    }
    if (auto* Health=GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>())
    {
        Health->OnHealthChanged.AddDynamic(this,&UDarkLandsCombatAudioComponent::HealthChanged);
        Health->OnDeath.AddDynamic(this,&UDarkLandsCombatAudioComponent::Died);
        Health->OnReset.AddDynamic(this,&UDarkLandsCombatAudioComponent::HealthReset);
    }
}
bool UDarkLandsCombatAudioComponent::IsAlive() const
{
    const auto* Health=GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>();
    return !Health || Health->IsAlive();
}
int32 UDarkLandsCombatAudioComponent::GetEventCount(EDarkLandsAudioEvent Event) const
{
    return EventCounts.FindRef(Event);
}
void UDarkLandsCombatAudioComponent::Emit(EDarkLandsAudioEvent Event,const FVector& Position,USoundBase* LegacySound)
{
    if (!bEnabled || !GetWorld() || (Event != EDarkLandsAudioEvent::Death && !IsAlive())) return;
    const bool bContact = Event==EDarkLandsAudioEvent::Impact || Event==EDarkLandsAudioEvent::Block || Event==EDarkLandsAudioEvent::Parry || Event==EDarkLandsAudioEvent::Pain;
    const double Now=GetWorld()->GetTimeSeconds();
    if (bContact)
    {
        if (const double* Last=LastContacts.Find(Event); Last && Now-*Last < FMath::Clamp(ContactInterval,0.f,0.2f)) return;
        LastContacts.Add(Event,Now);
    }
    ++EventCounts.FindOrAdd(Event); // Dispatch remains observable with no assigned sound or audio device.
    const auto* Cue=Cues.Find(Event);
    TArray<USoundBase*> Available;
    if (Cue) for (auto Sound:Cue->Variants) if (Sound && !Sound->IsLooping()) Available.Add(Sound);
    // Preserve pre-existing per-melee sound assignments as explicit overrides.
    USoundBase* Sound=LegacySound ? LegacySound : Available.Num() ? Available[FMath::RandHelper(Available.Num())] : nullptr;
    if (!Sound || Sound->IsLooping()) return;
    const float Variation=Cue ? FMath::Clamp(Cue->VolumeVariation,0.f,0.2f) : 0.05f;
    const float Volume=FMath::Clamp((Cue ? Cue->Volume : 1.f)*FMath::FRandRange(1.f-Variation,1.f+Variation),0.f,2.f);
    const float Low=Cue ? FMath::Clamp(Cue->PitchMin,0.9f,1.1f) : 0.95f;
    const float High=Cue ? FMath::Clamp(Cue->PitchMax,Low,1.1f) : 1.05f;
    Voices.RemoveAll([](const FVoice& V){ return !V.Component.IsValid() || !V.Component->IsPlaying(); });
    if (auto* Audio=UGameplayStatics::SpawnSoundAtLocation(this,Sound,Position,FRotator::ZeroRotator,Volume,FMath::FRandRange(Low,High),0.f,Attenuation,Concurrency,true))
    {
        Voices.Add({Audio,Event});
        ++SpawnedSoundCount;
    }
}
void UDarkLandsCombatAudioComponent::StopAttackAudio()
{
    for (const auto& V:Voices)
        if ((V.Event==EDarkLandsAudioEvent::Swing || V.Event==EDarkLandsAudioEvent::Exertion) && V.Component.IsValid()) V.Component->Stop();
}
void UDarkLandsCombatAudioComponent::StopAll()
{
    for (const auto& V:Voices) if (V.Component.IsValid()) V.Component->Stop();
    Voices.Reset();
}
void UDarkLandsCombatAudioComponent::ResetAudio()
{
    StopAll(); LastContacts.Reset(); EventCounts.Reset(); SpawnedSoundCount=0; bDeathEmitted=false;
}
void UDarkLandsCombatAudioComponent::HealthReset() { ResetAudio(); }
void UDarkLandsCombatAudioComponent::SetAudioEnabled(bool bNewEnabled)
{
    bEnabled=bNewEnabled;
    if (!bEnabled) StopAll();
}
void UDarkLandsCombatAudioComponent::HealthChanged(float Current,float Delta)
{
    if (Current > 0.f && Delta < 0.f) Emit(EDarkLandsAudioEvent::Pain,GetOwner()->GetActorLocation());
}
void UDarkLandsCombatAudioComponent::Died()
{
    if (bDeathEmitted) return;
    bDeathEmitted=true;
    StopAll();
    Emit(EDarkLandsAudioEvent::Death,GetOwner()->GetActorLocation());
}
void UDarkLandsCombatAudioComponent::NotifyPresentation(EDarkLandsAudioEvent Event)
{
    if (!IsAlive()) return;
    if (Event==EDarkLandsAudioEvent::Footstep)
    {
        const auto* Character=Cast<ACharacter>(GetOwner());
        if (Character && Character->GetCharacterMovement()->IsMovingOnGround() && Character->GetVelocity().SizeSquared2D()>25.f)
            Emit(Event,GetOwner()->GetActorLocation());
    }
    // Swing/exertion use the existing attack clock, so notifies cannot duplicate them.
}
void UDarkLandsCombatAudioComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    StopAll();
    Super::EndPlay(Reason);
}
