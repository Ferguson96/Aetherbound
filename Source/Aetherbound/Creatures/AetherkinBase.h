#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AetherkinTypes.h"
#include "Interfaces/AetherkinInterface.h"
#include "AetherkinBase.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAetherkinStateChanged, EAetherkinState, OldState, EAetherkinState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAetherkinHealthChanged, float, CurrentHealth, float, MaxHealth);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAetherkinDefeated, AActor*, DefeatedBy);

/**
 * Base class for every elemental spirit-creature.
 *
 * Capture flow: Wild -> (damage below WeakenedHealthThreshold) -> Weakened -> TryCapture -> Captured -> Bonded (party).
 * Damage is applied through the standard engine path (UGameplayStatics::ApplyDamage / TakeDamage).
 */
UCLASS()
class AETHERBOUND_API AAetherkinBase : public ACharacter, public IAetherkinInterface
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

	void SetHealth(float NewHealth);

	/** Called when health reaches zero. Default: stop moving, notify, and remove after DefeatedLifeSpan. */
	virtual void HandleDefeated(AActor* DefeatedBy);

private:
	void ApplyMovementForState();

	float BaseWalkSpeed = 0.f;
	bool bDefeated = false;
};
