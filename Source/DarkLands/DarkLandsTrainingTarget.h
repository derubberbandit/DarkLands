#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DarkLandsTrainingTarget.generated.h"

class UDarkLandsHealthComponent;
class UCapsuleComponent;
class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS(Blueprintable)
class DARKLANDS_API ADarkLandsTrainingTarget : public AActor
{
    GENERATED_BODY()
public:
    ADarkLandsTrainingTarget();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Target") TObjectPtr<UDarkLandsHealthComponent> Health;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Target") TObjectPtr<UCapsuleComponent> Collision;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Target") TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Target") TObjectPtr<UTextRenderComponent> HealthText;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Target") FString TargetName = TEXT("TRAINING TARGET");
    UFUNCTION(BlueprintCallable, CallInEditor, Category="Target") void ResetTarget();
protected:
    virtual void BeginPlay() override;
    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaSeconds) override;
private:
    UFUNCTION() void HealthChanged(float Current, float Delta);
    UFUNCTION() void Defeated();
    void RefreshFeedback();
    float HitFlashRemaining = 0.f;
};
