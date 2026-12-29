#include "Components/InventoryComponent.h"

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
	Space += FMath::Max(0, MaxSlots - Slots.Num()) * DefaultMaxStack;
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
		NewSlot.MaxStack = DefaultMaxStack;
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
