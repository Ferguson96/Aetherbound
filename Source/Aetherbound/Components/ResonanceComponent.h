#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AetherkinTypes.h"
#include "ResonanceComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnResonanceChanged);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnResonanceActivated, EAetherAffinity, Affinity);

/**
 * The heart of Living Resonance. Put this on anything that should react to nearby bonded Aetherkin.
 * Each summoned Aetherkin within Radius adds strength for its affinity (more with a higher bond level).
 * Two different affinities together can also form a hybrid resonance.
 */
UCLASS(ClassGroup=(Aetherbound), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API UResonanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UResonanceComponent();

	/** 0 when none are near; about 1 per summoned Aetherkin; bond level, evolution and the Resonance skill add more. */
	UFUNCTION(BlueprintPure, Category = "Resonance")
	float GetStrength(EAetherAffinity Affinity) const;

	UFUNCTION(BlueprintPure, Category = "Resonance")
	bool IsResonating(EAetherAffinity Affinity) const { return GetStrength(Affinity) > 0.f; }

	/** 1 + BonusPerStrength * strength, capped at 1 + MaxBonus. */
	UFUNCTION(BlueprintPure, Category = "Resonance")
	float GetMultiplier(EAetherAffinity Affinity) const;

	UFUNCTION(BlueprintPure, Category = "Resonance")
	bool HasHybrid(EHybridResonance Hybrid) const { return ActiveHybrids.Contains(Hybrid); }

	/** One-line summary for the HUD, empty when nothing resonates. */
	UFUNCTION(BlueprintPure, Category = "Resonance")
	FString Describe() const;

	/** Re-scan right now instead of waiting for the next update. */
	UFUNCTION(BlueprintCallable, Category = "Resonance")
	void UpdateResonance();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resonance", meta = (ClampMin = "0.0"))
	float Radius = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resonance", meta = (ClampMin = "0.1"))
	float UpdateInterval = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resonance")
	float BonusPerStrength = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resonance")
	float MaxBonus = 2.f;

	UPROPERTY(BlueprintAssignable, Category = "Resonance|Events")
	FOnResonanceChanged OnResonanceChanged;

	/** Fired when an affinity goes from no strength to some. */
	UPROPERTY(BlueprintAssignable, Category = "Resonance|Events")
	FOnResonanceActivated OnResonanceActivated;

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	TMap<EAetherAffinity, float> Strengths;

	UPROPERTY(Transient)
	TArray<EHybridResonance> ActiveHybrids;

	FTimerHandle UpdateTimer;
};
