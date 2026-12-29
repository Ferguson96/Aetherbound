#include "AetherboundCharacter.h"
#include "Aetherbound.h"
#include "Components/SurvivalComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/PartyComponent.h"
#include "Components/CapsuleComponent.h"
#include "Creatures/AetherkinBase.h"
#include "Interfaces/AetherkinInterface.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/DamageEvents.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/KismetSystemLibrary.h"

AAetherboundCharacter::AAetherboundCharacter()
{
	// Tick is only used for the debug overlay; it's switched on with SetDebugOverlayEnabled.
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.f, 500.f, 0.f);
	Move->JumpZVelocity = 700.f;
	Move->AirControl = 0.35f;
	Move->MaxWalkSpeed = WalkSpeed;
	Move->BrakingDecelerationWalking = 2000.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	SurvivalComp = CreateDefaultSubobject<USurvivalComponent>(TEXT("SurvivalComp"));
	InventoryComp = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComp"));
	PartyComp = CreateDefaultSubobject<UPartyComponent>(TEXT("PartyComp"));
}

void AAetherboundCharacter::BeginPlay()
{
	Super::BeginPlay();

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

	SurvivalComp->OnStaminaDepleted.AddDynamic(this, &AAetherboundCharacter::HandleStaminaDepleted);
	SurvivalComp->OnHealthDepleted.AddDynamic(this, &AAetherboundCharacter::HandleHealthDepleted);
}

void AAetherboundCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bShowDebugOverlay)
	{
		DrawDebugOverlay();
	}
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

void AAetherboundCharacter::BuildDefaultInputIfNeeded()
{
	if (DefaultMappingContext || bDefaultInputBuilt)
	{
		return; // Designer-supplied input assets, or already built.
	}
	bDefaultInputBuilt = true;

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, Name);
		Action->ValueType = Type;
		return Action;
	};

	MoveAction = MakeAction(TEXT("IA_Move_Default"), EInputActionValueType::Axis2D);
	LookAction = MakeAction(TEXT("IA_Look_Default"), EInputActionValueType::Axis2D);
	JumpAction = MakeAction(TEXT("IA_Jump_Default"), EInputActionValueType::Boolean);
	SprintAction = MakeAction(TEXT("IA_Sprint_Default"), EInputActionValueType::Boolean);
	CaptureAction = MakeAction(TEXT("IA_Capture_Default"), EInputActionValueType::Boolean);

	UInputMappingContext* IMC = NewObject<UInputMappingContext>(this, TEXT("IMC_Default_Runtime"));

	auto Swizzle = [IMC]() { return NewObject<UInputModifierSwizzleAxis>(IMC); }; // default order YXZ: X key value -> Y axis
	auto Negate = [IMC]() { return NewObject<UInputModifierNegate>(IMC); };
	auto NegateY = [IMC]()
	{
		UInputModifierNegate* N = NewObject<UInputModifierNegate>(IMC);
		N->bX = false;
		N->bY = true;
		N->bZ = false;
		return N;
	};
	auto DeadZone = [IMC]() { return NewObject<UInputModifierDeadZone>(IMC); };

	// Move: WASD builds a 2D vector (X = right, Y = forward).
	IMC->MapKey(MoveAction, EKeys::W).Modifiers.Add(Swizzle());
	{
		FEnhancedActionKeyMapping& S = IMC->MapKey(MoveAction, EKeys::S);
		S.Modifiers.Add(Swizzle());
		S.Modifiers.Add(Negate());
	}
	IMC->MapKey(MoveAction, EKeys::A).Modifiers.Add(Negate());
	IMC->MapKey(MoveAction, EKeys::D);
	IMC->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(DeadZone());

	// Look
	IMC->MapKey(LookAction, EKeys::Mouse2D).Modifiers.Add(NegateY());
	{
		FEnhancedActionKeyMapping& Pad = IMC->MapKey(LookAction, EKeys::Gamepad_Right2D);
		Pad.Modifiers.Add(DeadZone());
		Pad.Modifiers.Add(NegateY());
	}

	// Buttons
	IMC->MapKey(JumpAction, EKeys::SpaceBar);
	IMC->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	IMC->MapKey(SprintAction, EKeys::LeftShift);
	IMC->MapKey(SprintAction, EKeys::Gamepad_LeftThumbstick);
	IMC->MapKey(CaptureAction, EKeys::F);
	IMC->MapKey(CaptureAction, EKeys::Gamepad_FaceButton_Left);

	DefaultMappingContext = IMC;
}

void AAetherboundCharacter::AddMappingContextToController()
{
	const APlayerController* PC = Cast<APlayerController>(Controller);
	if (!PC || !DefaultMappingContext)
	{
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
	{
		Subsystem->RemoveMappingContext(DefaultMappingContext);
		Subsystem->AddMappingContext(DefaultMappingContext, 0);
	}
}

void AAetherboundCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	BuildDefaultInputIfNeeded();
	AddMappingContextToController();
}

void AAetherboundCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	BuildDefaultInputIfNeeded();

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		UE_LOG(LogAetherbound, Error, TEXT("%s needs Enhanced Input. Check Config/DefaultInput.ini (DefaultInputComponentClass)."), *GetName());
		return;
	}

	if (!MoveAction || !LookAction || !JumpAction || !SprintAction || !CaptureAction)
	{
		UE_LOG(LogAetherbound, Warning, TEXT("%s: a custom DefaultMappingContext is set but some Input Actions are empty; those controls won't work."), *GetName());
	}

	if (MoveAction)    EIC->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAetherboundCharacter::Move);
	if (LookAction)    EIC->BindAction(LookAction, ETriggerEvent::Triggered, this, &AAetherboundCharacter::Look);
	if (JumpAction)
	{
		EIC->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EIC->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}
	if (SprintAction)
	{
		EIC->BindAction(SprintAction, ETriggerEvent::Started, this, &AAetherboundCharacter::StartSprint);
		EIC->BindAction(SprintAction, ETriggerEvent::Completed, this, &AAetherboundCharacter::StopSprint);
	}
	if (CaptureAction) EIC->BindAction(CaptureAction, ETriggerEvent::Started, this, &AAetherboundCharacter::AttemptCapture);

	// In case the controller was assigned before input was set up.
	AddMappingContextToController();
}

void AAetherboundCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	if (!Controller)
	{
		return;
	}

	const FRotator YawRotation(0.f, Controller->GetControlRotation().Yaw, 0.f);
	const FRotationMatrix YawMatrix(YawRotation);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Input.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Input.X);
}

void AAetherboundCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();
	AddControllerYawInput(Input.X);
	AddControllerPitchInput(bInvertLookY ? -Input.Y : Input.Y);
}

void AAetherboundCharacter::StartSprint()
{
	if (SurvivalComp->IsDead() || !SurvivalComp->HasEnoughStamina(MinStaminaToSprint))
	{
		return;
	}

	bIsSprinting = true;
	SurvivalComp->SetSprinting(true);
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AAetherboundCharacter::StopSprint()
{
	bIsSprinting = false;
	SurvivalComp->SetSprinting(false);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AAetherboundCharacter::HandleStaminaDepleted()
{
	StopSprint();
}

void AAetherboundCharacter::HandleHealthDepleted()
{
	StopSprint();
	GetCharacterMovement()->DisableMovement();

	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		DisableInput(PC);
	}

	ShowMessage(TEXT("You have died. (Respawn is not implemented yet.)"), FColor::Red);
}

float AAetherboundCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage > 0.f)
	{
		SurvivalComp->AddHealth(-ActualDamage);
	}
	return ActualDamage;
}

// ---------------------------------------------------------------------------
// Capture
// ---------------------------------------------------------------------------

void AAetherboundCharacter::AttemptCapture()
{
	TryCaptureInFront(BaseCapturePower, CaptureRange);
}

bool AAetherboundCharacter::TryCaptureInFront(float CapturePower, float Range)
{
	if (SurvivalComp->IsDead())
	{
		return false;
	}
	if (PartyComp->IsFull())
	{
		ShowMessage(TEXT("Party is full."), FColor::Yellow);
		return false;
	}
	if (!SurvivalComp->HasEnoughStamina(CaptureStaminaCost))
	{
		ShowMessage(TEXT("Not enough stamina to capture."), FColor::Yellow);
		return false;
	}

	// Aim where the camera is facing (flattened), starting from chest height.
	const FVector Direction = FRotator(0.f, GetControlRotation().Yaw, 0.f).Vector();
	const FVector Start = GetActorLocation() + FVector(0.f, 0.f, 50.f);
	const FVector End = Start + Direction * Range;

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

	TArray<AActor*> Ignored;
	Ignored.Add(this);

	TArray<FHitResult> Hits;
	UKismetSystemLibrary::SphereTraceMultiForObjects(this, Start, End, CaptureTraceRadius, ObjectTypes, false, Ignored,
		bShowDebugOverlay ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None, Hits, true);

	AActor* Target = nullptr;
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (HitActor && HitActor->GetClass()->ImplementsInterface(UAetherkinInterface::StaticClass()))
		{
			Target = HitActor;
			break;
		}
	}

	if (!Target)
	{
		ShowMessage(TEXT("No Aetherkin in range."), FColor::Silver);
		return false;
	}

	// Don't capture through walls.
	FCollisionQueryParams LosParams(SCENE_QUERY_STAT(AetherCaptureLOS), false, this);
	LosParams.AddIgnoredActor(Target);
	if (GetWorld()->LineTraceTestByChannel(Start, Target->GetActorLocation(), ECC_Visibility, LosParams))
	{
		ShowMessage(TEXT("No clear line of sight."), FColor::Silver);
		return false;
	}

	if (IAetherkinInterface::Execute_GetState(Target) != EAetherkinState::Weakened)
	{
		ShowMessage(FString::Printf(TEXT("%s must be Weakened before it can be captured."), *Target->GetName()), FColor::Yellow);
		return false;
	}

	SurvivalComp->AddStamina(-CaptureStaminaCost);

	if (!IAetherkinInterface::Execute_TryCapture(Target, this, CapturePower))
	{
		ShowMessage(FString::Printf(TEXT("%s broke free!"), *Target->GetName()), FColor::Orange);
		return false;
	}

	AAetherkinBase* Captured = Cast<AAetherkinBase>(Target);
	if (!Captured)
	{
		UE_LOG(LogAetherbound, Warning, TEXT("%s was captured but isn't an AAetherkinBase, so it can't join the party."), *Target->GetName());
		return true;
	}

	PartyComp->AddAetherkin(Captured);

	// Until Aetherkin have a stored-data form, the world actor is just hidden.
	Captured->SetActorHiddenInGame(true);
	Captured->SetActorEnableCollision(false);

	ShowMessage(FString::Printf(TEXT("Captured %s! Party: %d/%d"), *Captured->GetName(), PartyComp->GetPartySize(), PartyComp->MaxPartySize), FColor::Green);
	return true;
}

