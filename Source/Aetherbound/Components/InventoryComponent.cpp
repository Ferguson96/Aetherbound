#include "Components/InventoryComponent.h"

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UInventoryComponent::AddItem(FName ItemID, int32 Quantity)
{
	if (ItemID.IsNone() || Quantity <= 0) return false;

	// Try stack existing
	for (FInventorySlot& Slot : Slots)
	{
		if (Slot.ItemID == ItemID && Slot.Quantity < Slot.MaxStack)
		{
			const int32 Space = Slot.MaxStack - Slot.Quantity;
			const int32 ToAdd = FMath::Min(Space, Quantity);
			Slot.Quantity += ToAdd;
			Quantity -= ToAdd;
			if (Quantity <= 0) return true;
		}
	}

	// New slots
	while (Quantity > 0 && Slots.Num() < MaxSlots)
	{
		FInventorySlot NewSlot;
		NewSlot.ItemID = ItemID;
		NewSlot.Quantity = FMath::Min(Quantity, NewSlot.MaxStack);
		Slots.Add(NewSlot);
		Quantity -= NewSlot.Quantity;
	}

	return Quantity <= 0;
}

bool UInventoryComponent::RemoveItem(FName ItemID, int32 Quantity)
{
	if (!HasItem(ItemID, Quantity)) return false;

	for (int32 i = Slots.Num() - 1; i >= 0; --i)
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

			if (Quantity <= 0) break;
		}
	}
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