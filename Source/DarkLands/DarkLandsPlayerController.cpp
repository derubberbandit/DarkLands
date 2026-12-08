#include "DarkLandsReadinessComponent.h"
#include "DarkLandsWeaponComponent.h"
#include "DarkLandsPlayerController.h"
#include "DarkLands.h"
#include "DarkLandsInspectableActor.h"
#include "DarkLandsIntroWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "DarkLandsMeleeComponent.h"
#include "DarkLandsTrainingTarget.h"
#include "EngineUtils.h"
#include "DarkLandsCharacter.h"
#include "DarkLandsHealthComponent.h"
#include "DarkLandsEnemyCharacter.h"
#include "DarkLandsDefenseComponent.h"

ADarkLandsPlayerController::ADarkLandsPlayerController()
{
    PromptWidgetClass = UDarkLandsIntroWidget::StaticClass();
    WakeText = FText::FromString(TEXT("Cold stone. Salt in the air.\nI cannot remember my name."));
}

void ADarkLandsPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalPlayerController()) return;
    bShowMouseCursor = false;
    SetInputMode(FInputModeGameOnly());
    if (PromptWidgetClass)
    {
        PromptWidget = CreateWidget<UDarkLandsIntroWidget>(this, PromptWidgetClass);
        if (PromptWidget) PromptWidget->AddToPlayerScreen();
    }
    if (bEnableWakeFade && WakeFadeDuration > 0.f && PlayerCameraManager)
        PlayerCameraManager->StartCameraFade(1.f, 0.f, WakeFadeDuration, FLinearColor::Black, false, false);
    ShowMessage(WakeText, WakeTextDuration);
    UpdateHealthDisplay(0.f, 0.f);
    UE_LOG(LogDarkLands, Display, TEXT("Opening started; third-person controls ready."));
}

void ADarkLandsPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();
    if (!IsLocalPlayerController()) return;
    auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
    auto* Enhanced = Cast<UEnhancedInputComponent>(InputComponent);
    if (!Subsystem || !Enhanced) return;
    // Same mapping-context setup as Epic's base Third Person controller.
    for (UInputMappingContext* Context : DefaultMappingContexts)
        if (Context) Subsystem->AddMappingContext(Context, 0);

    IntroMappingContext = NewObject<UInputMappingContext>(this);
    InteractAction = NewObject<UInputAction>(this);
    RestartAction = NewObject<UInputAction>(this);
    InteractAction->ValueType = EInputActionValueType::Boolean;
    RestartAction->ValueType = EInputActionValueType::Boolean;
    IntroMappingContext->MapKey(InteractAction, EKeys::E);
    IntroMappingContext->MapKey(InteractAction, EKeys::Gamepad_FaceButton_Left);
    IntroMappingContext->MapKey(RestartAction, EKeys::R);
    AttackAction = NewObject<UInputAction>(this);
    AttackAction->ValueType = EInputActionValueType::Boolean;
    IntroMappingContext->MapKey(AttackAction, EKeys::LeftMouseButton);
    Enhanced->BindAction(AttackAction, ETriggerEvent::Started, this, &ADarkLandsPlayerController::Attack);
    UnarmedAction = NewObject<UInputAction>(this);
    SwordAction = NewObject<UInputAction>(this);
    UnarmedAction->ValueType = SwordAction->ValueType = EInputActionValueType::Boolean;
    IntroMappingContext->MapKey(UnarmedAction, EKeys::One);
    IntroMappingContext->MapKey(SwordAction, EKeys::Two);
    Enhanced->BindAction(UnarmedAction, ETriggerEvent::Started, this, &ADarkLandsPlayerController::EquipUnarmed);
    Enhanced->BindAction(SwordAction, ETriggerEvent::Started, this, &ADarkLandsPlayerController::EquipSword);
    ReadinessAction = NewObject<UInputAction>(this);
    ReadinessAction->ValueType = EInputActionValueType::Boolean;
    IntroMappingContext->MapKey(ReadinessAction,EKeys::X);
    Enhanced->BindAction(ReadinessAction,ETriggerEvent::Started,this,&ADarkLandsPlayerController::ToggleReadiness);
    BlockAction=NewObject<UInputAction>(this);
    BlockAction->ValueType=EInputActionValueType::Boolean;
    IntroMappingContext->MapKey(BlockAction,EKeys::RightMouseButton);
    Enhanced->BindAction(BlockAction,ETriggerEvent::Started,this,&ADarkLandsPlayerController::BeginBlock);
    Enhanced->BindAction(BlockAction,ETriggerEvent::Completed,this,&ADarkLandsPlayerController::EndBlock);
    Enhanced->BindAction(BlockAction,ETriggerEvent::Canceled,this,&ADarkLandsPlayerController::EndBlock);
    DodgeAction=NewObject<UInputAction>(this);
    DodgeAction->ValueType=EInputActionValueType::Boolean;
    IntroMappingContext->MapKey(DodgeAction,EKeys::LeftAlt);
    Enhanced->BindAction(DodgeAction,ETriggerEvent::Started,this,&ADarkLandsPlayerController::Dodge);
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    ResetTargetsAction = NewObject<UInputAction>(this);
    ResetTargetsAction->ValueType = EInputActionValueType::Boolean;
    IntroMappingContext->MapKey(ResetTargetsAction, EKeys::F6);
    Enhanced->BindAction(ResetTargetsAction, ETriggerEvent::Started, this, &ADarkLandsPlayerController::ResetTrainingTargets);
