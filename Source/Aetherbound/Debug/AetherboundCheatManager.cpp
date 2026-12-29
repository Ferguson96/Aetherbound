#include "Debug/AetherboundCheatManager.h"
#include "Aetherbound.h"
#include "AetherboundCharacter.h"
#include "Building/BuildableStructure.h"
#include "Components/BuildComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/PartyComponent.h"
#include "Components/SkillComponent.h"
#include "Components/SurvivalComponent.h"
#include "Creatures/AetherkinBase.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Systems/AetherboundRaidSubsystem.h"
#include "World/AetherkinSpawner.h"
#include "World/ResourceNode.h"

AAetherboundCharacter* UAetherboundCheatManager::GetAetherboundCharacter() const
{
	const APlayerController* PC = GetOuterAPlayerController();
	return PC ? Cast<AAetherboundCharacter>(PC->GetPawn()) : nullptr;
}

void UAetherboundCheatManager::Print(const FString& Message) const
{
	if (AAetherboundCharacter* Char = GetAetherboundCharacter())
	{
		Char->ShowMessage(Message, FLinearColor(0.4f, 0.9f, 1.f));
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
		if (Char->SurvivalComp->IsDead())
		{
			Char->Revive(Char->GetActorTransform());
		}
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

void UAetherboundCheatManager::AbGrow(float Amount)
{
	if (AAetherboundCharacter* Char = GetAetherboundCharacter())
	{
		Char->PartyComp->GrantGrowthXP(Amount);
	}
}

void UAetherboundCheatManager::AbBond(float Amount)
{
	AAetherboundCharacter* Char = GetAetherboundCharacter();
	for (int32 i = 0; Char && i < Char->PartyComp->GetPartySize(); ++i)
	{
		if (AAetherkinBase* Companion = Char->PartyComp->GetSummonedActor(i))
		{
			Companion->BondXP += Amount;
		}
	}
}

void UAetherboundCheatManager::AbRaid()
{
	const APlayerController* PC = GetOuterAPlayerController();
	UAetherboundRaidSubsystem* Raids = PC ? PC->GetWorld()->GetSubsystem<UAetherboundRaidSubsystem>() : nullptr;
	if (!Raids || !Raids->StartRaid())
	{
		Print(TEXT("Can't start a raid: build something first, or one is already running."));
	}
}

void UAetherboundCheatManager::AbStarterKit()
{
	AAetherboundCharacter* Char = GetAetherboundCharacter();
	if (!Char)
	{
		return;
	}

	const TArray<FItemAmount> Kit = {
		{TEXT("Wood"), 60}, {TEXT("Stone"), 60}, {TEXT("Fiber"), 20}, {TEXT("CopperOre"), 20}, {TEXT("AetherShard"), 5}, {TEXT("BerrySeed"), 5},
		{TEXT("Berry"), 10}, {TEXT("Water"), 5}, {TEXT("StoneAxe"), 1}, {TEXT("StonePickaxe"), 1}, {TEXT("CopperBlade"), 1}, {TEXT("AetherSnare"), 10} };
	for (const FItemAmount& Item : Kit)
	{
		Char->InventoryComp->AddItem(Item.ItemID, Item.Quantity);
	}
	Print(TEXT("Starter kit added."));
}

void UAetherboundCheatManager::AbXP(FName SkillName, float Amount)
{
	const int64 Value = StaticEnum<ESkillType>()->GetValueByNameString(SkillName.ToString());
	AAetherboundCharacter* Char = GetAetherboundCharacter();
	if (!Char || Value == INDEX_NONE)
	{
		Print(FString::Printf(TEXT("Unknown skill %s."), *SkillName.ToString()));
		return;
	}
	Char->SkillComp->AddXP(static_cast<ESkillType>(Value), Amount);
}

void UAetherboundCheatManager::AbTestArea()
{
	AAetherboundCharacter* Char = GetAetherboundCharacter();
	if (!Char)
	{
		return;
	}
	UWorld* World = Char->GetWorld();
	const FVector Center = Char->GetActorLocation();

	// Spot on the ground at an angle and distance from the player.
	auto GroundSpot = [World, Center, Char](float Angle, float Distance)
	{
		FVector Spot = Center + FRotator(0.f, Angle, 0.f).Vector() * Distance;
		FHitResult Ground;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(AetherTestArea), false, Char);
		if (World->LineTraceSingleByChannel(Ground, Spot + FVector(0.f, 0.f, 500.f), Spot - FVector(0.f, 0.f, 3000.f), ECC_WorldStatic, Params))
		{
			Spot = Ground.ImpactPoint;
		}
		return Spot;
	};

	// Stations in an inner ring.
	const TCHAR* Stations[] = { TEXT("Forge"), TEXT("Workbench"), TEXT("Campfire"), TEXT("FarmPlot") };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Stations); ++i)
	{
		UBuildComponent::SpawnStructure(World, FName(Stations[i]), FTransform(FRotator::ZeroRotator, GroundSpot(45.f + i * 90.f, 600.f)));
	}

	// Resources further out.
	const EResourceNodeType Nodes[] = { EResourceNodeType::Tree, EResourceNodeType::Rock, EResourceNodeType::FiberPlant,
		EResourceNodeType::BerryBush, EResourceNodeType::CopperVein, EResourceNodeType::WaterSource };
	for (int32 i = 0; i < 18; ++i)
	{
		const FTransform Transform(FRotator::ZeroRotator, GroundSpot(i * 20.f, 1100.f + (i % 3) * 180.f));
		AResourceNode* Node = World->SpawnActorDeferred<AResourceNode>(AResourceNode::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Node)
		{
			Node->NodeType = Nodes[i % UE_ARRAY_COUNT(Nodes)];
			Node->FinishSpawning(Transform);
		}
	}

	// One wild Aetherkin per affinity.
	const EAetherAffinity Affinities[] = { EAetherAffinity::Fire, EAetherAffinity::Water, EAetherAffinity::Earth,
		EAetherAffinity::Air, EAetherAffinity::Shadow, EAetherAffinity::Light };
	for (int32 i = 0; i < UE_ARRAY_COUNT(Affinities); ++i)
	{
		AAetherkinSpawner::SpawnWild(World, nullptr, Affinities[i], 1, GroundSpot(i * 60.f, 1900.f));
	}
	Print(TEXT("Test area ready."));
}
