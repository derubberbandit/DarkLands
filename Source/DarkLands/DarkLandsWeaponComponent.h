#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DarkLandsReadinessComponent.h"
#include "DarkLandsWeaponComponent.generated.h"
class UDarkLandsWeaponDefinition;
class UStaticMeshComponent;

/** Minimal player weapon selection. No inventory; melee and defense retain action ownership. */
UCLASS(ClassGroup=(DarkLands), meta=(BlueprintSpawnableComponent))
class DARKLANDS_API UDarkLandsWeaponComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UDarkLandsWeaponComponent();
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Weapon") TSoftObjectPtr<UDarkLandsWeaponDefinition> PrototypeSword;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Weapon") TObjectPtr<UDarkLandsWeaponDefinition> CurrentWeapon;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Weapon") TObjectPtr<UStaticMeshComponent> WeaponMesh;
    UFUNCTION(BlueprintPure, Category="Weapon") bool CanSwitchWeapon() const;
    UFUNCTION(BlueprintCallable, Category="Weapon") bool EquipWeapon(UDarkLandsWeaponDefinition* Weapon);
    UFUNCTION(BlueprintCallable, Category="Weapon") bool EquipSword();
    UFUNCTION(BlueprintCallable, Category="Weapon") bool EquipUnarmed();
protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
private:
    void CaptureUnarmed();
    void ApplyWeapon(UDarkLandsWeaponDefinition* Weapon);
    void UpdateAttachment();
    UFUNCTION() void ReadinessChanged(EDarkLandsReadinessState Previous, EDarkLandsReadinessState Current);
    UFUNCTION() void HandleDeath();
    UFUNCTION() void HandleReset();
    UPROPERTY(Transient) TObjectPtr<UDarkLandsWeaponDefinition> Unarmed;
    bool bUnarmedPhaseTiming = false;
    float UnarmedStart = 0.f, UnarmedEnd = 0.f, UnarmedPlayRate = 1.f;
};
