#include "AetherboundCharacter.h"
#include "Aetherbound.h"
#include "Building/CraftingStation.h"
#include "Building/StorageChest.h"
#include "Camera/CameraComponent.h"
#include "Components/BuildComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/CombatComponent.h"
#include "Components/CraftingComponent.h"
#include "Components/InteractionComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/PartyComponent.h"
#include "Components/QuestComponent.h"
#include "Components/ResonanceComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkillComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SurvivalComponent.h"
#include "Core/PlaceholderVisuals.h"
#include "Creatures/AetherkinBase.h"
#include "Data/AetherboundDataSubsystem.h"
#include "Engine/DamageEvents.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Interfaces/AetherkinInterface.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Save/AetherboundSaveSubsystem.h"
#include "TimerManager.h"

AAetherboundCharacter::AAetherboundCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.f, 500.f, 0.f);
	Movement->JumpZVelocity = 700.f;
	Movement->AirControl = 0.35f;
	Movement->MaxWalkSpeed = WalkSpeed;
	Movement->BrakingDecelerationWalking = 2000.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	PlaceholderBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderBody"));
	PlaceholderBody->SetupAttachment(RootComponent);
	PlaceholderBody->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SurvivalComp = CreateDefaultSubobject<USurvivalComponent>(TEXT("SurvivalComp"));
	InventoryComp = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComp"));
	PartyComp = CreateDefaultSubobject<UPartyComponent>(TEXT("PartyComp"));
	SkillComp = CreateDefaultSubobject<USkillComponent>(TEXT("SkillComp"));
	CombatComp = CreateDefaultSubobject<UCombatComponent>(TEXT("CombatComp"));
	InteractionComp = CreateDefaultSubobject<UInteractionComponent>(TEXT("InteractionComp"));
	CraftingComp = CreateDefaultSubobject<UCraftingComponent>(TEXT("CraftingComp"));
	BuildComp = CreateDefaultSubobject<UBuildComponent>(TEXT("BuildComp"));
	QuestComp = CreateDefaultSubobject<UQuestComponent>(TEXT("QuestComp"));

	ResonanceComp = CreateDefaultSubobject<UResonanceComponent>(TEXT("ResonanceComp"));
	ResonanceComp->Radius = 1500.f;
	ResonanceComp->BonusPerStrength = 0.12f;
	ResonanceComp->MaxBonus = 0.5f;
}

void AAetherboundCharacter::BeginPlay()
{
	// Bind before Super: it runs the components' BeginPlay, and quests start there.
	SurvivalComp->OnStaminaDepleted.AddDynamic(this, &AAetherboundCharacter::HandleStaminaDepleted);
	SurvivalComp->OnHealthDepleted.AddDynamic(this, &AAetherboundCharacter::HandleHealthDepleted);
	SkillComp->OnSkillLevelUp.AddDynamic(this, &AAetherboundCharacter::HandleSkillLevelUp);
	QuestComp->OnQuestStarted.AddDynamic(this, &AAetherboundCharacter::HandleQuestStarted);
	QuestComp->OnQuestCompleted.AddDynamic(this, &AAetherboundCharacter::HandleQuestCompleted);

	RespawnTransform = GetActorTransform();
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	if (!GetMesh()->GetSkeletalMeshAsset())
	{
		PlaceholderVisuals::Apply(PlaceholderBody, EPlaceholderShape::Cylinder, FVector(60.f, 60.f, 185.f), FLinearColor(0.55f, 0.6f, 0.7f));
	}

	Super::BeginPlay();
	GetWorldTimerManager().SetTimer(ResonanceTimer, this, &AAetherboundCharacter::UpdatePlayerResonance, 1.f, true);
}

// ---------------------------------------------------------------------------
// Input setup
// ---------------------------------------------------------------------------

