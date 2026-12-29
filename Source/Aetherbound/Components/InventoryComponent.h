#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/AetherboundDataTypes.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryChanged);

USTRUCT(BlueprintType)
struct FInventorySlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	FName ItemID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 Quantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 MaxStack = 99;
};

/**
 * Stack-based inventory keyed by item ID, plus two equipment slots.
 * Item definitions (names, stack sizes, effects) come from UAetherboundDataSubsystem.
 */
UCLASS(ClassGroup=(Aetherbound), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInventoryComponent();

	/** Adds all of Quantity, or nothing if there isn't room. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool AddItem(FName ItemID, int32 Quantity = 1);

	/** Removes all of Quantity, or nothing if there isn't enough. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool RemoveItem(FName ItemID, int32 Quantity = 1);

	UFUNCTION(BlueprintPure, Category = "Inventory")
	bool HasItem(FName ItemID, int32 Quantity = 1) const;

	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetItemCount(FName ItemID) const;

	/** How many more of ItemID would fit (existing stacks + empty slots). */
	UFUNCTION(BlueprintPure, Category = "Inventory")
	int32 GetAvailableSpaceFor(FName ItemID) const;

	bool HasItems(const TArray<FItemAmount>& Items) const;
	/** Removes every entry, or nothing if any is missing. */
	bool RemoveItems(const TArray<FItemAmount>& Items);

	/** Eat/drink a consumable, or equip/unequip a tool or capture device. */
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	bool UseSlot(int32 SlotIndex);

	/** Definition of the main-hand item, or null. */
	const FItemRow* GetEquippedToolData() const;
	/** Definition of the equipped capture device, or null. */
	const FItemRow* GetEquippedDeviceData() const;

	void RestoreInventory(const TArray<FInventorySlot>& SavedSlots, FName SavedTool, FName SavedDevice);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", meta = (ClampMin = "1"))
	int32 MaxSlots = 30;

	/** Stack size for items that have no definition. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory", meta = (ClampMin = "1"))
	int32 DefaultMaxStack = 99;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TArray<FInventorySlot> Slots;

	/** Main-hand weapon or gathering tool. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	FName EquippedTool;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	FName EquippedDevice;

	UPROPERTY(BlueprintAssignable, Category = "Inventory|Events")
	FOnInventoryChanged OnInventoryChanged;

private:
	int32 GetMaxStackFor(FName ItemID) const;
	void UnequipMissingItems();
};
