#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DarkLandsCombatAudioComponent.generated.h"

class USoundBase;
class USoundAttenuation;
class USoundConcurrency;
class UAudioComponent;

UENUM(BlueprintType)
enum class EDarkLandsAudioEvent : uint8 { Swing, Impact, Block, Parry, Dodge, Pain, Death, Exertion, Footstep };

/** Presentation references only. Can later be supplied by weapon/creature configuration. */
USTRUCT(BlueprintType)
struct FDarkLandsAudioCue
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<TObjectPtr<USoundBase>> Variants;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0", ClampMax="2")) float Volume = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0", ClampMax="0.2")) float VolumeVariation = 0.05f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.9", ClampMax="1.1")) float PitchMin = 0.95f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, meta=(ClampMin="0.9", ClampMax="1.1")) float PitchMax = 1.05f;
};

/** No timers or tick. All gameplay outcomes are dispatched by their authoritative owners. */
UCLASS(ClassGroup=(DarkLands), meta=(BlueprintSpawnableComponent))
class DARKLANDS_API UDarkLandsCombatAudioComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UDarkLandsCombatAudioComponent();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat Audio") bool bEnabled = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat Audio") TMap<EDarkLandsAudioEvent, FDarkLandsAudioCue> Cues;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat Audio|Spatial") TObjectPtr<USoundAttenuation> Attenuation;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat Audio|Spatial") TObjectPtr<USoundConcurrency> Concurrency;
    /** Burst suppression per event and actor; never suppresses gameplay damage. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Combat Audio", meta=(ClampMin="0",ClampMax="0.2")) float ContactInterval = 0.045f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Combat Audio|Debug") TMap<EDarkLandsAudioEvent,int32> EventCounts;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Combat Audio|Debug") int32 SpawnedSoundCount = 0;
    UFUNCTION(BlueprintPure, Category="Combat Audio") int32 GetEventCount(EDarkLandsAudioEvent Event) const;
    UFUNCTION(BlueprintCallable, Category="Combat Audio") void SetAudioEnabled(bool bNewEnabled);
    UFUNCTION(BlueprintCallable, Category="Combat Audio") void ResetAudio();
    /** Presentation-only notify entry. Outcome events cannot be emitted by notifies. */
    UFUNCTION(BlueprintCallable, Category="Combat Audio") void NotifyPresentation(EDarkLandsAudioEvent Event);
    void Emit(EDarkLandsAudioEvent Event, const FVector& Position, USoundBase* LegacySound = nullptr);
    void StopAttackAudio();
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UFUNCTION() void HealthChanged(float Current, float Delta);
    UFUNCTION() void Died();
    UFUNCTION() void HealthReset();
    bool IsAlive() const;
    void StopAll();
    struct FVoice { TWeakObjectPtr<UAudioComponent> Component; EDarkLandsAudioEvent Event; };
    TArray<FVoice> Voices;
    TMap<EDarkLandsAudioEvent,double> LastContacts;
    bool bDeathEmitted = false;
};
