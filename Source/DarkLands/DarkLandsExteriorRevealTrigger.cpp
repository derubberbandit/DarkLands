#include "DarkLandsExteriorRevealTrigger.h"
#include "DarkLands.h"
#include "DarkLandsPlayerController.h"
#include "Components/BoxComponent.h"
#include "GameFramework/Pawn.h"

ADarkLandsExteriorRevealTrigger::ADarkLandsExteriorRevealTrigger()
{
    PrimaryActorTick.bCanEverTick = false;
    Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
    RootComponent = Trigger;
    Trigger->InitBoxExtent(FVector(100, 200, 200));
    Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
    Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Trigger->OnComponentBeginOverlap.AddDynamic(this, &ADarkLandsExteriorRevealTrigger::OnPlayerEntered);
    RevealText = FText::FromString(TEXT("The world is still here.\nA path disappears beneath the trees."));
}

void ADarkLandsExteriorRevealTrigger::OnPlayerEntered(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComp, int32, bool, const FHitResult&)
{
    if (bHasRevealed) return;
    auto* Pawn = Cast<APawn>(Other);
    if (!Pawn || OtherComp != Pawn->GetRootComponent()) return;
    auto* Controller = Cast<ADarkLandsPlayerController>(Pawn->GetController());
    if (!Controller || !Controller->IsLocalPlayerController() || Controller->GetPawn() != Pawn) return;
    bHasRevealed = true;
    Trigger->SetGenerateOverlapEvents(false);
    Controller->ShowMessage(RevealText, TextDuration);
    UE_LOG(LogDarkLands, Display, TEXT("Exterior reveal fired once."));
    OnRevealed();
}
