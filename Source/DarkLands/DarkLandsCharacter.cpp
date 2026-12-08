#include "DarkLandsReadinessComponent.h"
#include "DarkLandsWeaponComponent.h"
#include "DarkLandsStaminaComponent.h"
#include "DarkLandsGaitComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "GameFramework/PlayerController.h"
#include "DarkLandsCharacter.h"
#include "DarkLandsCombatAnimationComponent.h"
#include "DarkLandsCombatAudioComponent.h"
// Copyright Epic Games, Inc. All Rights Reserved.

#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "DarkLands.h"
#include "DarkLandsMeleeComponent.h"
#include "DarkLandsHealthComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DarkLandsCharacterMovement.h"
#include "DarkLandsHitFeedbackComponent.h"
#include "DarkLandsDefenseComponent.h"

ADarkLandsCharacter::ADarkLandsCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UDarkLandsCharacterMovement>(ACharacter::CharacterMovementComponentName))
{
    CreateDefaultSubobject<UDarkLandsReadinessComponent>(TEXT("Readiness"));
    CreateDefaultSubobject<UDarkLandsWeaponComponent>(TEXT("Weapon"));
	Melee = CreateDefaultSubobject<UDarkLandsMeleeComponent>(TEXT("Melee"));
	Melee->bUsePhaseTiming = true;
	Melee->bEnableInputBuffer = true;
	Melee->bEnableSoftTargeting = true;
	Melee->bEnableHitstop = true;
	CreateDefaultSubobject<UDarkLandsHitFeedbackComponent>(TEXT("HitFeedback"));
    CreateDefaultSubobject<UDarkLandsCombatAnimationComponent>(TEXT("CombatAnimation"));
    CreateDefaultSubobject<UDarkLandsCombatAudioComponent>(TEXT("CombatAudio"));
	CreateDefaultSubobject<UDarkLandsDefenseComponent>(TEXT("Defense"));
	CreateDefaultSubobject<UDarkLandsStaminaComponent>(TEXT("Stamina"));
	CreateDefaultSubobject<UDarkLandsGaitComponent>(TEXT("Gait"));
	Health = CreateDefaultSubobject<UDarkLandsHealthComponent>(TEXT("Health"));
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void ADarkLandsCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ADarkLandsCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ADarkLandsCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ADarkLandsCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ADarkLandsCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ADarkLandsCharacter::Look);

		// Sprint toggle
		const auto* PC = Cast<APlayerController>(GetController());
		auto* Subsystem = PC ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr;
		auto* Gait = FindComponentByClass<UDarkLandsGaitComponent>();
		if (Subsystem && Gait)
		{
			SprintAction = NewObject<UInputAction>(this);
			SprintAction->ValueType = EInputActionValueType::Boolean;
			GaitMappingContext = NewObject<UInputMappingContext>(this);
			GaitMappingContext->MapKey(SprintAction, EKeys::LeftShift);
			GaitMappingContext->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
			Subsystem->AddMappingContext(GaitMappingContext, 1);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, Gait, &UDarkLandsGaitComponent::ToggleSprint);
		}
	}
	else
	{
		UE_LOG(LogDarkLands, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void ADarkLandsCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void ADarkLandsCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void ADarkLandsCharacter::DoMove(float Right, float Forward)
{
	if (!Health->IsAlive()) return;
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void ADarkLandsCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void ADarkLandsCharacter::DoJumpStart()
{
	if (const auto* Defense=FindComponentByClass<UDarkLandsDefenseComponent>(); Defense && !Defense->IsJumpAllowed()) return;
	if (!Health->IsAlive() || !Melee->IsJumpAllowed()) return;
	if (auto* Stamina = FindComponentByClass<UDarkLandsStaminaComponent>(); Stamina && !Stamina->CanAfford(Stamina->JumpCost)) { Stamina->TryConsume(Stamina->JumpCost, TEXT("Jump")); return; }
	// signal the character to jump
	Jump();
}

void ADarkLandsCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void ADarkLandsCharacter::BeginPlay()
{
	Super::BeginPlay();
	PlayerSpawnTransform = GetActorTransform();
	LivingMeshTransform = GetMesh()->GetRelativeTransform();
	Health->OnDeath.AddDynamic(this, &ADarkLandsCharacter::HandleDeath);
	if (!Health->IsAlive()) HandleDeath();
}

void ADarkLandsCharacter::HandleDeath()
{
	if (auto* Defense=FindComponentByClass<UDarkLandsDefenseComponent>()) Defense->ClearDefense(true);
	Melee->CancelAttack();
	StopJumping();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	if(auto* Presentation=FindComponentByClass<UDarkLandsCombatAnimationComponent>()) Presentation->PlayDeath();
}

void ADarkLandsCharacter::ResetPlayer()
{
    if(auto* Presentation=FindComponentByClass<UDarkLandsCombatAnimationComponent>()) Presentation->ResetPresentation();
	if (auto* Defense=FindComponentByClass<UDarkLandsDefenseComponent>()) Defense->ClearDefense();
	Melee->CancelAttack();
	StopJumping();
	GetCharacterMovement()->StopMovementImmediately();
	SetActorTransform(PlayerSpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
	GetMesh()->SetRelativeTransform(LivingMeshTransform);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Health->ResetHealth();
	if (auto* Gait=FindComponentByClass<UDarkLandsGaitComponent>()) Gait->ResetGait();
}


bool ADarkLandsCharacter::CanJumpInternal_Implementation() const
{
    const auto* Stamina = FindComponentByClass<UDarkLandsStaminaComponent>();
    return Super::CanJumpInternal_Implementation() && (!Stamina || Stamina->CanAfford(Stamina->JumpCost));
}
void ADarkLandsCharacter::OnJumped_Implementation()
{
    if (auto* Stamina = FindComponentByClass<UDarkLandsStaminaComponent>()) Stamina->TryConsume(Stamina->JumpCost, TEXT("Jump"));
    Super::OnJumped_Implementation();
}
