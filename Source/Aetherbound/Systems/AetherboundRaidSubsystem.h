#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "AetherboundRaidSubsystem.generated.h"

class AAetherkinBase;

/**
 * Sends frenzied Aetherkin against the player's base now and then, once it is big enough.
 * They can be defeated, or weakened and captured like any other. Tuned in Project Settings > Game > Aetherbound.
 */
UCLASS()
class AETHERBOUND_API UAetherboundRaidSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

	/** Starts a raid right away. False if one is running or there is nothing to raid. */
	UFUNCTION(BlueprintCallable, Category = "Aetherbound|Raids")
	bool StartRaid();

	UFUNCTION(BlueprintPure, Category = "Aetherbound|Raids")
	bool IsRaidActive() const { return bRaidActive; }

	UFUNCTION(BlueprintPure, Category = "Aetherbound|Raids")
	int32 GetRaidersLeft() const { return Raiders.Num(); }

	/** Removes the raiders without a reward and restarts the countdown (loading a save). */
	void CancelRaid();

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void UpdateRaids();
	void FinishRaid();
	void ResetCountdown();
	/** Number of structures; OutCenter is the middle of the base. */
	int32 MeasureBase(FVector& OutCenter) const;

	TArray<TWeakObjectPtr<AAetherkinBase>> Raiders;
	FTimerHandle UpdateTimer;
	float SecondsUntilRaid = 0.f;
	float RaidSeconds = 0.f;
	bool bRaidActive = false;
	bool bWarned = false;
};
