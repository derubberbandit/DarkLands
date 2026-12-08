#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DarkLandsAnimationTools.generated.h"
class UAnimBlueprint;
class UAnimSequence;
/** Small editor helpers for project-owned animation assets. No gameplay decisions. */
UCLASS()
class DARKLANDS_API UDarkLandsAnimationTools : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="DarkLands|Animation Authoring") static bool ConfigureReadinessLocomotion(UAnimBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="DarkLands|Animation Authoring") static UAnimSequence* BakeFightingIdle(UAnimSequence* Source, UAnimSequence* HandSource, const FString& Destination);
    UFUNCTION(BlueprintCallable, Category="DarkLands|Animation Authoring") static FString DescribeGraph(UAnimBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="DarkLands|Animation Authoring") static bool AddGuardLayer(UAnimBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="DarkLands|Animation Authoring") static bool MoveFootIKBeforeCombat(UAnimBlueprint* Blueprint);
    UFUNCTION(BlueprintCallable, Category="DarkLands|Animation Authoring") static UAnimSequence* BakeClip(UAnimSequence* Source, const FString& Destination, float Start, float End, bool bInPlace, float HeightOffset = 0.f);
};
