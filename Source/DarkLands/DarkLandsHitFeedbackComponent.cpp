#include "DarkLandsHitFeedbackComponent.h"
#include "DarkLandsHealthComponent.h"
#include "Components/TextRenderComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Actor.h"

UDarkLandsHitFeedbackComponent::UDarkLandsHitFeedbackComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UDarkLandsHitFeedbackComponent::BeginPlay()
{
    Super::BeginPlay();
    ReactionText = NewObject<UTextRenderComponent>(GetOwner());
    ReactionText->SetupAttachment(GetOwner()->GetRootComponent());
    ReactionText->SetHorizontalAlignment(EHTA_Center);
    ReactionText->SetWorldSize(24.f);
    ReactionText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ReactionText->SetCanEverAffectNavigation(false);
    ReactionText->RegisterComponent();
    ReactionText->SetVisibility(false);
    if (auto* Health = GetOwner()->FindComponentByClass<UDarkLandsHealthComponent>())
        Health->OnHealthChanged.AddDynamic(this,&UDarkLandsHitFeedbackComponent::HealthChanged);
}

void UDarkLandsHitFeedbackComponent::HealthChanged(float Current, float Delta)
{
    if (!bEnableReaction || Current <= 0.f || Delta >= 0.f) { ClearReaction(); return; }
    Remaining = FMath::Max(0.01f,ReactionDuration);
    ReactionText->SetText(FText::FromString(FString::Printf(TEXT("HIT -%.0f"),-Delta)));
    ReactionText->SetTextRenderColor(ReactionColor);
    ReactionText->SetRelativeLocation(FVector(0,0,TextHeight));
    ReactionText->SetVisibility(true);
    SetComponentTickEnabled(true);
}

void UDarkLandsHitFeedbackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(DeltaTime,TickType,TickFunction);
    Remaining -= DeltaTime;
    if (!bEnableReaction || Remaining <= 0.f) { ClearReaction(); return; }
    ReactionText->AddLocalOffset(FVector(0,0,35.f*DeltaTime));
    if (auto* Camera = UGameplayStatics::GetPlayerCameraManager(this,0))
        ReactionText->SetWorldRotation((Camera->GetCameraLocation()-ReactionText->GetComponentLocation()).Rotation());
}

void UDarkLandsHitFeedbackComponent::ClearReaction()
{
    Remaining = 0.f;
    if (ReactionText) ReactionText->SetVisibility(false);
    SetComponentTickEnabled(false);
}
