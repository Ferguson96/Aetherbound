#pragma once

#include "CoreMinimal.h"
#include "Building/BuildableStructure.h"
#include "Interfaces/InteractableInterface.h"
#include "CraftingStation.generated.h"

/**
 * Forge, workbench, campfire... Works through a queue of recipes.
 * Resonance with the favoured affinity speeds it up and unlocks recipes that need that affinity;
 * a hybrid resonance involving it gives a chance of double output.
 */
UCLASS()
class AETHERBOUND_API ACraftingStation : public ABuildableStructure, public IInteractableInterface
{
	GENERATED_BODY()

public:
	// IInteractableInterface: collects finished items, then opens the crafting menu.
	virtual FText GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const override;
	virtual void Interact_Implementation(AAetherboundCharacter* Player) override;

	virtual void WriteSave(FSavedStructure& Data) const override;
	virtual void ReadSave(const FSavedStructure& Data) override;

	/** Adds a job. Ingredients must already be paid for (see UCraftingComponent). */
	bool QueueRecipe(FName RecipeID);

	UFUNCTION(BlueprintPure, Category = "Crafting")
	EStationType GetStationType() const { return StationType; }

	UFUNCTION(BlueprintPure, Category = "Crafting")
	float GetSpeedMultiplier() const;

	UFUNCTION(BlueprintPure, Category = "Crafting")
	bool HasBonusOutputResonance() const;

	const TArray<FCraftJob>& GetQueue() const { return Queue; }

	/** 0-1 for the job in progress. */
	UFUNCTION(BlueprintPure, Category = "Crafting")
	float GetCurrentProgress() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting", meta = (ClampMin = "1"))
	int32 MaxQueue = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crafting")
	float BonusOutputChance = 0.25f;

protected:
	virtual void BeginPlay() override;

private:
	void UpdateCrafting();
	void CompleteJob(FName RecipeID);
	void DeliverTo(AAetherboundCharacter* Player);

	UPROPERTY(Transient)
	TArray<FCraftJob> Queue;

	UPROPERTY(Transient)
	TArray<FItemAmount> FinishedItems;

	EStationType StationType = EStationType::Workbench;
	FTimerHandle CraftTimer;
};
