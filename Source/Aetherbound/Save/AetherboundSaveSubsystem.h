#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AetherboundSaveSubsystem.generated.h"

class AAetherboundCharacter;

/** Saves and loads one slot: player, inventory, party, skills, quests and every built structure on the current map. */
UCLASS()
class AETHERBOUND_API UAetherboundSaveSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Aetherbound|Save")
	bool SaveGame(AAetherboundCharacter* Player);

	/** Only loads saves made on the current map. */
	UFUNCTION(BlueprintCallable, Category = "Aetherbound|Save")
	bool LoadGame(AAetherboundCharacter* Player);

	UFUNCTION(BlueprintPure, Category = "Aetherbound|Save")
	bool HasSave() const;
};
