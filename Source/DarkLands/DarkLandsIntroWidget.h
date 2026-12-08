#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DarkLandsIntroWidget.generated.h"

class UTextBlock;
class UBorder;
class UProgressBar;

/** A deliberately small presentation layer; text and lifetime belong to the controller. */
UCLASS()
class DARKLANDS_API UDarkLandsIntroWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void SetPrompt(const FText& Text);
    FText GetPrompt() const;
    void SetPlayerHealth(float Current, float Maximum);
    FText GetHealthText() const;
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
private:
    UPROPERTY() TObjectPtr<UTextBlock> ReadinessText;
    UPROPERTY() TObjectPtr<UProgressBar> StaminaBar;
    UPROPERTY() TObjectPtr<UTextBlock> StaminaText;
    UPROPERTY() TObjectPtr<UTextBlock> PromptText;
    UPROPERTY() TObjectPtr<UBorder> PromptBackground;
    UPROPERTY() TObjectPtr<UTextBlock> HealthText;
};
