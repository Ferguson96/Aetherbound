#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"
#include "AetherboundCheatManager.generated.h"

class AAetherboundCharacter;

/**
 * Debug console commands. Open the console with ` (backtick) in PIE and type e.g. "AbDebug".
 */
UCLASS()
class AETHERBOUND_API UAetherboundCheatManager : public UCheatManager
{
	GENERATED_BODY()

public:
	/** Toggle the skill overlay. Also draws attack and capture traces. */
	UFUNCTION(Exec)
	void AbDebug();

	/** Force the nearest wild Aetherkin into the Weakened state. */
	UFUNCTION(Exec)
	void AbWeakenNearest();

	/** Deal damage to the nearest wild Aetherkin through the normal damage path. */
	UFUNCTION(Exec)
	void AbDamageNearest(float Amount);

	/** Refill health, hunger, thirst and stamina. */
	UFUNCTION(Exec)
	void AbRestoreSurvival();

	UFUNCTION(Exec)
	void AbGiveItem(FName ItemID, int32 Quantity);

	/** Give experience to every summoned companion. */
	UFUNCTION(Exec)
	void AbGrow(float Amount);

	/** Raise the bond of every summoned companion (100 per bond level). */
	UFUNCTION(Exec)
	void AbBond(float Amount);

	/** Start a raid on whatever has been built. */
	UFUNCTION(Exec)
	void AbRaid();

	/** Materials, tools and snares to try everything without gathering first. */
	UFUNCTION(Exec)
	void AbStarterKit();

	/** Add XP to a skill, e.g. "AbXP Smithing 500". */
	UFUNCTION(Exec)
	void AbXP(FName SkillName, float Amount);

	/** Builds a playground around you: resources, a forge, workbench, campfire, farm plot and one Aetherkin per affinity. */
	UFUNCTION(Exec)
	void AbTestArea();

private:
	AAetherboundCharacter* GetAetherboundCharacter() const;
	void Print(const FString& Message) const;
};
