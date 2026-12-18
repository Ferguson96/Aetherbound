#include "Components/PartyComponent.h"

UPartyComponent::UPartyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

bool UPartyComponent::AddAetherkin(AAetherkinBase* Aetherkin)
{
	if (!Aetherkin || Party.Num() >= MaxPartySize) return false;
	if (Party.Contains(Aetherkin)) return false;

	Party.Add(Aetherkin);
	Aetherkin->SetState(EAetherkinState::Bonded);
	return true;
}

bool UPartyComponent::RemoveAetherkin(AAetherkinBase* Aetherkin)
{
	if (!Aetherkin) return false;
	return Party.Remove(Aetherkin) > 0;
}

AAetherkinBase* UPartyComponent::GetAetherkinAt(int32 Index) const
{
	return Party.IsValidIndex(Index) ? Party[Index] : nullptr;
}

int32 UPartyComponent::GetPartySize() const
{
	return Party.Num();
}