AAetherkinBase* AAetherboundCharacter::FindNearestWildAetherkin(float MaxDistance) const
{
	AAetherkinBase* Nearest = nullptr;
	float BestDistSq = FMath::Square(MaxDistance);

	for (TActorIterator<AAetherkinBase> It(GetWorld()); It; ++It)
	{
		AAetherkinBase* Candidate = *It;
		if (!Candidate->IsInWild() || Candidate->IsDefeated())
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
		if (DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			Nearest = Candidate;
		}
	}
	return Nearest;
}

// ---------------------------------------------------------------------------
// Debug
// ---------------------------------------------------------------------------

void AAetherboundCharacter::SetDebugOverlayEnabled(bool bEnabled)
{
	bShowDebugOverlay = bEnabled;
	SetActorTickEnabled(bEnabled);
}

void AAetherboundCharacter::DrawDebugOverlay() const
{
	if (!GEngine)
	{
		return;
	}

	// Fixed keys so each line replaces itself every frame instead of stacking.
	int32 Key = 7000;
	auto Line = [&Key](const FString& Text, const FColor& Color = FColor::Cyan)
	{
		GEngine->AddOnScreenDebugMessage(Key++, 0.f, Color, Text);
	};

	Line(FString::Printf(TEXT("HP %.0f/%.0f  Hunger %.0f  Thirst %.0f  Stamina %.0f%s"),
		SurvivalComp->CurrentHealth, SurvivalComp->MaxHealth,
		SurvivalComp->CurrentHunger, SurvivalComp->CurrentThirst, SurvivalComp->CurrentStamina,
		bIsSprinting ? TEXT("  [SPRINT]") : TEXT("")));

	Line(FString::Printf(TEXT("Party %d/%d"), PartyComp->GetPartySize(), PartyComp->MaxPartySize));
	for (int32 i = 0; i < PartyComp->GetPartySize(); ++i)
	{
		if (const AAetherkinBase* Kin = PartyComp->GetAetherkinAt(i))
		{
			Line(FString::Printf(TEXT("  %d: %s (%s, Lv %d)"), i + 1, *Kin->GetName(),
				*UEnum::GetDisplayValueAsText(Kin->Affinity).ToString(), Kin->Stats.Level));
		}
	}

	Line(FString::Printf(TEXT("Inventory %d/%d slots"), InventoryComp->Slots.Num(), InventoryComp->MaxSlots));

	if (const AAetherkinBase* Nearest = FindNearestWildAetherkin())
	{
		Line(FString::Printf(TEXT("Nearest: %s  %s  HP %.0f/%.0f  %.0fm"), *Nearest->GetName(),
			*UEnum::GetDisplayValueAsText(Nearest->CurrentState).ToString(),
			Nearest->Stats.CurrentHealth, Nearest->Stats.MaxHealth,
			FVector::Dist(GetActorLocation(), Nearest->GetActorLocation()) / 100.f), FColor::Yellow);
	}
}

void AAetherboundCharacter::ShowMessage(const FString& Message, const FColor& Color) const
{
	UE_LOG(LogAetherbound, Log, TEXT("%s"), *Message);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, Color, Message);
	}
}
