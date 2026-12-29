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
	/** Toggle the on-screen survival / party / nearest-Aetherkin overlay (also draws capture traces). */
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

	/** Print the party to the screen and log. */
	UFUNCTION(Exec)
	void AbListParty();

private:
	AAetherboundCharacter* GetAetherboundCharacter() const;
	void Print(const FString& Message) const;
};
