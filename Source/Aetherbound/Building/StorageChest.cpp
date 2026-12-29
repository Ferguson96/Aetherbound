#include "Building/StorageChest.h"
#include "AetherboundCharacter.h"
#include "Components/InventoryComponent.h"
#include "Data/AetherboundDataSubsystem.h"

AStorageChest::AStorageChest()
{
	StorageComp = CreateDefaultSubobject<UInventoryComponent>(TEXT("StorageComp"));
	StorageComp->MaxSlots = 45;
}

FText AStorageChest::GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const
{
	const bool bOpen = Player && Player->GetMenuChest() == this;
	return FText::FromString(bOpen ? FString(TEXT("Store all resources"))
		: FString::Printf(TEXT("Open %s (%d/%d)"), *GetStructureName(), StorageComp->Slots.Num(), StorageComp->MaxSlots));
}

void AStorageChest::Interact_Implementation(AAetherboundCharacter* Player)
{
	if (!Player)
	{
		return;
	}
	if (Player->GetMenuChest() == this)
	{
		DepositResources(Player);
	}
	else
	{
		Player->OpenStorageMenu(this);
	}
}

void AStorageChest::DepositResources(AAetherboundCharacter* Player)
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	if (!Data)
	{
		return;
	}

	int32 Moved = 0;
	const TArray<FInventorySlot> PlayerSlots = Player->InventoryComp->Slots; // Copy: the original changes below.
	for (const FInventorySlot& Slot : PlayerSlots)
	{
		const FItemRow* Item = Data->FindItem(Slot.ItemID);
		if (Item && Item->Type == EItemType::Resource && StorageComp->AddItem(Slot.ItemID, Slot.Quantity))
		{
			Player->InventoryComp->RemoveItem(Slot.ItemID, Slot.Quantity);
			Moved += Slot.Quantity;
		}
	}
	Player->ShowMessage(Moved > 0 ? FString::Printf(TEXT("Stored %d resources."), Moved) : FString(TEXT("Nothing to store, or no room.")));
}

bool AStorageChest::TakeSlot(AAetherboundCharacter* Player, int32 SlotIndex)
{
	if (!Player || !StorageComp->Slots.IsValidIndex(SlotIndex))
	{
		return false;
	}

	const FInventorySlot Slot = StorageComp->Slots[SlotIndex];
	const int32 Amount = FMath::Min(Slot.Quantity, Player->InventoryComp->GetAvailableSpaceFor(Slot.ItemID));
	if (Amount <= 0 || !Player->InventoryComp->AddItem(Slot.ItemID, Amount))
	{
		Player->ShowMessage(TEXT("Inventory is full."), FLinearColor::Yellow);
		return false;
	}
	return StorageComp->RemoveItem(Slot.ItemID, Amount);
}

bool AStorageChest::CanDemolish(FString& OutReason) const
{
	if (StorageComp->Slots.Num() > 0)
	{
		OutReason = TEXT("Empty it first.");
		return false;
	}
	return true;
}

void AStorageChest::WriteSave(FSavedStructure& Data) const
{
	Super::WriteSave(Data);
	Data.StoredItems = StorageComp->Slots;
}

void AStorageChest::ReadSave(const FSavedStructure& Data)
{
	Super::ReadSave(Data);
	StorageComp->RestoreInventory(Data.StoredItems, FName(), FName());
}
