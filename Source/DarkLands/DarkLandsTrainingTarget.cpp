#include "DarkLandsTrainingTarget.h"
#include "DarkLandsHealthComponent.h"
#include "DarkLandsHitFeedbackComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ADarkLandsTrainingTarget::ADarkLandsTrainingTarget()
{
    PrimaryActorTick.bCanEverTick = true;
    Collision = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Collision"));
    SetRootComponent(Collision);
    Collision->InitCapsuleSize(32.f, 90.f);
    Collision->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Collision->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
    Body->SetupAttachment(Collision);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder"));
    Body->SetStaticMesh(Cylinder.Object);
    Body->SetRelativeScale3D(FVector(0.64f,0.64f,1.8f));
    Health = CreateDefaultSubobject<UDarkLandsHealthComponent>(TEXT("Health"));
    CreateDefaultSubobject<UDarkLandsHitFeedbackComponent>(TEXT("HitFeedback"));
    HealthText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("HealthText"));
    HealthText->SetupAttachment(Collision);
    HealthText->SetRelativeLocation(FVector(0,0,125));
    HealthText->SetHorizontalAlignment(EHTA_Center);
    HealthText->SetWorldSize(18.f);
    HealthText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ADarkLandsTrainingTarget::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    HealthText->SetText(FText::FromString(FString::Printf(TEXT("%s\n%.0f / %.0f\nLMB: strike | F6: reset"), *TargetName, Health->MaxHealth, Health->MaxHealth)));
}

void ADarkLandsTrainingTarget::BeginPlay()
{
    Super::BeginPlay();
    Health->OnHealthChanged.AddDynamic(this, &ADarkLandsTrainingTarget::HealthChanged);
    Health->OnDeath.AddDynamic(this, &ADarkLandsTrainingTarget::Defeated);
    RefreshFeedback();
}

void ADarkLandsTrainingTarget::HealthChanged(float, float Delta)
{
    HitFlashRemaining = Delta < 0.f ? 0.25f : 0.f;
    RefreshFeedback();
}

void ADarkLandsTrainingTarget::Defeated()
{
    RefreshFeedback();
}

void ADarkLandsTrainingTarget::RefreshFeedback()
{
    const bool bAlive = Health->IsAlive();
    Body->SetRelativeScale3D(bAlive ? FVector(0.64f,0.64f,1.8f) : FVector(0.85f,0.85f,0.25f));
    Body->SetRelativeLocation(bAlive ? FVector::ZeroVector : FVector(0,0,-77.5f));
    HealthText->SetTextRenderColor(!bAlive ? FColor::Red : HitFlashRemaining > 0.f ? FColor::Yellow : FColor::Green);
    HealthText->SetText(FText::FromString(FString::Printf(TEXT("%s%s\n%.0f / %.0f\nLMB: strike | F6: reset"), *TargetName, bAlive ? (HitFlashRemaining > 0.f ? TEXT(" - HIT") : TEXT("")) : TEXT(" - DEFEATED"), Health->CurrentHealth, Health->MaxHealth)));
}

void ADarkLandsTrainingTarget::ResetTarget()
{
    Health->ResetHealth();
    HitFlashRemaining = 0.f;
    RefreshFeedback();
}

void ADarkLandsTrainingTarget::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (HitFlashRemaining > 0.f)
    {
        HitFlashRemaining -= DeltaSeconds;
        if (HitFlashRemaining <= 0.f) RefreshFeedback();
    }
    if (auto* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
        HealthText->SetWorldRotation((Camera->GetCameraLocation() - HealthText->GetComponentLocation()).Rotation());
}
