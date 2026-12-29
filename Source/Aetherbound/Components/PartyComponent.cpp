#include "Components/PartyComponent.h"
#include "Creatures/AetherkinBase.h"
#include "Interfaces/AetherkinInterface.h"

UPartyComponent::UPartyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UPartyComponent::AddAetherkin(AAetherkinBase* Aetherkin)
{
	if (!Aetherkin || IsFull() || Party.Contains(Aetherkin))
	{
		return false;
	}

	Party.Add(Aetherkin);
	IAetherkinInterface::Execute_SetState(Aetherkin, EAetherkinState::Bonded);
	OnPartyChanged.Broadcast();
	return true;
}

bool UPartyComponent::RemoveAetherkin(AAetherkinBase* Aetherkin)
{
	if (!Aetherkin || Party.Remove(Aetherkin) <= 0)
	{
		return false;
	}

	OnPartyChanged.Broadcast();
	return true;
}

AAetherkinBase* UPartyComponent::GetAetherkinAt(int32 Index) const
{
	return Party.IsValidIndex(Index) ? Party[Index].Get() : nullptr;
}

int32 UPartyComponent::GetPartySize() const
{
	return Party.Num();
}

bool UPartyComponent::IsFull() const
{
	return Party.Num() >= MaxPartySize;
}
