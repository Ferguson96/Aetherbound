#include "Debug/AetherboundCheatManager.h"
#include "Aetherbound.h"
#include "AetherboundCharacter.h"
#include "Components/InventoryComponent.h"
#include "Components/PartyComponent.h"
#include "Components/SurvivalComponent.h"
#include "Creatures/AetherkinBase.h"
#include "Engine/Engine.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AAetherboundCharacter* UAetherboundCheatManager::GetAetherboundCharacter() const
{
	const APlayerController* PC = GetOuterAPlayerController();
	return PC ? Cast<AAetherboundCharacter>(PC->GetPawn()) : nullptr;
}

void UAetherboundCheatManager::Print(const FString& Message) const
{
	UE_LOG(LogAetherbound, Log, TEXT("%s"), *Message);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 4.f, FColor::Cyan, Message);
	}
}

void UAetherboundCheatManager::AbDebug()
{
	if (AAetherboundCharacter* Char = GetAetherboundCharacter())
	{
		Char->SetDebugOverlayEnabled(!Char->IsDebugOverlayEnabled());
	}
}

void UAetherboundCheatManager::AbWeakenNearest()
{
	AAetherboundCharacter* Char = GetAetherboundCharacter();
	AAetherkinBase* Target = Char ? Char->FindNearestWildAetherkin() : nullptr;
	if (!Target)
	{
		Print(TEXT("No wild Aetherkin nearby."));
		return;
	}

	Target->ForceWeaken();
	Print(FString::Printf(TEXT("%s is now %s."), *Target->GetName(), *UEnum::GetDisplayValueAsText(Target->CurrentState).ToString()));
}

void UAetherboundCheatManager::AbDamageNearest(float Amount)
{
	AAetherboundCharacter* Char = GetAetherboundCharacter();
	AAetherkinBase* Target = Char ? Char->FindNearestWildAetherkin() : nullptr;
	if (!Target)
	{
		Print(TEXT("No wild Aetherkin nearby."));
		return;
	}

	UGameplayStatics::ApplyDamage(Target, Amount, GetOuterAPlayerController(), Char, UDamageType::StaticClass());
	Print(FString::Printf(TEXT("%s: HP %.0f/%.0f, %s"), *Target->GetName(), Target->Stats.CurrentHealth, Target->Stats.MaxHealth,
		*UEnum::GetDisplayValueAsText(Target->CurrentState).ToString()));
}

void UAetherboundCheatManager::AbRestoreSurvival()
{
	if (AAetherboundCharacter* Char = GetAetherboundCharacter())
	{
		Char->SurvivalComp->RestoreAll();
		Print(TEXT("Survival stats restored."));
	}
}

void UAetherboundCheatManager::AbGiveItem(FName ItemID, int32 Quantity)
{
	if (AAetherboundCharacter* Char = GetAetherboundCharacter())
	{
		const bool bAdded = Char->InventoryComp->AddItem(ItemID, FMath::Max(Quantity, 1));
		Print(bAdded
			? FString::Printf(TEXT("Added %d x %s (now %d)."), FMath::Max(Quantity, 1), *ItemID.ToString(), Char->InventoryComp->GetItemCount(ItemID))
			: FString::Printf(TEXT("Couldn't add %s (inventory full or bad ID)."), *ItemID.ToString()));
	}
}

void UAetherboundCheatManager::AbListParty()
{
	const AAetherboundCharacter* Char = GetAetherboundCharacter();
	if (!Char)
	{
		return;
	}

	Print(FString::Printf(TEXT("Party %d/%d"), Char->PartyComp->GetPartySize(), Char->PartyComp->MaxPartySize));
	for (int32 i = 0; i < Char->PartyComp->GetPartySize(); ++i)
	{
		if (const AAetherkinBase* Kin = Char->PartyComp->GetAetherkinAt(i))
		{
			Print(FString::Printf(TEXT("  %d: %s (%s)"), i + 1, *Kin->GetName(), *UEnum::GetDisplayValueAsText(Kin->Affinity).ToString()));
		}
	}
}
