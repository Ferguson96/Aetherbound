#pragma once

#include "CoreMinimal.h"
#include "Building/BuildableStructure.h"
#include "Interfaces/InteractableInterface.h"
#include "StorageChest.generated.h"

class UInventoryComponent;

/** Holds items. Interact to open it, interact again to put all your resources in; number keys take a stack out. */
UCLASS()
class AETHERBOUND_API AStorageChest : public ABuildableStructure, public IInteractableInterface
{
	GENERATED_BODY()

public:
	AStorageChest();

	virtual FText GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const override;
	virtual void Interact_Implementation(AAetherboundCharacter* Player) override;
	virtual void WriteSave(FSavedStructure& Data) const override;
	virtual void ReadSave(const FSavedStructure& Data) override;
	virtual bool CanDemolish(FString& OutReason) const override;

	/** Moves as much of a stack as fits into the player's inventory. */
	bool TakeSlot(AAetherboundCharacter* Player, int32 SlotIndex);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UInventoryComponent> StorageComp;

private:
	void DepositResources(AAetherboundCharacter* Player);
};
