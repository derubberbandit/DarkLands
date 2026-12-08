#include "DarkLandsReadinessComponent.h"
#include "DarkLandsStaminaComponent.h"
#include "DarkLandsIntroWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"
#include "Components/ProgressBar.h"
#include "GameFramework/Pawn.h"

void UDarkLandsIntroWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget = Canvas;
    SetVisibility(ESlateVisibility::HitTestInvisible);

    auto* Chapter = WidgetTree->ConstructWidget<UTextBlock>();
    Chapter->SetText(FText::FromString(TEXT("D A R K L A N D S\nThe Forgotten Shore")));
    Chapter->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 16));
    Chapter->SetColorAndOpacity(FSlateColor(FLinearColor(0.82f, 0.76f, 0.57f)));
    Chapter->SetShadowOffset(FVector2D(1, 1));
    auto* ChapterSlot = Canvas->AddChildToCanvas(Chapter);
    ChapterSlot->SetPosition(FVector2D(36, 30));
    ChapterSlot->SetAutoSize(true);

    HealthText = WidgetTree->ConstructWidget<UTextBlock>();
    HealthText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 20));
    HealthText->SetShadowOffset(FVector2D(1,1));
    auto* HealthSlot = Canvas->AddChildToCanvas(HealthText);
    HealthSlot->SetAnchors(FAnchors(1.f,0.f));
    HealthSlot->SetAlignment(FVector2D(1.f,0.f));
    HealthSlot->SetPosition(FVector2D(-36,30));
    HealthSlot->SetAutoSize(true);

    ReadinessText = WidgetTree->ConstructWidget<UTextBlock>();
    ReadinessText->SetFont(FCoreStyle::GetDefaultFontStyle("Regular",14));
    ReadinessText->SetShadowOffset(FVector2D(1,1));
    auto* ReadySlot = Canvas->AddChildToCanvas(ReadinessText);
    ReadySlot->SetPosition(FVector2D(36,90));
    ReadySlot->SetAutoSize(true);
    ReadinessText->SetVisibility(ESlateVisibility::Collapsed);
    StaminaText = WidgetTree->ConstructWidget<UTextBlock>();
    StaminaText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 16));
    StaminaText->SetShadowOffset(FVector2D(1,1));
    auto* StaminaLabelSlot = Canvas->AddChildToCanvas(StaminaText);
    StaminaLabelSlot->SetAnchors(FAnchors(1.f,0.f));
    StaminaLabelSlot->SetAlignment(FVector2D(1.f,0.f));
    StaminaLabelSlot->SetPosition(FVector2D(-36,100));
    StaminaLabelSlot->SetAutoSize(true);
    StaminaBar = WidgetTree->ConstructWidget<UProgressBar>();
    auto* StaminaSlot = Canvas->AddChildToCanvas(StaminaBar);
    StaminaSlot->SetAnchors(FAnchors(1.f,0.f));
    StaminaSlot->SetAlignment(FVector2D(1.f,0.f));
    StaminaSlot->SetPosition(FVector2D(-36,126));
    StaminaSlot->SetSize(FVector2D(250,16));

    PromptBackground = WidgetTree->ConstructWidget<UBorder>();
    PromptBackground->SetBrushColor(FLinearColor(0.015f, 0.025f, 0.03f, 0.82f));
    PromptBackground->SetPadding(FMargin(28, 17));
    auto* PromptSlot = Canvas->AddChildToCanvas(PromptBackground);
    PromptSlot->SetAnchors(FAnchors(0.5f, 1.f));
    PromptSlot->SetAlignment(FVector2D(0.5f, 1.f));
    PromptSlot->SetPosition(FVector2D(0, -85));
    PromptSlot->SetAutoSize(true);

    PromptText = WidgetTree->ConstructWidget<UTextBlock>();
    PromptText->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 21));
    PromptText->SetColorAndOpacity(FSlateColor(FLinearColor(0.94f, 0.9f, 0.78f)));
    PromptText->SetJustification(ETextJustify::Center);
    PromptText->SetWrapTextAt(690);
    PromptBackground->SetContent(PromptText);
    PromptBackground->SetVisibility(ESlateVisibility::Collapsed);

    auto* Controls = WidgetTree->ConstructWidget<UTextBlock>();
    Controls->SetText(FText::FromString(TEXT("WASD Move   Mouse Look   LMB Attack   RMB Block / Parry   Left Alt Dodge\n1 Fists / 2 Sword   X Ready / Relax   Space Jump   E Examine   F6 Reset   R Restart")));
    Controls->SetJustification(ETextJustify::Center);
    Controls->SetFont(FCoreStyle::GetDefaultFontStyle("Regular", 14));
    Controls->SetColorAndOpacity(FSlateColor(FLinearColor(0.8f, 0.83f, 0.8f)));
    Controls->SetShadowOffset(FVector2D(1, 1));
    auto* ControlSlot = Canvas->AddChildToCanvas(Controls);
    ControlSlot->SetAnchors(FAnchors(0.5f, 1.f));
    ControlSlot->SetAlignment(FVector2D(0.5f, 1.f));
    ControlSlot->SetPosition(FVector2D(0, -28));
    ControlSlot->SetAutoSize(true);
}