void AAetherboundCharacter::BuildDefaultInput()
{
	if (BuiltInMappingContext)
	{
		return;
	}
	BuiltInMappingContext = NewObject<UInputMappingContext>(this, TEXT("BuiltInMappingContext"));
	UInputMappingContext* IMC = BuiltInMappingContext;

	// Creates the action if it's empty. Returns true if it did, meaning default keys are needed too.
	auto CreateIfEmpty = [this](TObjectPtr<UInputAction>& Action, const TCHAR* ActionName, EInputActionValueType Type)
	{
		if (Action)
		{
			return false;
		}
		Action = NewObject<UInputAction>(this, ActionName);
		Action->ValueType = Type;
		return true;
	};
	auto MapButton = [IMC, &CreateIfEmpty](TObjectPtr<UInputAction>& Action, const TCHAR* ActionName, const FKey& Key, const FKey& PadKey)
	{
		if (CreateIfEmpty(Action, ActionName, EInputActionValueType::Boolean))
		{
			IMC->MapKey(Action, Key);
			if (PadKey.IsValid())
			{
				IMC->MapKey(Action, PadKey);
			}
		}
	};
	auto MakeNegateY = [IMC]()
	{
		UInputModifierNegate* Modifier = NewObject<UInputModifierNegate>(IMC);
		Modifier->bX = false;
		Modifier->bY = true;
		Modifier->bZ = false;
		return Modifier;
	};

	if (CreateIfEmpty(MoveAction, TEXT("BuiltIn_Move"), EInputActionValueType::Axis2D))
	{
		// X = right, Y = forward. The swizzle's default order (YXZ) moves a key's value to Y.
		IMC->MapKey(MoveAction, EKeys::W).Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(IMC));
		FEnhancedActionKeyMapping& Back = IMC->MapKey(MoveAction, EKeys::S);
		Back.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(IMC));
		Back.Modifiers.Add(NewObject<UInputModifierNegate>(IMC));
		IMC->MapKey(MoveAction, EKeys::A).Modifiers.Add(NewObject<UInputModifierNegate>(IMC));
		IMC->MapKey(MoveAction, EKeys::D);
		IMC->MapKey(MoveAction, EKeys::Gamepad_Left2D).Modifiers.Add(NewObject<UInputModifierDeadZone>(IMC));
	}
	if (CreateIfEmpty(LookAction, TEXT("BuiltIn_Look"), EInputActionValueType::Axis2D))
	{
		IMC->MapKey(LookAction, EKeys::Mouse2D).Modifiers.Add(MakeNegateY());
		FEnhancedActionKeyMapping& Pad = IMC->MapKey(LookAction, EKeys::Gamepad_Right2D);
		Pad.Modifiers.Add(NewObject<UInputModifierDeadZone>(IMC));
		Pad.Modifiers.Add(MakeNegateY());
	}
	if (CreateIfEmpty(SlotAction, TEXT("BuiltIn_Slot"), EInputActionValueType::Axis1D))
	{
		const FKey NumberKeys[] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine };
		for (int32 i = 0; i < UE_ARRAY_COUNT(NumberKeys); ++i)
		{
			UInputModifierScalar* Scalar = NewObject<UInputModifierScalar>(IMC);
			Scalar->Scalar = FVector(i + 1.0);
			IMC->MapKey(SlotAction, NumberKeys[i]).Modifiers.Add(Scalar);
		}
	}
	if (CreateIfEmpty(PageAction, TEXT("BuiltIn_Page"), EInputActionValueType::Axis1D))
	{
		IMC->MapKey(PageAction, EKeys::MouseWheelAxis);
	}

	MapButton(JumpAction, TEXT("BuiltIn_Jump"), EKeys::SpaceBar, EKeys::Gamepad_FaceButton_Bottom);
	MapButton(SprintAction, TEXT("BuiltIn_Sprint"), EKeys::LeftShift, EKeys::Gamepad_LeftThumbstick);
	MapButton(CaptureAction, TEXT("BuiltIn_Capture"), EKeys::F, EKeys::Gamepad_FaceButton_Left);
	MapButton(AttackAction, TEXT("BuiltIn_Attack"), EKeys::LeftMouseButton, EKeys::Gamepad_RightTrigger);
	MapButton(InteractAction, TEXT("BuiltIn_Interact"), EKeys::E, EKeys::Gamepad_FaceButton_Top);
	MapButton(InventoryAction, TEXT("BuiltIn_Inventory"), EKeys::Tab, EKeys::Invalid);
	MapButton(CraftAction, TEXT("BuiltIn_Craft"), EKeys::C, EKeys::Invalid);
	MapButton(BuildAction, TEXT("BuiltIn_Build"), EKeys::B, EKeys::Invalid);
	MapButton(RotateAction, TEXT("BuiltIn_Rotate"), EKeys::R, EKeys::Invalid);
	MapButton(DemolishAction, TEXT("BuiltIn_Demolish"), EKeys::X, EKeys::Invalid);
	MapButton(RepairAction, TEXT("BuiltIn_Repair"), EKeys::T, EKeys::Invalid);
	MapButton(CancelAction, TEXT("BuiltIn_Cancel"), EKeys::RightMouseButton, EKeys::Gamepad_FaceButton_Right);
	MapButton(SaveAction, TEXT("BuiltIn_Save"), EKeys::F6, EKeys::Invalid);
	MapButton(LoadAction, TEXT("BuiltIn_Load"), EKeys::F7, EKeys::Invalid);
}

