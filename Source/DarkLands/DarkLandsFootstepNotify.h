#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "DarkLandsFootstepNotify.generated.h"

/** Optional foot-contact notify for project-owned animation duplicates. Never changes gameplay. */
UCLASS(meta=(DisplayName="DarkLands Footstep"))
class DARKLANDS_API UDarkLandsFootstepNotify : public UAnimNotify
{
    GENERATED_BODY()
public:
    virtual void Notify(USkeletalMeshComponent* MeshComp,UAnimSequenceBase* Animation,const FAnimNotifyEventReference& EventReference) override;
};
