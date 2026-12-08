#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DarkLandsExteriorRevealTrigger.generated.h"
class UBoxComponent;

UCLASS()
class DARKLANDS_API ADarkLandsExteriorRevealTrigger : public AActor
{
    GENERATED_BODY()
public:
    ADarkLandsExteriorRevealTrigger();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components") TObjectPtr<UBoxComponent> Trigger;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Opening", meta=(MultiLine="true")) FText RevealText;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Opening", meta=(ClampMin="0.0")) float TextDuration = 7.f;
    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category="Opening") bool bHasRevealed = false;
    UFUNCTION(BlueprintImplementableEvent, Category="Opening") void OnRevealed();
private:
    UFUNCTION() void OnPlayerEntered(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);
};