void AAetherboundCharacter::AddMappingContexts()
{
	const APlayerController* PC = Cast<APlayerController>(Controller);
	UEnhancedInputLocalPlayerSubsystem* Subsystem = PC ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()) : nullptr;
	if (!Subsystem)
	{
		return;
	}
	if (BuiltInMappingContext)
	{
		Subsystem->AddMappingContext(BuiltInMappingContext, 0);
	}
	if (DefaultMappingContext)
	{
		Subsystem->AddMappingContext(DefaultMappingContext, 1);
	}
}

void AAetherboundCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	if (Cast<APlayerController>(Controller))
	{
		BuildDefaultInput();
		AddMappingContexts();
	}
}

void AAetherboundCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	BuildDefaultInput();

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EnhancedInput)
	{
		UE_LOG(LogAetherbound, Error, TEXT("%s needs Enhanced Input. Check Config/DefaultInput.ini (DefaultInputComponentClass)."), *GetName());
		return;
	}

	EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAetherboundCharacter::HandleMove);
	EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &AAetherboundCharacter::HandleLook);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	EnhancedInput->BindAction(SprintAction, ETriggerEvent::Started, this, &AAetherboundCharacter::StartSprint);
	EnhancedInput->BindAction(SprintAction, ETriggerEvent::Completed, this, &AAetherboundCharacter::StopSprint);
	EnhancedInput->BindAction(CaptureAction, ETriggerEvent::Started, this, &AAetherboundCharacter::AttemptCapture);
	EnhancedInput->BindAction(AttackAction, ETriggerEvent::Started, this, &AAetherboundCharacter::HandlePrimary);
	EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &AAetherboundCharacter::HandleInteract);
	EnhancedInput->BindAction(InventoryAction, ETriggerEvent::Started, this, &AAetherboundCharacter::ToggleInventoryMenu);
	EnhancedInput->BindAction(CraftAction, ETriggerEvent::Started, this, &AAetherboundCharacter::ToggleCraftingMenu);
	EnhancedInput->BindAction(BuildAction, ETriggerEvent::Started, this, &AAetherboundCharacter::ToggleBuildMenu);
	EnhancedInput->BindAction(RotateAction, ETriggerEvent::Started, this, &AAetherboundCharacter::HandleRotate);
	EnhancedInput->BindAction(DemolishAction, ETriggerEvent::Started, this, &AAetherboundCharacter::HandleDemolish);
	EnhancedInput->BindAction(RepairAction, ETriggerEvent::Started, this, &AAetherboundCharacter::HandleRepair);
	EnhancedInput->BindAction(CancelAction, ETriggerEvent::Started, this, &AAetherboundCharacter::HandleCancel);
	EnhancedInput->BindAction(SlotAction, ETriggerEvent::Started, this, &AAetherboundCharacter::HandleSlot);
	EnhancedInput->BindAction(PageAction, ETriggerEvent::Started, this, &AAetherboundCharacter::HandlePage);
	EnhancedInput->BindAction(SaveAction, ETriggerEvent::Started, this, &AAetherboundCharacter::HandleSave);
	EnhancedInput->BindAction(LoadAction, ETriggerEvent::Started, this, &AAetherboundCharacter::HandleLoad);
}

// ---------------------------------------------------------------------------
// Input handlers
// ---------------------------------------------------------------------------

void AAetherboundCharacter::HandleMove(const FInputActionValue& Value)
{
	if (!Controller)
	{
		return;
	}
	const FVector2D Axis = Value.Get<FVector2D>();
	const FRotationMatrix YawMatrix(FRotator(0.f, Controller->GetControlRotation().Yaw, 0.f));
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Axis.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Axis.X);
}

