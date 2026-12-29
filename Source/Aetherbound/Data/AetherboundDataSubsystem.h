#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/AetherboundDataTypes.h"
#include "AetherboundDataSubsystem.generated.h"

/** Single source for items, recipes, buildables and quests: built-in defaults plus any DataTables set in UAetherboundSettings. */
UCLASS()
class AETHERBOUND_API UAetherboundDataSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	/** Null outside a running game. */
	static UAetherboundDataSubsystem* Get(const UObject* WorldContext);

	const FItemRow* FindItem(FName ItemID) const { return Items.Find(ItemID); }
	const FRecipeRow* FindRecipe(FName RecipeID) const { return Recipes.Find(RecipeID); }
	const FBuildableRow* FindBuildable(FName BuildableID) const { return Buildables.Find(BuildableID); }
	const FQuestRow* FindQuest(FName QuestID) const { return Quests.Find(QuestID); }

	const TMap<FName, FRecipeRow>& GetRecipes() const { return Recipes; }
	const TMap<FName, FBuildableRow>& GetBuildables() const { return Buildables; }
	const TMap<FName, FQuestRow>& GetQuests() const { return Quests; }

	/** Blueprint-friendly lookup. Returns false if the item doesn't exist. */
	UFUNCTION(BlueprintCallable, Category = "Aetherbound|Data")
	bool GetItemData(FName ItemID, FItemRow& OutItem) const;

	/** Display name, or the raw ID if the item is unknown. */
	UFUNCTION(BlueprintPure, Category = "Aetherbound|Data")
	FString GetItemName(FName ItemID) const;

private:
	void AddDefaultItems();
	void AddDefaultRecipes();
	void AddDefaultBuildables();
	void AddDefaultQuests();

	// UPROPERTY so the class references inside the rows stay loaded.
	UPROPERTY()
	TMap<FName, FItemRow> Items;

	UPROPERTY()
	TMap<FName, FRecipeRow> Recipes;

	UPROPERTY()
	TMap<FName, FBuildableRow> Buildables;

	UPROPERTY()
	TMap<FName, FQuestRow> Quests;
};
