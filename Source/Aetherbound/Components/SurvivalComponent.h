#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SurvivalComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSurvivalStatDepleted);

/**
 * Health, hunger, thirst and stamina for the player (or anything else that needs them).
 * Hunger and thirst drain over time; when either is empty, health drains instead.
 * Stamina drains while sprinting and moving, and regenerates otherwise.
 */
UCLASS(ClassGroup=(Aetherbound), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API USurvivalComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USurvivalComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Survival")
	void AddHealth(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Survival")
	void AddHunger(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Survival")
	void AddThirst(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Survival")
	void AddStamina(float Amount);

	/** Refill every stat to max (debug / respawn). */
	UFUNCTION(BlueprintCallable, Category = "Survival")
	void RestoreAll();

	/** Set exact values (loading a save). */
	void RestoreValues(float Health, float Hunger, float Thirst, float Stamina);

	UFUNCTION(BlueprintPure, Category = "Survival")
	bool HasEnoughStamina(float Required) const;

	UFUNCTION(BlueprintCallable, Category = "Survival")
	void SetSprinting(bool bNewSprinting);

	UFUNCTION(BlueprintPure, Category = "Survival")
	bool IsSprinting() const { return bIsSprinting; }

	UFUNCTION(BlueprintPure, Category = "Survival")
	bool IsDead() const { return bIsDead; }

	UFUNCTION(BlueprintPure, Category = "Survival")
	float GetHealthPercent() const { return MaxHealth > 0.f ? CurrentHealth / MaxHealth : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Survival")
	float GetHungerPercent() const { return MaxHunger > 0.f ? CurrentHunger / MaxHunger : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Survival")
	float GetThirstPercent() const { return MaxThirst > 0.f ? CurrentThirst / MaxThirst : 0.f; }

	UFUNCTION(BlueprintPure, Category = "Survival")
	float GetStaminaPercent() const { return MaxStamina > 0.f ? CurrentStamina / MaxStamina : 0.f; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival", meta = (ClampMin = "1.0"))
	float MaxHunger = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival", meta = (ClampMin = "1.0"))
	float MaxThirst = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival", meta = (ClampMin = "1.0"))
	float MaxStamina = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival")
	float CurrentHealth = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival")
	float CurrentHunger = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival")
	float CurrentThirst = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival")
	float CurrentStamina = 100.f;

	/** Per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float HungerDrainRate = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float ThirstDrainRate = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float StaminaRegenRate = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float StaminaDrainRate = 12.f;

	/** Health lost per second while hunger is empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float StarvationDamageRate = 1.f;

	/** Health lost per second while thirst is empty. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float DehydrationDamageRate = 1.5f;

	/** Fired once when stamina hits zero (e.g. to stop sprinting). */
	UPROPERTY(BlueprintAssignable, Category = "Survival|Events")
	FOnSurvivalStatDepleted OnStaminaDepleted;

	/** Fired once when health hits zero. */
	UPROPERTY(BlueprintAssignable, Category = "Survival|Events")
	FOnSurvivalStatDepleted OnHealthDepleted;

protected:
	virtual void BeginPlay() override;

private:
	bool IsOwnerMoving() const;

	bool bIsSprinting = false;
	bool bIsDead = false;
};
