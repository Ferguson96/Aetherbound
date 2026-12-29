#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "AetherboundSettings.generated.h"

class UDataTable;

/**
 * Project Settings -> Game -> Aetherbound.
 * Optional DataTables. Their rows are added to the built-in content; a row with the same name replaces the built-in one.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Aetherbound"))
class AETHERBOUND_API UAetherboundSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetCategoryName() const override { return FName(TEXT("Game")); }

	/** Row type: ItemRow */
	UPROPERTY(Config, EditAnywhere, Category = "Data")
	TSoftObjectPtr<UDataTable> ItemTable;

	/** Row type: RecipeRow */
	UPROPERTY(Config, EditAnywhere, Category = "Data")
	TSoftObjectPtr<UDataTable> RecipeTable;

	/** Row type: BuildableRow */
	UPROPERTY(Config, EditAnywhere, Category = "Data")
	TSoftObjectPtr<UDataTable> BuildableTable;

	/** Row type: QuestRow */
	UPROPERTY(Config, EditAnywhere, Category = "Data")
	TSoftObjectPtr<UDataTable> QuestTable;
};
