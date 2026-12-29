#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatComponent.generated.h"

class UAnimMontage;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMeleeAttack, bool, bHitSomething);

/** Player melee: a short sphere sweep in the camera direction. Damage grows with the equipped tool and Combat level. */
UCLASS(ClassGroup=(Aetherbound), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCombatComponent();

	/** Returns true if a swing happened (even if it hit nothing). */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool TryAttack();

	UFUNCTION(BlueprintPure, Category = "Combat")
	float GetAttackDamage() const;

	/** Unarmed damage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float BaseDamage = 10.f;

	/** Extra damage per Combat level above 1, as a fraction. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float DamagePerLevel = 0.04f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackRange = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackRadius = 70.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackCooldown = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float StaminaCost = 8.f;

	/** Combat XP per point of damage dealt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float XPPerDamage = 0.3f;

	/** Optional swing animation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	TObjectPtr<UAnimMontage> AttackMontage;

	UPROPERTY(BlueprintAssignable, Category = "Combat|Events")
	FOnMeleeAttack OnMeleeAttack;

private:
	float LastAttackTime = -1000.f;
};
