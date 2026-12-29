#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AetherboundCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class USurvivalComponent;
class UInventoryComponent;
class UPartyComponent;
class UInputAction;
class UInputMappingContext;
class AAetherkinBase;
struct FInputActionValue;

/**
 * Third-person player character.
 *
 * Input: if DefaultMappingContext is left empty, a default keyboard/mouse + gamepad
 * scheme is built in C++ at runtime (WASD, mouse, Space, Left Shift, F), so the
 * game is playable without any input assets. Assign your own Input Actions AND a
 * Mapping Context in a Blueprint child to replace it.
 */
UCLASS()
class AETHERBOUND_API AAetherboundCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AAetherboundCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	// ---- Capture ------------------------------------------------------------

	/** Bare-handed capture attempt using BaseCapturePower and CaptureRange. */
	UFUNCTION(BlueprintCallable, Category = "Aetherkin|Capture")
	void AttemptCapture();

	/**
	 * Sphere-traces where the camera faces for a Weakened Aetherkin and tries to capture it.
	 * Costs CaptureStaminaCost per attempt. On success the Aetherkin joins the party and its world actor is hidden.
	 */
	UFUNCTION(BlueprintCallable, Category = "Aetherkin|Capture")
	bool TryCaptureInFront(float CapturePower, float Range);

	/** Nearest Aetherkin still in the wild (Wild or Weakened) within MaxDistance, or null. */
	UFUNCTION(BlueprintPure, Category = "Aetherkin")
	AAetherkinBase* FindNearestWildAetherkin(float MaxDistance = 5000.f) const;

	// ---- Debug --------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Debug")
	void SetDebugOverlayEnabled(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "Debug")
	bool IsDebugOverlayEnabled() const { return bShowDebugOverlay; }

	// ---- Components ---------------------------------------------------------

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USurvivalComponent> SurvivalComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInventoryComponent> InventoryComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UPartyComponent> PartyComp;

	// ---- Tuning -------------------------------------------------------------

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float BaseCapturePower = 35.f;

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

	// ---- Input (optional asset overrides) -----------------------------------

	/** Leave empty to use the built-in default controls. If set, all actions below must be set too. */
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

	/** Flip this if looking up/down feels inverted. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input")
	bool bInvertLookY = false;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void NotifyControllerChanged() override;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void StartSprint();
	void StopSprint();

	UFUNCTION()
	void HandleStaminaDepleted();

	UFUNCTION()
	void HandleHealthDepleted();

private:
	void BuildDefaultInputIfNeeded();
	void AddMappingContextToController();
	void DrawDebugOverlay() const;
	void ShowMessage(const FString& Message, const FColor& Color = FColor::White) const;

	bool bIsSprinting = false;
	bool bShowDebugOverlay = false;
	bool bDefaultInputBuilt = false;
};
