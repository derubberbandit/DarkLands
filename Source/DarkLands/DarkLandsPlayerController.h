#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DarkLandsPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class UDarkLandsIntroWidget;
class ADarkLandsInspectableActor;
class UDarkLandsHealthComponent;

/** Desktop template input mappings plus the opening's optional presentation. */
UCLASS()
class DARKLANDS_API ADarkLandsPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    ADarkLandsPlayerController();
    UFUNCTION(BlueprintCallable, Category="Opening")
    void ShowMessage(const FText& Text, float Duration = 5.f);
    UFUNCTION(BlueprintPure, Category="Opening")
    FText GetDisplayedPrompt() const;
    UFUNCTION(BlueprintPure, Category="Health") FText GetDisplayedHealth() const;
    void SetNearbyInspectable(ADarkLandsInspectableActor* Actor);
    void ClearNearbyInspectable(ADarkLandsInspectableActor* Actor);

    UPROPERTY(EditDefaultsOnly, Category="Input") TArray<TObjectPtr<UInputMappingContext>> DefaultMappingContexts;
    UPROPERTY(EditDefaultsOnly, Category="Opening") bool bEnableWakeFade = true;
    UPROPERTY(EditDefaultsOnly, Category="Opening", meta=(ClampMin="0.0")) float WakeFadeDuration = 1.8f;
    UPROPERTY(EditDefaultsOnly, Category="Opening") FText WakeText;
    UPROPERTY(EditDefaultsOnly, Category="Opening", meta=(ClampMin="0.0")) float WakeTextDuration = 7.f;
    UPROPERTY(EditDefaultsOnly, Category="Opening") TSubclassOf<UDarkLandsIntroWidget> PromptWidgetClass;
    UPROPERTY(EditDefaultsOnly, Category="Interaction", meta=(ClampMin="1.0")) float InteractionReach = 230.f;
protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void SetupInputComponent() override;
    virtual void OnPossess(APawn* InPawn) override;
    virtual void OnUnPossess() override;
private:
    void Attack();
    void ToggleReadiness();
    void EquipUnarmed();
    void EquipSword();
    UPROPERTY() TObjectPtr<UInputAction> UnarmedAction;
    UPROPERTY() TObjectPtr<UInputAction> SwordAction;
    UPROPERTY() TObjectPtr<UInputAction> ReadinessAction;
    void BeginBlock();
    void EndBlock();
    void Dodge();
    UPROPERTY() TObjectPtr<UInputAction> BlockAction;
    UPROPERTY() TObjectPtr<UInputAction> DodgeAction;
    void ResetTrainingTargets();
    UPROPERTY() TObjectPtr<UInputAction> AttackAction;
    UPROPERTY() TObjectPtr<UInputAction> ResetTargetsAction;
    void Interact();
    void RestartOpening();
    void FinishMessage();
    void RefreshPrompt();
    UFUNCTION() void UpdateHealthDisplay(float Current, float Delta);
    UPROPERTY() TWeakObjectPtr<UDarkLandsHealthComponent> ObservedHealth;
    UPROPERTY() TObjectPtr<UDarkLandsIntroWidget> PromptWidget;
    UPROPERTY() TObjectPtr<UInputAction> InteractAction;
    UPROPERTY() TObjectPtr<UInputAction> RestartAction;
    UPROPERTY() TObjectPtr<UInputMappingContext> IntroMappingContext;
    UPROPERTY() TWeakObjectPtr<ADarkLandsInspectableActor> NearbyInspectable;
    FText CurrentMessage;
    FTimerHandle MessageTimer;
};
