#include "Components/InventoryComponent.h"
#include "Components/SurvivalComponent.h"
#include "Data/AetherboundDataSubsystem.h"
#include "GameFramework/Actor.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 UInventoryComponent::GetAvailableSpaceFor(FName ItemID) const
{
	if (ItemID.IsNone())
	{
		return 0;
	}

	int32 Space = 0;
	for (const FInventorySlot& Slot : Slots)
	{
		if (Slot.ItemID == ItemID)
		{
			Space += FMath::Max(0, Slot.MaxStack - Slot.Quantity);
		}
	}
	Space += FMath::Max(0, MaxSlots - Slots.Num()) * GetMaxStackFor(ItemID);
	return Space;
}

bool UInventoryComponent::AddItem(FName ItemID, int32 Quantity)
{
	if (ItemID.IsNone() || Quantity <= 0 || GetAvailableSpaceFor(ItemID) < Quantity)
	{
		return false;
	}

	// Top up existing stacks first.
	for (FInventorySlot& Slot : Slots)
	{
		if (Quantity <= 0)
		{
			break;
		}
		if (Slot.ItemID == ItemID && Slot.Quantity < Slot.MaxStack)
		{
			const int32 ToAdd = FMath::Min(Slot.MaxStack - Slot.Quantity, Quantity);
			Slot.Quantity += ToAdd;
			Quantity -= ToAdd;
		}
	}

	// Then open new slots.
	while (Quantity > 0 && Slots.Num() < MaxSlots)
	{
		FInventorySlot NewSlot;
		NewSlot.ItemID = ItemID;
		NewSlot.MaxStack = GetMaxStackFor(ItemID);
		NewSlot.Quantity = FMath::Min(Quantity, NewSlot.MaxStack);
		Quantity -= NewSlot.Quantity;
		Slots.Add(NewSlot);
	}

	OnInventoryChanged.Broadcast();
	return true;
}

bool UInventoryComponent::RemoveItem(FName ItemID, int32 Quantity)
{
	if (Quantity <= 0 || !HasItem(ItemID, Quantity))
	{
		return false;
	}

	for (int32 i = Slots.Num() - 1; i >= 0 && Quantity > 0; --i)
	{
		if (Slots[i].ItemID == ItemID)
		{
			const int32 ToRemove = FMath::Min(Slots[i].Quantity, Quantity);
			Slots[i].Quantity -= ToRemove;
			Quantity -= ToRemove;

			if (Slots[i].Quantity <= 0)
			{
				Slots.RemoveAt(i);
			}
		}
	}

	UnequipMissingItems();
	OnInventoryChanged.Broadcast();
	return true;
}

bool UInventoryComponent::HasItem(FName ItemID, int32 Quantity) const
{
	return GetItemCount(ItemID) >= Quantity;
}

int32 UInventoryComponent::GetItemCount(FName ItemID) const
{
	int32 Total = 0;
	for (const FInventorySlot& Slot : Slots)
	{
		if (Slot.ItemID == ItemID)
		{
			Total += Slot.Quantity;
		}
	}
	return Total;
}

bool UInventoryComponent::HasItems(const TArray<FItemAmount>& Items) const
{
	for (const FItemAmount& Item : Items)
	{
		if (!HasItem(Item.ItemID, Item.Quantity))
		{
			return false;
		}
	}
	return true;
}

bool UInventoryComponent::RemoveItems(const TArray<FItemAmount>& Items)
{
	if (!HasItems(Items))
	{
		return false;
	}
	for (const FItemAmount& Item : Items)
	{
		RemoveItem(Item.ItemID, Item.Quantity);
	}
	return true;
}

bool UInventoryComponent::UseSlot(int32 SlotIndex)
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	if (!Data || !Slots.IsValidIndex(SlotIndex))
	{
		return false;
	}

	const FName ItemID = Slots[SlotIndex].ItemID;
	const FItemRow* Item = Data->FindItem(ItemID);
	if (!Item)
	{
		return false;
	}

	switch (Item->Type)
	{
	case EItemType::Consumable:
	{
		USurvivalComponent* Survival = GetOwner() ? GetOwner()->FindComponentByClass<USurvivalComponent>() : nullptr;
		if (!Survival || Survival->IsDead() || !RemoveItem(ItemID, 1))
		{
			return false;
		}
		Survival->AddHealth(Item->HealthRestore);
		Survival->AddHunger(Item->HungerRestore);
		Survival->AddThirst(Item->ThirstRestore);
		return true;
	}
	case EItemType::Tool:
		EquippedTool = EquippedTool == ItemID ? FName() : ItemID;
		OnInventoryChanged.Broadcast();
		return true;
	case EItemType::CaptureDevice:
		EquippedDevice = EquippedDevice == ItemID ? FName() : ItemID;
		OnInventoryChanged.Broadcast();
		return true;
	default:
		return false;
	}
}

const FItemRow* UInventoryComponent::GetEquippedToolData() const
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	return Data ? Data->FindItem(EquippedTool) : nullptr;
}

const FItemRow* UInventoryComponent::GetEquippedDeviceData() const
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	return Data ? Data->FindItem(EquippedDevice) : nullptr;
}

void UInventoryComponent::RestoreInventory(const TArray<FInventorySlot>& SavedSlots, FName SavedTool, FName SavedDevice)
{
	Slots = SavedSlots;
	EquippedTool = SavedTool;
	EquippedDevice = SavedDevice;
	UnequipMissingItems();
	OnInventoryChanged.Broadcast();
}

int32 UInventoryComponent::GetMaxStackFor(FName ItemID) const
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	const FItemRow* Item = Data ? Data->FindItem(ItemID) : nullptr;
	return FMath::Max(1, Item ? Item->MaxStack : DefaultMaxStack);
}

void UInventoryComponent::UnequipMissingItems()
{
	if (GetItemCount(EquippedTool) <= 0)
	{
		EquippedTool = FName();
	}
	if (GetItemCount(EquippedDevice) <= 0)
	{
		EquippedDevice = FName();
	}
}