void AAetherboundCharacter::HandleLook(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(bInvertLookY ? -Axis.Y : Axis.Y);
}

void AAetherboundCharacter::HandlePrimary()
{
	if (BuildComp->IsPlacing())
	{
		BuildComp->ConfirmPlacement();
	}
	else
	{
		CombatComp->TryAttack();
	}
}

void AAetherboundCharacter::HandleInteract()
{
	if (!SurvivalComp->IsDead())
	{
		InteractionComp->TryInteract();
	}
}

void AAetherboundCharacter::HandleCancel()
{
	BuildComp->StopPlacing();
	CloseMenus();
}

void AAetherboundCharacter::HandleRotate()
{
	BuildComp->RotateGhost();
}

void AAetherboundCharacter::HandleDemolish()
{
	// Only while building, so a stray key press can't wreck the base.
	if (BuildComp->IsPlacing() || OpenMenu == EPlayerMenu::Building)
	{
		BuildComp->DemolishAimed();
	}
}

void AAetherboundCharacter::HandleRepair()
{
	BuildComp->RepairAimed();
}

void AAetherboundCharacter::HandleSave()
{
	UAetherboundSaveSubsystem* SaveSystem = GetGameInstance()->GetSubsystem<UAetherboundSaveSubsystem>();
	const bool bSaved = SaveSystem && SaveSystem->SaveGame(this);
	ShowMessage(bSaved ? TEXT("Game saved.") : TEXT("Couldn't save."), bSaved ? FLinearColor::Green : FLinearColor::Red);
}

void AAetherboundCharacter::HandleLoad()
{
	UAetherboundSaveSubsystem* SaveSystem = GetGameInstance()->GetSubsystem<UAetherboundSaveSubsystem>();
	const bool bLoaded = SaveSystem && SaveSystem->LoadGame(this);
	ShowMessage(bLoaded ? TEXT("Game loaded.") : TEXT("No save to load on this map."), bLoaded ? FLinearColor::Green : FLinearColor::Yellow);
}

void AAetherboundCharacter::HandleSlot(const FInputActionValue& Value)
{
	const int32 Slot = FMath::RoundToInt32(Value.Get<float>()) - 1;
	if (Slot < 0 || Slot >= MenuPageSize || SurvivalComp->IsDead())
	{
		return;
	}
	const int32 Index = MenuPage * MenuPageSize + Slot;

	switch (OpenMenu)
	{
	case EPlayerMenu::Inventory:
		InventoryComp->UseSlot(Index);
		break;
	case EPlayerMenu::Crafting:
	{
		const TArray<FName> Recipes = CraftingComp->GetRecipesFor(MenuStation.Get());
		if (Recipes.IsValidIndex(Index))
		{
			CraftingComp->StartCraft(Recipes[Index], MenuStation.Get());
		}
		break;
	}
	case EPlayerMenu::Storage:
	{
		AStorageChest* Chest = MenuChest.Get();
		if (!Chest || GetDistanceTo(Chest) > CraftingComp->MaxStationDistance)
		{
			CloseMenus();
		}
		else
		{
			Chest->TakeSlot(this, Index);
		}
		break;
	}
	case EPlayerMenu::Building:
	{
		TArray<FName> Buildables;
		if (const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this))
		{
			Data->GetBuildables().GetKeys(Buildables);
		}
		if (Buildables.IsValidIndex(Index) && BuildComp->BeginPlacing(Buildables[Index]))
		{
			CloseMenus();
		}
		break;
	}
	default:
		if (Slot < PartyComp->GetPartySize() && !PartyComp->ToggleSummon(Slot))
		{
			ShowMessage(TEXT("That Aetherkin needs to rest."), FLinearColor::Yellow);
		}
		break;
	}
}

void AAetherboundCharacter::HandlePage(const FInputActionValue& Value)
{
	const int32 LastPage = FMath::Max(0, (GetMenuEntryCount() - 1) / MenuPageSize);
	MenuPage = FMath::Clamp(MenuPage + (Value.Get<float>() > 0.f ? -1 : 1), 0, LastPage);
}

// ---------------------------------------------------------------------------
// Menus
// ---------------------------------------------------------------------------

