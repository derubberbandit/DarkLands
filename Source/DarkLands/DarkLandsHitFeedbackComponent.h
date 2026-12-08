#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DarkLandsHitFeedbackComponent.generated.h"

class UTextRenderComponent;

/** Cosmetic health-delta pulse; never plays a competing montage or changes AI. */
UCLASS(ClassGroup=(DarkLands), meta=(BlueprintSpawnableComponent))
class DARKLANDS_API UDarkLandsHitFeedbackComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UDarkLandsHitFeedbackComponent();
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit Reaction") bool bEnableReaction = true;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit Reaction", meta=(ClampMin="0.01")) float ReactionDuration = 0.18f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit Reaction") float TextHeight = 175.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Hit Reaction") FColor ReactionColor = FColor::Yellow;
    UFUNCTION(BlueprintPure, Category="Hit Reaction") bool IsReacting() const { return Remaining > 0.f; }
    UFUNCTION(BlueprintCallable, Category="Hit Reaction") void ClearReaction();
protected:
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
private:
    UFUNCTION() void HealthChanged(float Current, float Delta);
    UPROPERTY(Transient) TObjectPtr<UTextRenderComponent> ReactionText;
    float Remaining = 0.f;
};