#endif
    Subsystem->AddMappingContext(IntroMappingContext, 1);
    Enhanced->BindAction(InteractAction, ETriggerEvent::Started, this, &ADarkLandsPlayerController::Interact);
    Enhanced->BindAction(RestartAction, ETriggerEvent::Started, this, &ADarkLandsPlayerController::RestartOpening);
}

void ADarkLandsPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearTimer(MessageTimer);
    if (ObservedHealth.IsValid()) ObservedHealth->OnHealthChanged.RemoveDynamic(this, &ADarkLandsPlayerController::UpdateHealthDisplay);
    if (auto* LocalPlayer = GetLocalPlayer())
        if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
        {
            if (IntroMappingContext) Subsystem->RemoveMappingContext(IntroMappingContext);
            for (UInputMappingContext* Context : DefaultMappingContexts)
                if (Context) Subsystem->RemoveMappingContext(Context);
        }
    if (PromptWidget) PromptWidget->RemoveFromParent();
    Super::EndPlay(Reason);
}

void ADarkLandsPlayerController::ShowMessage(const FText& Text, float Duration)
{
    GetWorldTimerManager().ClearTimer(MessageTimer);
    CurrentMessage = Duration > 0.f ? Text : FText::GetEmpty();
    RefreshPrompt();
    if (!CurrentMessage.IsEmpty())
        GetWorldTimerManager().SetTimer(MessageTimer, this, &ADarkLandsPlayerController::FinishMessage, Duration, false);
}

void ADarkLandsPlayerController::FinishMessage()
{
    CurrentMessage = FText::GetEmpty();
    RefreshPrompt();
}

FText ADarkLandsPlayerController::GetDisplayedPrompt() const
{
    return PromptWidget ? PromptWidget->GetPrompt() : FText::GetEmpty();
}

void ADarkLandsPlayerController::SetNearbyInspectable(ADarkLandsInspectableActor* Actor)
{
    NearbyInspectable = Actor;
    RefreshPrompt();
}

void ADarkLandsPlayerController::ClearNearbyInspectable(ADarkLandsInspectableActor* Actor)
{
    if (NearbyInspectable.Get() == Actor) NearbyInspectable.Reset();
    RefreshPrompt();
}

void ADarkLandsPlayerController::RefreshPrompt()
{
    FText Text = CurrentMessage;
    if (Text.IsEmpty() && NearbyInspectable.IsValid()) Text = NearbyInspectable->Prompt;
    if (PromptWidget) PromptWidget->SetPrompt(Text);
}

void ADarkLandsPlayerController::Interact()
{
    APawn* PlayerPawn = GetPawn();
    if (!PlayerPawn) return;
    FVector ViewLocation;
    FRotator ViewRotation;
    GetPlayerViewPoint(ViewLocation, ViewRotation);
    FHitResult Hit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(OpeningInteraction), false, PlayerPawn);
    GetWorld()->LineTraceSingleByChannel(Hit, ViewLocation, ViewLocation + ViewRotation.Vector() * 1200.f, ECC_Visibility, Params);
    auto* Object = Cast<ADarkLandsInspectableActor>(Hit.GetActor());
    // A nearby object remains easy to use with a third-person offset camera,
    // but still requires visibility from the player's eyes and a forward-facing view.
    if (!Object && NearbyInspectable.IsValid())
    {
        Object = NearbyInspectable.Get();
        const FVector ToObject = (Object->GetActorLocation() - ViewLocation).GetSafeNormal();
        if (FVector::DotProduct(ViewRotation.Vector(), ToObject) < 0.65f) Object = nullptr;
    }
    if (!Object || FVector::Dist(PlayerPawn->GetActorLocation(), Object->GetActorLocation()) > InteractionReach) return;
    FHitResult VisibilityHit;
    GetWorld()->LineTraceSingleByChannel(VisibilityHit, PlayerPawn->GetPawnViewLocation(), Object->GetActorLocation(), ECC_Visibility, Params);
    if (VisibilityHit.bBlockingHit && VisibilityHit.GetActor() != Object) return;
    ShowMessage(Object->Response, Object->ResponseDuration);
    UE_LOG(LogDarkLands, Display, TEXT("Inspected %s"), *Object->GetName());
}