int32 AAetherboundCharacter::GetMenuEntryCount() const
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	switch (OpenMenu)
	{
	case EPlayerMenu::Inventory:	return InventoryComp->Slots.Num();
	case EPlayerMenu::Crafting:		return CraftingComp->GetRecipesFor(MenuStation.Get()).Num();
	case EPlayerMenu::Storage:		return MenuChest.IsValid() ? MenuChest->StorageComp->Slots.Num() : 0;
	case EPlayerMenu::Building:		return Data ? Data->GetBuildables().Num() : 0;
	default:						return 0;
	}
}

void AAetherboundCharacter::ToggleMenu(EPlayerMenu Menu)
{
	const bool bClose = OpenMenu == Menu;
	CloseMenus();
	if (!bClose && !SurvivalComp->IsDead())
	{
		BuildComp->StopPlacing();
		OpenMenu = Menu;
	}
}

void AAetherboundCharacter::ToggleInventoryMenu()
{
	ToggleMenu(EPlayerMenu::Inventory);
}

void AAetherboundCharacter::ToggleCraftingMenu()
{
	ToggleMenu(EPlayerMenu::Crafting);
}

void AAetherboundCharacter::ToggleBuildMenu()
{
	ToggleMenu(EPlayerMenu::Building);
}

void AAetherboundCharacter::OpenCraftingMenu(ACraftingStation* Station)
{
	CloseMenus();
	BuildComp->StopPlacing();
	OpenMenu = EPlayerMenu::Crafting;
	MenuStation = Station;
}

void AAetherboundCharacter::OpenStorageMenu(AStorageChest* Chest)
{
	CloseMenus();
	BuildComp->StopPlacing();
	OpenMenu = EPlayerMenu::Storage;
	MenuChest = Chest;
}

void AAetherboundCharacter::CloseMenus()
{
	OpenMenu = EPlayerMenu::None;
	MenuStation.Reset();
	MenuChest.Reset();
	MenuPage = 0;
}

// ---------------------------------------------------------------------------
// Movement and survival
// ---------------------------------------------------------------------------

void AAetherboundCharacter::StartSprint()
{
	if (SurvivalComp->IsDead() || !SurvivalComp->HasEnoughStamina(MinStaminaToSprint))
	{
		return;
	}
	SurvivalComp->SetSprinting(true);
	GetCharacterMovement()->MaxWalkSpeed = SprintSpeed * ResonanceComp->GetMultiplier(EAetherAffinity::Air);
}

void AAetherboundCharacter::StopSprint()
{
	SurvivalComp->SetSprinting(false);
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AAetherboundCharacter::HandleStaminaDepleted()
{
	StopSprint();
}

float AAetherboundCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float ActualDamage = Super::TakeDamage(DamageAmount / ResonanceComp->GetMultiplier(EAetherAffinity::Earth), DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage > 0.f)
	{
		SurvivalComp->AddHealth(-ActualDamage);
	}
	return ActualDamage;
}

void AAetherboundCharacter::HandleHealthDepleted()
{
	StopSprint();
	CloseMenus();
	BuildComp->StopPlacing();
	GetCharacterMovement()->DisableMovement();
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		DisableInput(PC);
	}

	ShowMessage(TEXT("You have fallen. Returning to your starting point..."), FLinearColor::Red);
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &AAetherboundCharacter::Respawn, FMath::Max(RespawnDelay, 0.1f), false);
}

void AAetherboundCharacter::UpdatePlayerResonance()
{
	if (SurvivalComp->IsDead())
	{
		return;
	}
	const float Light = ResonanceComp->GetStrength(EAetherAffinity::Light);
	if (Light > 0.f)
	{
		SurvivalComp->AddHealth(0.5f * Light);
	}
	const float Water = ResonanceComp->GetStrength(EAetherAffinity::Water);
	if (Water > 0.f && !SurvivalComp->IsSprinting())
	{
		SurvivalComp->AddStamina(3.f * Water);
	}
}

void AAetherboundCharacter::Respawn()
{
	Revive(RespawnTransform);
}

void AAetherboundCharacter::Revive(const FTransform& Where)
{
	GetWorldTimerManager().ClearTimer(RespawnTimer);
	SurvivalComp->RestoreAll();
	TeleportTo(Where.GetLocation(), Where.Rotator());
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	StopSprint();
	if (APlayerController* PC = Cast<APlayerController>(Controller))
	{
		EnableInput(PC);
	}
}

