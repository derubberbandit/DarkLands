#include "DarkLandsReadinessAnimInstance.h"
#include "DarkLandsReadinessComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
void UDarkLandsReadinessAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);
    const auto* Character = Cast<ACharacter>(TryGetPawnOwner());
    const auto* Ready = Character ? Character->FindComponentByClass<UDarkLandsReadinessComponent>() : nullptr;
    const auto* Movement = Character ? Character->GetCharacterMovement() : nullptr;
    bReadinessOrientToMovement = Movement && Movement->bOrientRotationToMovement && (!Ready || !Ready->UsesCombatLocomotion());
    ReadinessLocalVelocity = Character ? Character->GetActorQuat().UnrotateVector(Character->GetVelocity()) : FVector::ZeroVector;
}