void UDarkLandsIntroWidget::SetPrompt(const FText& Text)
{
    if (PromptText && PromptBackground)
    {
        PromptText->SetText(Text);
        PromptBackground->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    }
}

FText UDarkLandsIntroWidget::GetPrompt() const
{
    return PromptText ? PromptText->GetText() : FText::GetEmpty();
}

void UDarkLandsIntroWidget::SetPlayerHealth(float Current, float Maximum)
{
    if (!HealthText) return;
    HealthText->SetText(FText::FromString(FString::Printf(TEXT("%s%.0f / %.0f%s"), Current > 0.f ? TEXT("HEALTH ") : TEXT("DEAD â€” "), Current, Maximum, Current > 0.f ? TEXT("") : TEXT("\nF6 Reset encounter | R Restart"))));
    HealthText->SetColorAndOpacity(FSlateColor(Current > 0.f ? FLinearColor::White : FLinearColor(1.f,0.12f,0.08f)));
}

FText UDarkLandsIntroWidget::GetHealthText() const
{
    return HealthText ? HealthText->GetText() : FText::GetEmpty();
}

void UDarkLandsIntroWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
    Super::NativeTick(Geometry, DeltaTime);
    const auto* Pawn = GetOwningPlayerPawn();
    const auto* Stamina = Pawn ? Pawn->FindComponentByClass<UDarkLandsStaminaComponent>() : nullptr;
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    const auto* Ready = Pawn ? Pawn->FindComponentByClass<UDarkLandsReadinessComponent>() : nullptr;
    if (ReadinessText)
    {
        ReadinessText->SetVisibility(Ready && Ready->bShowDebug ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
        if (Ready && Ready->bShowDebug) ReadinessText->SetText(FText::FromString(FString::Printf(TEXT("%s | pending %s\n%s | readiness speed x%.2f"),
            *StaticEnum<EDarkLandsReadinessState>()->GetNameStringByValue(int64(Ready->State)),
            *StaticEnum<EDarkLandsReadinessRequest>()->GetNameStringByValue(int64(Ready->PendingRequest)),
            Ready->UsesCombatLocomotion()?TEXT("Combat / camera yaw"):TEXT("Exploration / movement facing"),Ready->GetMovementMultiplier())));
    }
#endif
    if (!StaminaBar || !StaminaText) return;
    StaminaBar->SetVisibility(Stamina ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    StaminaText->SetVisibility(Stamina ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
    if (!Stamina) return;
    const bool bRefused = Stamina->HasInsufficientFeedback();
    const FLinearColor Color = bRefused ? FLinearColor(1.f,0.28f,0.1f) : FLinearColor(0.55f,0.65f,0.28f);
    StaminaBar->SetPercent(Stamina->MaxStamina > 0.f ? Stamina->CurrentStamina / Stamina->MaxStamina : 0.f);
    StaminaBar->SetFillColorAndOpacity(Color);
    StaminaText->SetColorAndOpacity(FSlateColor(Color));
    FString Label = Stamina->bEnabled ? FString::Printf(TEXT("STAMINA %.0f / %.0f"),Stamina->CurrentStamina,Stamina->MaxStamina) : TEXT("STAMINA — DISABLED");
    if (bRefused) Label = Stamina->LastRefusedAction == TEXT("Block") ? TEXT("GUARD EXHAUSTED") : TEXT("NOT ENOUGH STAMINA");
    StaminaText->SetText(FText::FromString(Label));
}
