#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AetherkinTypes.h"
#include "Interfaces/AetherkinInterface.h"
#include "Interfaces/InteractableInterface.h"
#include "AetherkinBase.generated.h"

class AAetherboundCharacter;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAetherkinStateChanged, EAetherkinState, OldState, EAetherkinState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAetherkinHealthChanged, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAetherkinDefeated, AActor*, DefeatedBy);

/**
 * Base class for every elemental spirit-creature.
 *
 * Capture flow: Wild -> (damage below WeakenedHealthThreshold) -> Weakened -> TryCapture -> Captured -> Bonded (stored in party) <-> Active (summoned).
 * Damage is applied through the standard engine path (UGameplayStatics::ApplyDamage / TakeDamage).
 */
UCLASS()
class AETHERBOUND_API AAetherkinBase : public ACharacter, public IAetherkinInterface, public IInteractableInterface
{
	GENERATED_BODY()

public:
	AAetherkinBase();

	// IAetherkinInterface
	virtual EAetherAffinity GetAffinity_Implementation() const override;
	virtual EAetherkinState GetState_Implementation() const override;
	virtual void SetState_Implementation(EAetherkinState NewState) override;
	virtual float GetCaptureResistance_Implementation() const override;
	virtual bool TryCapture_Implementation(AActor* Capturer, float CapturePower) override;

	// IInteractableInterface: the owner can tell a summoned Aetherkin to stay or follow.
	virtual FText GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const override;
	virtual void Interact_Implementation(AAetherboundCharacter* Player) override;

	// AActor
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Drops a Wild Aetherkin straight to Weakened (health is lowered to the threshold). Mainly for debugging / scripted events. */
	UFUNCTION(BlueprintCallable, Category = "Aetherkin")
	void ForceWeaken();

	UFUNCTION(BlueprintPure, Category = "Aetherkin")
	float GetHealthPercent() const;

	UFUNCTION(BlueprintPure, Category = "Aetherkin")
	bool IsCapturable() const { return CurrentState == EAetherkinState::Weakened && !bDefeated; }

	/** True for Aetherkin roaming the world (Wild or Weakened), false once captured/bonded. */
	UFUNCTION(BlueprintPure, Category = "Aetherkin")
	bool IsInWild() const;

	UFUNCTION(BlueprintPure, Category = "Aetherkin")
	bool IsDefeated() const { return bDefeated; }

	UFUNCTION(BlueprintPure, Category = "Aetherkin")
	int32 GetBondLevel() const;

	UFUNCTION(BlueprintPure, Category = "Aetherkin")
	FString GetAetherkinName() const;

	/** Distance between this creature's edge and Target's edge. Works for long walls too. */
	float GetGapTo(const AActor* Target) const;

	/** Hits Target if it's in range and the attack is off cooldown. Applies affinity advantage. */
	UFUNCTION(BlueprintCallable, Category = "Aetherkin|Combat")
	bool PerformAttack(AActor* Target);

	/** Scales health, damage and capture resistance for the given level. Call before BeginPlay (deferred spawn). */
	void InitWildLevel(int32 NewLevel);

	FStoredAetherkin MakeStoredData() const;
	/** Sets this up as a summoned companion. Call before BeginPlay (deferred spawn). */
	void InitFromStoredData(const FStoredAetherkin& Data);

	/** Leave empty to use "<Affinity> Aetherkin". */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin")
	FString Nickname;

	/** Coloured sphere shown while no skeletal mesh is set. Turn off if your Blueprint adds its own visuals. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin")
	bool bUsePlaceholderMesh = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin")
	EAetherAffinity Affinity = EAetherAffinity::None;

	/** Read-only from Blueprint: change it through SetState so listeners are notified. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aetherkin")
	EAetherkinState CurrentState = EAetherkinState::Wild;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin")
	FAetherkinStats Stats;

	/** Health fraction at or below which a Wild Aetherkin becomes Weakened (capturable). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|Capture", meta = (ClampMin = "0.01", ClampMax = "1.0"))
	float WeakenedHealthThreshold = 0.35f;

	/** Walk speed multiplier while Weakened. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|Capture", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float WeakenedSpeedMultiplier = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|Combat")
	float AttackDamage = 8.f;

	/** Measured between capsule edges. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|Combat")
	float AttackRange = 120.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|Combat")
	float AttackCooldown = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|Combat")
	EAetherkinTemperament Temperament = EAetherkinTemperament::FromAffinity;

	/** Temperament with FromAffinity resolved. */
	EAetherkinTemperament GetTemperament() const;

	/** Seconds until a Weakened Aetherkin that isn't captured recovers half its health and is Wild again. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|Capture", meta = (ClampMin = "1.0"))
	float RecoverTime = 45.f;

	/** Raiders: attack the base and ignore the leash. Set by the raid subsystem. */
	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin|Combat")
	bool bFrenzied = false;

	/** Companion order: hold position (powering whatever is nearby) instead of following. */
	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin|Companion")
	bool bStaying = false;

	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin|Companion")
	float BondXP = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin|Companion")
	float GrowthXP = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin|Companion")
	int32 EvolutionStage = 0;

	/** Companion experience: levels up, and evolves once level and bond are high enough. */
	void AddGrowthXP(float Amount);

	static constexpr int32 MaxLevel = 30;

	/** Seconds a defeated (killed) Aetherkin stays in the world before being removed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|Combat", meta = (ClampMin = "0.0"))
	float DefeatedLifeSpan = 5.f;

	UPROPERTY(BlueprintAssignable, Category = "Aetherkin|Events")
	FOnAetherkinStateChanged OnStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Aetherkin|Events")
	FOnAetherkinHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Aetherkin|Events")
	FOnAetherkinDefeated OnDefeated;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> PlaceholderMesh;

	void SetHealth(float NewHealth);

	/** Called when health reaches zero. Default: stop moving, notify, and remove after DefeatedLifeSpan. */
	virtual void HandleDefeated(AActor* DefeatedBy);

private:
	void ApplyMovementForState();
	void TryEvolve();
	void ApplyStageVisuals();
	void RecoverFromWeakened();

	FTimerHandle RecoverTimer;

	FGuid StoredId;
	float LastAttackTime = -1000.f;
	bool bRestoredFromStorage = false;
	float BaseWalkSpeed = 0.f;
	bool bDefeated = false;
};
