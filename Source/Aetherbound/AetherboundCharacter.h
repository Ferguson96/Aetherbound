#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Data/AetherboundDataTypes.h"
#include "AetherboundCharacter.generated.h"

class AAetherkinBase;
class ACraftingStation;
class AStorageChest;
class UBuildComponent;
class UCameraComponent;
class UCombatComponent;
class UCraftingComponent;
class UInputAction;
class UInputMappingContext;
class UInteractionComponent;
class UInventoryComponent;
class UPartyComponent;
class UQuestComponent;
class UResonanceComponent;
class USkillComponent;
class USpringArmComponent;
class UStaticMeshComponent;
class USurvivalComponent;
struct FInputActionValue;

UENUM(BlueprintType)
enum class EPlayerMenu : uint8
{
	None,
	Inventory,
	Crafting,
	Building,
	Storage
};

/** A short message on the HUD. */
struct FPlayerMessage
{
	FString Text;
	FLinearColor Color = FLinearColor::White;
	float ExpireTime = 0.f;
};

/**
 * Third-person player character. Owns the gameplay components and turns input into calls on them.
 *
 * Input: any action left empty gets a built-in one with default keys, so no input assets are needed.
 * To customise, assign your own actions plus a DefaultMappingContext in a Blueprint child.
 */
UCLASS()
class AETHERBOUND_API AAetherboundCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AAetherboundCharacter();

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	// ---- Capture ------------------------------------------------------------

	/** Capture attempt with the equipped capture device (one is used up), or bare-handed. */
	UFUNCTION(BlueprintCallable, Category = "Aetherkin|Capture")
	void AttemptCapture();

	/**
	 * Sphere-traces where the camera faces for a Weakened Aetherkin and tries to capture it.
	 * Costs CaptureStaminaCost per attempt. Taming level and a companion with the advantage add power.
	 */
	UFUNCTION(BlueprintCallable, Category = "Aetherkin|Capture")
	bool TryCaptureInFront(float CapturePower, float Range);

	/** Nearest Aetherkin still in the wild (Wild or Weakened) within MaxDistance, or null. */
	UFUNCTION(BlueprintPure, Category = "Aetherkin")
	AAetherkinBase* FindNearestWildAetherkin(float MaxDistance = 5000.f) const;

	/** Kill credit: XP, loot and quest progress. */
	void HandleAetherkinDefeated(AAetherkinBase* Aetherkin);

	// ---- Player services ----------------------------------------------------

	/** Adds an item with a message and quest credit. False (with a message) if there's no room. */
	bool GiveGatheredItem(FName ItemID, int32 Quantity);

	/** Shows a message on the HUD for a few seconds. */
	void ShowMessage(const FString& Message, const FLinearColor& Color = FLinearColor::White);
	const TArray<FPlayerMessage>& GetMessages() const { return Messages; }

	/** Restores all stats and control at the given place. Also used after death and when loading. */
	void Revive(const FTransform& Where);

	void SetRespawnPoint(const FTransform& Where) { RespawnTransform = Where; }
	const FTransform& GetRespawnPoint() const { return RespawnTransform; }

	// ---- Menus --------------------------------------------------------------

	/** Station may be null for hand crafting. */
	void OpenCraftingMenu(ACraftingStation* Station);
	void OpenStorageMenu(AStorageChest* Chest);
	void CloseMenus();
	EPlayerMenu GetOpenMenu() const { return OpenMenu; }
	int32 GetMenuPage() const { return MenuPage; }
	ACraftingStation* GetMenuStation() const { return MenuStation.Get(); }
	AStorageChest* GetMenuChest() const { return MenuChest.Get(); }

	static constexpr int32 MenuPageSize = 9;

	// ---- Debug --------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Debug")
	void SetDebugOverlayEnabled(bool bEnabled) { bShowDebugOverlay = bEnabled; }

	UFUNCTION(BlueprintPure, Category = "Debug")
	bool IsDebugOverlayEnabled() const { return bShowDebugOverlay; }

	// ---- Components ---------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	/** Simple body shown while no skeletal mesh is set. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlaceholderBody;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USurvivalComponent> SurvivalComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInventoryComponent> InventoryComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPartyComponent> PartyComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USkillComponent> SkillComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCombatComponent> CombatComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInteractionComponent> InteractionComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCraftingComponent> CraftingComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBuildComponent> BuildComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UQuestComponent> QuestComp;

	/** Companions near the player strengthen them: Fire damage, Earth defence, Air sprint speed, Water stamina, Light healing, Shadow capture power. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UResonanceComponent> ResonanceComp;

	// ---- Tuning -------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float BaseCapturePower = 35.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float CapturePowerPerTamingLevel = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float CaptureRange = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float CaptureTraceRadius = 80.f;

	/** Paid on every attempt, successful or not, so captures can't be spammed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float CaptureStaminaCost = 15.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float WalkSpeed = 600.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float SprintSpeed = 900.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float MinStaminaToSprint = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival")
	float RespawnDelay = 4.f;

	// ---- Input (optional asset overrides) -----------------------------------

	/** Needed only if you assign your own actions below. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> CaptureAction;

	/** Attack, or place the ghost in build mode. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InventoryAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> CraftAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> BuildAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> RotateAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> DemolishAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> RepairAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> CancelAction;

	/** Axis1D: the value is the slot number, 1-9. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SlotAction;

	/** Axis1D: positive = previous page. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> PageAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SaveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> LoadAction;

	/** Flip this if looking up/down feels inverted. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bInvertLookY = false;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

private:
	void BuildDefaultInput();
	void AddMappingContexts();

	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleSlot(const FInputActionValue& Value);
	void HandlePage(const FInputActionValue& Value);
	void HandlePrimary();
	void HandleInteract();
	void HandleCancel();
	void HandleRotate();
	void HandleDemolish();
	void HandleRepair();
	void HandleSave();
	void HandleLoad();
	void ToggleInventoryMenu();
	void ToggleCraftingMenu();
	void ToggleBuildMenu();
	void ToggleMenu(EPlayerMenu Menu);
	int32 GetMenuEntryCount() const;

	void StartSprint();
	void StopSprint();
	void Respawn();
	void UpdatePlayerResonance();

	UFUNCTION()
	void HandleStaminaDepleted();

	UFUNCTION()
	void HandleHealthDepleted();

	UFUNCTION()
	void HandleSkillLevelUp(ESkillType Skill, int32 NewLevel);

	UFUNCTION()
	void HandleQuestStarted(FName QuestID);

	UFUNCTION()
	void HandleQuestCompleted(FName QuestID);

	/** Holds the built-in keys for every action that wasn't assigned. */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> BuiltInMappingContext;

	TArray<FPlayerMessage> Messages;
	TWeakObjectPtr<ACraftingStation> MenuStation;
	TWeakObjectPtr<AStorageChest> MenuChest;
	EPlayerMenu OpenMenu = EPlayerMenu::None;
	int32 MenuPage = 0;
	FTransform RespawnTransform;
	FTimerHandle RespawnTimer;
	FTimerHandle ResonanceTimer;
	bool bShowDebugOverlay = false;
};