// ---------------------------------------------------------------------------
// Progress and messages
// ---------------------------------------------------------------------------

void AAetherboundCharacter::ShowMessage(const FString& Message, const FLinearColor& Color)
{
	UE_LOG(LogAetherbound, Log, TEXT("%s"), *Message);

	const float Now = GetWorld()->GetTimeSeconds();
	Messages.RemoveAll([Now](const FPlayerMessage& Entry) { return Entry.ExpireTime <= Now; });
	if (Messages.Num() >= 8)
	{
		Messages.RemoveAt(0);
	}

	FPlayerMessage& Entry = Messages.AddDefaulted_GetRef();
	Entry.Text = Message;
	Entry.Color = Color;
	Entry.ExpireTime = Now + 4.f;
}

bool AAetherboundCharacter::GiveGatheredItem(FName ItemID, int32 Quantity)
{
	if (!InventoryComp->AddItem(ItemID, Quantity))
	{
		ShowMessage(TEXT("Inventory is full."), FLinearColor::Yellow);
		return false;
	}

	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	ShowMessage(FString::Printf(TEXT("+%d %s"), Quantity, Data ? *Data->GetItemName(ItemID) : *ItemID.ToString()));
	QuestComp->NotifyEvent(EQuestObjectiveType::GatherItem, ItemID, Quantity);
	return true;
}

void AAetherboundCharacter::HandleSkillLevelUp(ESkillType Skill, int32 NewLevel)
{
	const FString SkillName = USkillComponent::GetSkillName(Skill);
	ShowMessage(FString::Printf(TEXT("%s is now level %d!"), *SkillName, NewLevel), FLinearColor(1.f, 0.8f, 0.2f));
	QuestComp->NotifyEvent(EQuestObjectiveType::ReachSkillLevel, FName(*SkillName), NewLevel);
}

void AAetherboundCharacter::HandleQuestStarted(FName QuestID)
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	if (const FQuestRow* Quest = Data ? Data->FindQuest(QuestID) : nullptr)
	{
		ShowMessage(FString::Printf(TEXT("New quest: %s"), *Quest->Title.ToString()), FLinearColor(0.4f, 0.8f, 1.f));
	}
}

void AAetherboundCharacter::HandleQuestCompleted(FName QuestID)
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	if (const FQuestRow* Quest = Data ? Data->FindQuest(QuestID) : nullptr)
	{
		ShowMessage(FString::Printf(TEXT("Quest complete: %s"), *Quest->Title.ToString()), FLinearColor(1.f, 0.8f, 0.2f));
	}
}

void AAetherboundCharacter::HandleAetherkinDefeated(AAetherkinBase* Aetherkin)
{
	if (!Aetherkin)
	{
		return;
	}
	SkillComp->AddXP(ESkillType::Combat, 10.f + 5.f * Aetherkin->Stats.Level);
	PartyComp->GrantGrowthXP(20.f + 10.f * Aetherkin->Stats.Level);
	GiveGatheredItem(TEXT("AetherShard"), 1);
	QuestComp->NotifyEvent(EQuestObjectiveType::DefeatAetherkin, FName(*AetherAffinity::ToString(Aetherkin->Affinity)), 1);
}

// ---------------------------------------------------------------------------
// Capture
// ---------------------------------------------------------------------------

void AAetherboundCharacter::AttemptCapture()
{
	const FItemRow* Device = InventoryComp->GetEquippedDeviceData();
	TryCaptureInFront(BaseCapturePower + (Device ? Device->CapturePower : 0.f), CaptureRange);
}

