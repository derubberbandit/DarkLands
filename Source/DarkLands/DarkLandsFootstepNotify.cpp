#include "DarkLandsFootstepNotify.h"
#include "DarkLandsCombatAudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
void UDarkLandsFootstepNotify::Notify(USkeletalMeshComponent* MeshComp,UAnimSequenceBase* Animation,const FAnimNotifyEventReference& EventReference)
{
    Super::Notify(MeshComp,Animation,EventReference);
    if (MeshComp && MeshComp->GetOwner())
        if (auto* Audio=MeshComp->GetOwner()->FindComponentByClass<UDarkLandsCombatAudioComponent>())
            Audio->NotifyPresentation(EDarkLandsAudioEvent::Footstep);
}
