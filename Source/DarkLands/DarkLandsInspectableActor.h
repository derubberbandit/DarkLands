#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DarkLandsInspectableActor.generated.h"
class UStaticMeshComponent;
class USphereComponent;

UCLASS()
class DARKLANDS_API ADarkLandsInspectableActor : public AActor
{
    GENERATED_BODY()
public:
    ADarkLandsInspectableActor();
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components") TObjectPtr<UStaticMeshComponent> Mesh;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components") TObjectPtr<USphereComponent> HintArea;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction") FText Prompt;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction", meta=(MultiLine="true")) FText Response;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Interaction", meta=(ClampMin="0.1")) float ResponseDuration = 6.f;
protected:
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    UFUNCTION() void EnterHint(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);
    UFUNCTION() void LeaveHint(UPrimitiveComponent* Overlapped, AActor* Other, UPrimitiveComponent* OtherComp, int32 BodyIndex);
};
