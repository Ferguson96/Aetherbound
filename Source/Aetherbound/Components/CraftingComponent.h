#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/AetherboundDataTypes.h"
#include "CraftingComponent.generated.h"

class ACraftingStation;

/** Checks and starts recipes. Hand recipes finish instantly; station recipes go into the station's queue. */
UCLASS(ClassGroup=(Aetherbound), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API UCraftingComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCraftingComponent();

	/** Recipes for a station, or hand recipes when Station is null. */
	UFUNCTION(BlueprintCallable, Category = "Crafting")
	TArray<FName> GetRecipesFor(const ACraftingStation* Station) const;

	/** Empty string if it can be crafted right now, otherwise the reason it can't. */
	UFUNCTION(BlueprintCallable, Category = "Crafting")
	FString GetBlockReason(FName RecipeID, const ACraftingStation* Station) const;

	UFUNCTION(BlueprintCallable, Category = "Crafting")
	bool StartCraft(FName RecipeID, ACraftingStation* Station);

	/** XP and quest credit for a finished craft. */
	void GrantCraftRewards(const FRecipeRow& Recipe, int32 OutputQuantity);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting")
	float MaxStationDistance = 600.f;
};
