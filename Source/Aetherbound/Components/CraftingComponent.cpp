#include "Components/CraftingComponent.h"
#include "AetherboundCharacter.h"
#include "Building/CraftingStation.h"
#include "Components/InventoryComponent.h"
#include "Components/QuestComponent.h"
#include "Components/ResonanceComponent.h"
#include "Components/SkillComponent.h"
#include "Data/AetherboundDataSubsystem.h"

UCraftingComponent::UCraftingComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

TArray<FName> UCraftingComponent::GetRecipesFor(const ACraftingStation* Station) const
{
	TArray<FName> Result;
	const EStationType Type = Station ? Station->GetStationType() : EStationType::Hand;
	if (const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this))
	{
		for (const TPair<FName, FRecipeRow>& Pair : Data->GetRecipes())
		{
			if (Pair.Value.Station == Type)
			{
				Result.Add(Pair.Key);
			}
		}
	}
	return Result;
}

FString UCraftingComponent::GetBlockReason(FName RecipeID, const ACraftingStation* Station) const
{
	const AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner());
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	const FRecipeRow* Recipe = Data ? Data->FindRecipe(RecipeID) : nullptr;
	if (!Player || !Recipe)
	{
		return TEXT("Unknown recipe");
	}

	const EStationType Type = Station ? Station->GetStationType() : EStationType::Hand;
	if (Recipe->Station != Type)
	{
		return TEXT("Wrong station");
	}
	if (Station && Player->GetDistanceTo(Station) > MaxStationDistance)
	{
		return TEXT("Too far away");
	}
	if (Player->SkillComp->GetLevel(Recipe->Skill) < Recipe->RequiredLevel)
	{
		return FString::Printf(TEXT("Needs %s %d"), *USkillComponent::GetSkillName(Recipe->Skill), Recipe->RequiredLevel);
	}
	if (Recipe->RequiredResonance != EAetherAffinity::None && (!Station || !Station->ResonanceComp->IsResonating(Recipe->RequiredResonance)))
	{
		return FString::Printf(TEXT("Needs %s resonance"), *AetherAffinity::ToString(Recipe->RequiredResonance));
	}
	if (!Player->InventoryComp->HasItems(Recipe->Ingredients))
	{
		return TEXT("Missing ingredients");
	}
	if (Station && Station->GetQueue().Num() >= Station->MaxQueue)
	{
		return TEXT("Queue is full");
	}
	if (!Station && Player->InventoryComp->GetAvailableSpaceFor(Recipe->Output.ItemID) < Recipe->Output.Quantity)
	{
		return TEXT("Inventory is full");
	}
	return FString();
}

bool UCraftingComponent::StartCraft(FName RecipeID, ACraftingStation* Station)
{
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner());
	if (!Player)
	{
		return false;
	}

	const FString Reason = GetBlockReason(RecipeID, Station);
	if (!Reason.IsEmpty())
	{
		Player->ShowMessage(Reason, FLinearColor::Yellow);
		return false;
	}

	const FRecipeRow* Recipe = UAetherboundDataSubsystem::Get(this)->FindRecipe(RecipeID);
	if (!Player->InventoryComp->RemoveItems(Recipe->Ingredients))
	{
		return false;
	}
	if (Station)
	{
		return Station->QueueRecipe(RecipeID);
	}

	Player->InventoryComp->AddItem(Recipe->Output.ItemID, Recipe->Output.Quantity);
	Player->ShowMessage(FString::Printf(TEXT("+%d %s"), Recipe->Output.Quantity, *UAetherboundDataSubsystem::Get(this)->GetItemName(Recipe->Output.ItemID)), FLinearColor::Green);
	GrantCraftRewards(*Recipe, Recipe->Output.Quantity);
	return true;
}

void UCraftingComponent::GrantCraftRewards(const FRecipeRow& Recipe, int32 OutputQuantity)
{
	if (AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner()))
	{
		Player->SkillComp->AddXP(Recipe.Skill, Recipe.XP);
		if (Recipe.RequiredResonance != EAetherAffinity::None)
		{
			Player->SkillComp->AddXP(ESkillType::Resonance, Recipe.XP * 0.5f);
		}
		Player->QuestComp->NotifyEvent(EQuestObjectiveType::CraftItem, Recipe.Output.ItemID, OutputQuantity);
	}
}