void ADarkLandsPlayerController::RestartOpening()
{
    UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

void ADarkLandsPlayerController::Attack()
{
    if (APawn* ControlledPawn = GetPawn())
        if (auto* Melee = ControlledPawn->FindComponentByClass<UDarkLandsMeleeComponent>()) Melee->RequestAttack();
}

void ADarkLandsPlayerController::BeginBlock()
{
    if (APawn* ControlledPawn=GetPawn()) if (auto* Defense=ControlledPawn->FindComponentByClass<UDarkLandsDefenseComponent>()) Defense->BeginGuard();
}
void ADarkLandsPlayerController::EndBlock()
{
    if (APawn* ControlledPawn=GetPawn()) if (auto* Defense=ControlledPawn->FindComponentByClass<UDarkLandsDefenseComponent>()) Defense->EndGuard();
}
void ADarkLandsPlayerController::Dodge()
{
    if (APawn* ControlledPawn=GetPawn()) if (auto* Defense=ControlledPawn->FindComponentByClass<UDarkLandsDefenseComponent>()) Defense->RequestDodge();
}

void ADarkLandsPlayerController::ResetTrainingTargets()
{
#if !(UE_BUILD_SHIPPING || UE_BUILD_TEST)
    // Cancel/restore enemies first; player health is restored only once attacks are gone.
    for (TActorIterator<ADarkLandsEnemyCharacter> It(GetWorld()); It; ++It) It->ResetEnemy();
    if (auto* PlayerCharacter = Cast<ADarkLandsCharacter>(GetPawn())) PlayerCharacter->ResetPlayer();
    for (TActorIterator<ADarkLandsTrainingTarget> It(GetWorld()); It; ++It) It->ResetTarget();
    ShowMessage(FText::FromString(TEXT("Encounter reset. LMB: strike | F6: reset encounter")), 3.f);
#endif
}

void ADarkLandsPlayerController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    if (ObservedHealth.IsValid()) ObservedHealth->OnHealthChanged.RemoveDynamic(this, &ADarkLandsPlayerController::UpdateHealthDisplay);
    ObservedHealth = InPawn ? InPawn->FindComponentByClass<UDarkLandsHealthComponent>() : nullptr;
    if (ObservedHealth.IsValid()) ObservedHealth->OnHealthChanged.AddUniqueDynamic(this, &ADarkLandsPlayerController::UpdateHealthDisplay);
    UpdateHealthDisplay(0.f,0.f);
}

void ADarkLandsPlayerController::OnUnPossess()
{
    if (APawn* ControlledPawn = GetPawn()) if (auto* Readiness = ControlledPawn->FindComponentByClass<UDarkLandsReadinessComponent>()) Readiness->ResetReadiness();
    if (APawn* ControlledPawn=GetPawn()) if (auto* Defense=ControlledPawn->FindComponentByClass<UDarkLandsDefenseComponent>()) Defense->ClearDefense();
    if (ObservedHealth.IsValid()) ObservedHealth->OnHealthChanged.RemoveDynamic(this, &ADarkLandsPlayerController::UpdateHealthDisplay);
    ObservedHealth.Reset();
    Super::OnUnPossess();
}

void ADarkLandsPlayerController::UpdateHealthDisplay(float, float)
{
    if (PromptWidget && ObservedHealth.IsValid()) PromptWidget->SetPlayerHealth(ObservedHealth->CurrentHealth, ObservedHealth->MaxHealth);
}

FText ADarkLandsPlayerController::GetDisplayedHealth() const
{
    return PromptWidget ? PromptWidget->GetHealthText() : FText::GetEmpty();
}

void ADarkLandsPlayerController::ToggleReadiness()
{
    if (APawn* ControlledPawn = GetPawn())
        if (auto* Readiness = ControlledPawn->FindComponentByClass<UDarkLandsReadinessComponent>()) Readiness->ToggleReadiness();
}

void ADarkLandsPlayerController::EquipUnarmed()
{
    if (APawn* ControlledPawn = GetPawn()) if (auto* Weapon = ControlledPawn->FindComponentByClass<UDarkLandsWeaponComponent>()) Weapon->EquipUnarmed();
}
void ADarkLandsPlayerController::EquipSword()
{
    if (APawn* ControlledPawn = GetPawn()) if (auto* Weapon = ControlledPawn->FindComponentByClass<UDarkLandsWeaponComponent>()) Weapon->EquipSword();
}
