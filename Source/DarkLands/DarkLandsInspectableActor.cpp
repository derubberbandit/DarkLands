#include "DarkLandsInspectableActor.h"
#include "DarkLandsPlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

ADarkLandsInspectableActor::ADarkLandsInspectableActor()
{
    PrimaryActorTick.bCanEverTick = false;
    Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
    RootComponent = Mesh;
    Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    HintArea = CreateDefaultSubobject<USphereComponent>(TEXT("HintArea"));
    HintArea->SetupAttachment(RootComponent);
    HintArea->InitSphereRadius(200.f);
    HintArea->SetAbsolute(false, false, true);
    HintArea->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    HintArea->SetCollisionResponseToAllChannels(ECR_Ignore);
    HintArea->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    HintArea->OnComponentBeginOverlap.AddDynamic(this, &ADarkLandsInspectableActor::EnterHint);
    HintArea->OnComponentEndOverlap.AddDynamic(this, &ADarkLandsInspectableActor::LeaveHint);
    Prompt = FText::FromString(TEXT("E  /  X     Examine the weathered inscription"));
    Response = FText::FromString(TEXT("\"When the sea takes your name, follow the trees.\"\nThe words stir something. Then it is gone."));
}

void ADarkLandsInspectableActor::EnterHint(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp, int32, bool, const FHitResult&)
{
    if (auto* Pawn = Cast<APawn>(Other))
        if (OtherComp == Pawn->GetRootComponent())
            if (auto* Controller = Cast<ADarkLandsPlayerController>(Pawn->GetController()); Controller && Controller->IsLocalPlayerController())
                Controller->SetNearbyInspectable(this);
}

void ADarkLandsInspectableActor::LeaveHint(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp, int32)
{
    if (auto* Pawn = Cast<APawn>(Other))
        if (OtherComp == Pawn->GetRootComponent())
            if (auto* Controller = Cast<ADarkLandsPlayerController>(Pawn->GetController()); Controller && Controller->IsLocalPlayerController())
                Controller->ClearNearbyInspectable(this);
}

void ADarkLandsInspectableActor::EndPlay(const EEndPlayReason::Type Reason)
{
    if (auto* Controller = Cast<ADarkLandsPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
        Controller->ClearNearbyInspectable(this);
    Super::EndPlay(Reason);
}
