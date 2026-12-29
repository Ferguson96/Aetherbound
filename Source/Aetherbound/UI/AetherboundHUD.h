#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AetherboundHUD.generated.h"

class AAetherboundCharacter;
class UAetherboundDataSubsystem;

/**
 * Functional HUD drawn entirely in code, so no widget assets are needed: survival bars, party, quests, messages,
 * enemy health, interaction prompt and the inventory/crafting/build menus. Meant to be replaced by UMG later;
 * the components expose everything through Blueprint-readable properties and events.
 */
UCLASS()
class AETHERBOUND_API AAetherboundHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	void DrawBar(float X, float Y, float Width, float Fraction, const FLinearColor& Color, const FString& Label);
	void DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color = FLinearColor::White);
	void DrawCentered(const FString& Text, float Y, const FLinearColor& Color);

	void DrawSurvival(const AAetherboundCharacter& Player);
	void DrawParty(const AAetherboundCharacter& Player);
	void DrawQuests(const AAetherboundCharacter& Player, const UAetherboundDataSubsystem& Data);
	void DrawMessages(const AAetherboundCharacter& Player);
	void DrawAetherkinLabels(const AAetherboundCharacter& Player);
	void DrawStructureHealth(const AAetherboundCharacter& Player);
	void DrawRaid();
	void DrawMenu(const AAetherboundCharacter& Player, const UAetherboundDataSubsystem& Data);
	void DrawDebug(const AAetherboundCharacter& Player);

	/** Grows with screen height so text stays readable at 4K. */
	float UIScale = 1.f;
};
