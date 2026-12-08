#pragma once
#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "DarkLandsWeaponDefinition.generated.h"
class UStaticMesh;
class UAnimSequence;

/** A single attack configuration, consumed by the existing melee timeline. */
UCLASS(BlueprintType)
class DARKLANDS_API UDarkLandsWeaponDefinition : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon") FText DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon") TObjectPtr<UStaticMesh> Mesh;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Attack", meta=(ClampMin="0")) float Damage = 35.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Attack", meta=(ClampMin="10")) float Reach = 200.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Attack", meta=(ClampMin="0")) float StaminaCost = 20.f;
    /** Seconds a landed hit staggers an enemy; zero keeps the ordinary flinch. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Attack", meta=(ClampMin="0")) float StaggerDuration = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Attack", meta=(ClampMin="0.01")) float WindupDuration = .35f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Attack", meta=(ClampMin="0.01")) float ActiveDuration = .20f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Attack", meta=(ClampMin="0.01")) float RecoveryDuration = .45f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Animation") TObjectPtr<UAnimSequence> AttackAnimation;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Animation") TObjectPtr<UAnimSequence> ReadyPose;
    /** Optional upper-body draw and sheathe, played over the readiness entry and exit. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Sheathe") TObjectPtr<UAnimSequence> DrawAnimation;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Sheathe") TObjectPtr<UAnimSequence> SheatheAnimation;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Sheathe", meta=(ClampMin="0.05")) float DrawDuration = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Sheathe", meta=(ClampMin="0.05")) float SheatheDuration = 1.1f;
    /** Fraction of the draw at which the weapon leaves the carry socket for the hand. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Sheathe", meta=(ClampMin="0",ClampMax="1")) float DrawGrabFraction = 0.48f;
    /** Fraction of the sheathe at which the weapon returns to the carry socket. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Sheathe", meta=(ClampMin="0",ClampMax="1")) float SheatheReleaseFraction = 0.72f;
    /** Optional defense/reaction overrides while this weapon is equipped; empty keeps the character's defaults. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Animation") TObjectPtr<UAnimSequence> Guard;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Animation") TObjectPtr<UAnimSequence> Parry;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Animation") TObjectPtr<UAnimSequence> ParrySuccess;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Animation") TObjectPtr<UAnimSequence> Hit;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Animation") TObjectPtr<UAnimSequence> Death;
    /** Animation seconds; the melee component retimes these segments to the attack phases. */
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Animation", meta=(ClampMin="0")) float DamageWindowStart = .32f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Animation", meta=(ClampMin="0")) float DamageWindowEnd = .50f;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Attachment") FName HandSocket = TEXT("hand_r");
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Attachment") FTransform HandTransform;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Attachment") FName CarrySocket = TEXT("pelvis");
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon|Attachment") FTransform CarryTransform;
};