bool AAetherboundCharacter::TryCaptureInFront(float CapturePower, float Range)
{
	if (SurvivalComp->IsDead())
	{
		return false;
	}
	if (PartyComp->IsFull())
	{
		ShowMessage(TEXT("Party is full."), FLinearColor::Yellow);
		return false;
	}
	if (!SurvivalComp->HasEnoughStamina(CaptureStaminaCost))
	{
		ShowMessage(TEXT("Not enough stamina to capture."), FLinearColor::Yellow);
		return false;
	}

	// Aim where the camera is facing (flattened), from the middle of the body so small creatures are hit too.
	const FVector Direction = FRotator(0.f, GetControlRotation().Yaw, 0.f).Vector();
	const FVector Start = GetActorLocation();
	const FVector End = Start + Direction * Range;

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	TArray<AActor*> Ignored;
	Ignored.Add(this);
	TArray<FHitResult> Hits;
	UKismetSystemLibrary::SphereTraceMultiForObjects(this, Start, End, CaptureTraceRadius, ObjectTypes, false, Ignored,
		bShowDebugOverlay ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None, Hits, true);

	// First creature that isn't one of ours.
	AActor* Target = nullptr;
	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (HitActor && HitActor->GetOwner() != this && HitActor->GetClass()->ImplementsInterface(UAetherkinInterface::StaticClass()))
		{
			Target = HitActor;
			break;
		}
	}
	if (!Target)
	{
		ShowMessage(TEXT("No Aetherkin in range."), FLinearColor::Gray);
		return false;
	}

	// Don't capture through walls.
	FCollisionQueryParams SightParams(SCENE_QUERY_STAT(AetherCaptureSight), false, this);
	SightParams.AddIgnoredActor(Target);
	if (GetWorld()->LineTraceTestByChannel(Start, Target->GetActorLocation(), ECC_Visibility, SightParams))
	{
		ShowMessage(TEXT("No clear line of sight."), FLinearColor::Gray);
		return false;
	}

	if (IAetherkinInterface::Execute_GetState(Target) != EAetherkinState::Weakened)
	{
		ShowMessage(TEXT("Weaken it first."), FLinearColor::Yellow);
		return false;
	}

	SurvivalComp->AddStamina(-CaptureStaminaCost);
	if (!InventoryComp->EquippedDevice.IsNone())
	{
		InventoryComp->RemoveItem(InventoryComp->EquippedDevice, 1);
	}

	// Taming skill, and a summoned companion that has the affinity advantage, both help.
	const EAetherAffinity TargetAffinity = IAetherkinInterface::Execute_GetAffinity(Target);
	float TotalPower = CapturePower + CapturePowerPerTamingLevel * (SkillComp->GetLevel(ESkillType::Taming) - 1);
	TotalPower *= ResonanceComp->GetMultiplier(EAetherAffinity::Shadow);
	for (int32 i = 0; i < PartyComp->GetPartySize(); ++i)
	{
		const AAetherkinBase* Companion = PartyComp->GetSummonedActor(i);
		if (Companion && AetherAffinity::GetDamageMultiplier(Companion->Affinity, TargetAffinity) > 1.f)
		{
			TotalPower *= 1.25f;
			break;
		}
	}

	if (!IAetherkinInterface::Execute_TryCapture(Target, this, TotalPower))
	{
		ShowMessage(TEXT("It broke free!"), FLinearColor(1.f, 0.5f, 0.1f));
		SkillComp->AddXP(ESkillType::Taming, 5.f);
		return false;
	}

	SkillComp->AddXP(ESkillType::Taming, 40.f);
	PartyComp->GrantGrowthXP(30.f);
	QuestComp->NotifyEvent(EQuestObjectiveType::CaptureAetherkin, FName(*AetherAffinity::ToString(TargetAffinity)), 1);

	if (AAetherkinBase* Captured = Cast<AAetherkinBase>(Target))
	{
		const FString CapturedName = Captured->GetAetherkinName();
		PartyComp->AddAetherkin(Captured); // Stores it as data and removes the actor.
		ShowMessage(FString::Printf(TEXT("Captured %s! Press %d to summon it."), *CapturedName, PartyComp->GetPartySize()), FLinearColor::Green);
	}
	else
	{
		UE_LOG(LogAetherbound, Warning, TEXT("%s was captured but isn't an AAetherkinBase, so it can't join the party."), *Target->GetName());
	}
	return true;
}

AAetherkinBase* AAetherboundCharacter::FindNearestWildAetherkin(float MaxDistance) const
{
	AAetherkinBase* Nearest = nullptr;
	double BestDistSq = FMath::Square(static_cast<double>(MaxDistance));
	for (TActorIterator<AAetherkinBase> It(GetWorld()); It; ++It)
	{
		AAetherkinBase* Candidate = *It;
		const double DistSq = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
		if (Candidate->IsInWild() && !Candidate->IsDefeated() && DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			Nearest = Candidate;
		}
	}
	return Nearest;
}
