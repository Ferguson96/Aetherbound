#include "Data/AetherboundDataSubsystem.h"
#include "Aetherbound.h"
#include "Building/BuildableStructure.h"
#include "Building/CraftingStation.h"
#include "Building/BedrollStructure.h"
#include "Building/FarmPlot.h"
#include "Building/GateStructure.h"
#include "Building/StorageChest.h"
#include "Data/AetherboundSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

template <typename RowType>
static void MergeAetherTable(const TSoftObjectPtr<UDataTable>& SoftTable, TMap<FName, RowType>& Target)
{
	const UDataTable* Table = SoftTable.LoadSynchronous();
	if (!Table)
	{
		return;
	}
	if (Table->GetRowStruct() != RowType::StaticStruct())
	{
		UE_LOG(LogAetherbound, Error, TEXT("DataTable %s has the wrong row type and was ignored."), *Table->GetName());
		return;
	}
	Table->ForeachRow<RowType>(TEXT("AetherboundData"), [&Target](const FName& RowName, const RowType& Row)
	{
		Target.Add(RowName, Row);
	});
}

void UAetherboundDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	AddDefaultItems();
	AddDefaultRecipes();
	AddDefaultBuildables();
	AddDefaultQuests();

	const UAetherboundSettings* Settings = GetDefault<UAetherboundSettings>();
	MergeAetherTable(Settings->ItemTable, Items);
	MergeAetherTable(Settings->RecipeTable, Recipes);
	MergeAetherTable(Settings->BuildableTable, Buildables);
	MergeAetherTable(Settings->QuestTable, Quests);

	UE_LOG(LogAetherbound, Log, TEXT("Data loaded: %d items, %d recipes, %d buildables, %d quests"),
		Items.Num(), Recipes.Num(), Buildables.Num(), Quests.Num());
}

UAetherboundDataSubsystem* UAetherboundDataSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UAetherboundDataSubsystem>() : nullptr;
}

bool UAetherboundDataSubsystem::GetItemData(FName ItemID, FItemRow& OutItem) const
{
	if (const FItemRow* Row = FindItem(ItemID))
	{
		OutItem = *Row;
		return true;
	}
	return false;
}

FString UAetherboundDataSubsystem::GetItemName(FName ItemID) const
{
	const FItemRow* Row = FindItem(ItemID);
	return Row && !Row->DisplayName.IsEmpty() ? Row->DisplayName.ToString() : ItemID.ToString();
}

// ---------------------------------------------------------------------------
// Built-in content
// ---------------------------------------------------------------------------

void UAetherboundDataSubsystem::AddDefaultItems()
{
	auto Add = [this](const TCHAR* Id, const TCHAR* Name, EItemType Type, int32 MaxStack) -> FItemRow&
	{
		FItemRow& Row = Items.Add(FName(Id));
		Row.DisplayName = FText::FromString(Name);
		Row.Type = Type;
		Row.MaxStack = MaxStack;
		return Row;
	};

	Add(TEXT("Wood"), TEXT("Wood"), EItemType::Resource, 99);
	Add(TEXT("Stone"), TEXT("Stone"), EItemType::Resource, 99);
	Add(TEXT("Fiber"), TEXT("Fiber"), EItemType::Resource, 99);
	Add(TEXT("CopperOre"), TEXT("Copper Ore"), EItemType::Resource, 99);
	Add(TEXT("CopperBar"), TEXT("Copper Bar"), EItemType::Resource, 99);
	Add(TEXT("EmberAlloy"), TEXT("Ember Alloy"), EItemType::Resource, 99);
	Add(TEXT("AetherShard"), TEXT("Aether Shard"), EItemType::Resource, 99);
	Add(TEXT("BerrySeed"), TEXT("Berry Seed"), EItemType::Resource, 99);

	{
		FItemRow& Row = Add(TEXT("Berry"), TEXT("Berries"), EItemType::Consumable, 50);
		Row.HungerRestore = 8.f;
		Row.ThirstRestore = 4.f;
	}
	{
		FItemRow& Row = Add(TEXT("Water"), TEXT("Fresh Water"), EItemType::Consumable, 20);
		Row.ThirstRestore = 30.f;
	}
	{
		FItemRow& Row = Add(TEXT("BerryStew"), TEXT("Berry Stew"), EItemType::Consumable, 20);
		Row.HungerRestore = 45.f;
		Row.ThirstRestore = 15.f;
		Row.HealthRestore = 20.f;
	}
	{
		FItemRow& Row = Add(TEXT("StoneAxe"), TEXT("Stone Axe"), EItemType::Tool, 1);
		Row.AttackDamage = 5.f;
		Row.GatherSkill = ESkillType::Woodcutting;
		Row.GatherMultiplier = 2.f;
	}
	{
		FItemRow& Row = Add(TEXT("StonePickaxe"), TEXT("Stone Pickaxe"), EItemType::Tool, 1);
		Row.AttackDamage = 4.f;
		Row.GatherSkill = ESkillType::Mining;
		Row.GatherMultiplier = 2.f;
	}
	{
		FItemRow& Row = Add(TEXT("CopperBlade"), TEXT("Copper Blade"), EItemType::Tool, 1);
		Row.AttackDamage = 14.f;
	}
	{
		FItemRow& Row = Add(TEXT("EmberBlade"), TEXT("Ember Blade"), EItemType::Tool, 1);
		Row.AttackDamage = 26.f;
	}
	{
		FItemRow& Row = Add(TEXT("AetherSnare"), TEXT("Aether Snare"), EItemType::CaptureDevice, 20);
		Row.CapturePower = 25.f;
	}
	{
		FItemRow& Row = Add(TEXT("EmberSnare"), TEXT("Ember Snare"), EItemType::CaptureDevice, 20);
		Row.CapturePower = 70.f;
	}
}

void UAetherboundDataSubsystem::AddDefaultRecipes()
{
	auto Add = [this](const TCHAR* Id, EStationType Station, const TArray<FItemAmount>& Ingredients, const FItemAmount& Output,
		float CraftTime, ESkillType Skill, int32 RequiredLevel, float XP) -> FRecipeRow&
	{
		FRecipeRow& Row = Recipes.Add(FName(Id));
		Row.Station = Station;
		Row.Ingredients = Ingredients;
		Row.Output = Output;
		Row.CraftTime = CraftTime;
		Row.Skill = Skill;
		Row.RequiredLevel = RequiredLevel;
		Row.XP = XP;
		return Row;
	};

	// By hand
	Add(TEXT("StoneAxe"), EStationType::Hand, { {TEXT("Wood"), 3}, {TEXT("Stone"), 2} }, { TEXT("StoneAxe"), 1 }, 0.f, ESkillType::Crafting, 1, 15.f);
	Add(TEXT("StonePickaxe"), EStationType::Hand, { {TEXT("Wood"), 3}, {TEXT("Stone"), 3} }, { TEXT("StonePickaxe"), 1 }, 0.f, ESkillType::Crafting, 1, 15.f);
	Add(TEXT("AetherSnare"), EStationType::Hand, { {TEXT("Fiber"), 3}, {TEXT("Stone"), 1} }, { TEXT("AetherSnare"), 2 }, 0.f, ESkillType::Crafting, 1, 12.f);

	// Campfire
	Add(TEXT("BerryStew"), EStationType::Campfire, { {TEXT("Berry"), 5}, {TEXT("Water"), 1} }, { TEXT("BerryStew"), 1 }, 6.f, ESkillType::Cooking, 1, 20.f);

	// Workbench
	Add(TEXT("CopperBlade"), EStationType::Workbench, { {TEXT("CopperBar"), 3}, {TEXT("Wood"), 2} }, { TEXT("CopperBlade"), 1 }, 8.f, ESkillType::Crafting, 2, 40.f);
	Add(TEXT("EmberBlade"), EStationType::Workbench, { {TEXT("EmberAlloy"), 3}, {TEXT("CopperBlade"), 1} }, { TEXT("EmberBlade"), 1 }, 12.f, ESkillType::Crafting, 4, 100.f);
	Add(TEXT("EmberSnare"), EStationType::Workbench, { {TEXT("EmberAlloy"), 1}, {TEXT("AetherSnare"), 2} }, { TEXT("EmberSnare"), 2 }, 8.f, ESkillType::Crafting, 3, 50.f);

	// Forge
	Add(TEXT("CopperBar"), EStationType::Forge, { {TEXT("CopperOre"), 2}, {TEXT("Wood"), 1} }, { TEXT("CopperBar"), 1 }, 10.f, ESkillType::Smithing, 1, 25.f);
	Add(TEXT("EmberAlloy"), EStationType::Forge, { {TEXT("CopperBar"), 2}, {TEXT("AetherShard"), 1} }, { TEXT("EmberAlloy"), 1 }, 15.f, ESkillType::Smithing, 2, 60.f)
		.RequiredResonance = EAetherAffinity::Fire;
}

void UAetherboundDataSubsystem::AddDefaultBuildables()
{
	auto Add = [this](const TCHAR* Id, const TCHAR* Name, UClass* StructureClass, const TArray<FItemAmount>& Cost, const FVector& Size,
		EPlaceholderShape Shape, const FLinearColor& Color, float MaxHealth) -> FBuildableRow&
	{
		FBuildableRow& Row = Buildables.Add(FName(Id));
		Row.DisplayName = FText::FromString(Name);
		Row.StructureClass = StructureClass;
		Row.Cost = Cost;
		Row.Size = Size;
		Row.PlaceholderShape = Shape;
		Row.PlaceholderColor = Color;
		Row.MaxHealth = MaxHealth;
		return Row;
	};

	const FLinearColor WoodColor(0.3f, 0.17f, 0.07f);
	const FLinearColor StoneColor(0.3f, 0.3f, 0.32f);

	// Grid pieces: 400 cm floors, walls slightly short so corners don't overlap.
	{
		FBuildableRow& Row = Add(TEXT("WoodFloor"), TEXT("Wood Floor"), ABuildableStructure::StaticClass(), { {TEXT("Wood"), 4} },
			FVector(400.f, 400.f, 20.f), EPlaceholderShape::Cube, WoodColor, 200.f);
		Row.bSnapToGrid = true;
		Row.FavouredAffinity = EAetherAffinity::Earth;
	}
	{
		FBuildableRow& Row = Add(TEXT("WoodWall"), TEXT("Wood Wall"), ABuildableStructure::StaticClass(), { {TEXT("Wood"), 4} },
			FVector(380.f, 20.f, 300.f), EPlaceholderShape::Cube, WoodColor, 200.f);
		Row.bSnapToGrid = true;
		Row.FavouredAffinity = EAetherAffinity::Earth;
	}
	{
		FBuildableRow& Row = Add(TEXT("StoneWall"), TEXT("Stone Wall"), ABuildableStructure::StaticClass(), { {TEXT("Stone"), 6} },
			FVector(380.f, 20.f, 300.f), EPlaceholderShape::Cube, StoneColor, 500.f);
		Row.bSnapToGrid = true;
		Row.RequiredLevel = 2;
		Row.XP = 18.f;
		Row.FavouredAffinity = EAetherAffinity::Earth;
	}

	{
		FBuildableRow& Row = Add(TEXT("WoodGate"), TEXT("Wood Gate"), AGateStructure::StaticClass(), { {TEXT("Wood"), 6}, {TEXT("Fiber"), 2} },
			FVector(380.f, 20.f, 300.f), EPlaceholderShape::Cube, FLinearColor(0.5f, 0.32f, 0.12f), 200.f);
		Row.bSnapToGrid = true;
		Row.FavouredAffinity = EAetherAffinity::Earth;
	}

	// Furniture
	Add(TEXT("StorageChest"), TEXT("Storage Chest"), AStorageChest::StaticClass(), { {TEXT("Wood"), 6}, {TEXT("Fiber"), 2} },
		FVector(120.f, 70.f, 70.f), EPlaceholderShape::Cube, FLinearColor(0.5f, 0.35f, 0.08f), 150.f);
	Add(TEXT("Bedroll"), TEXT("Bedroll"), ABedrollStructure::StaticClass(), { {TEXT("Fiber"), 8} },
		FVector(90.f, 200.f, 12.f), EPlaceholderShape::Cube, FLinearColor(0.15f, 0.25f, 0.5f), 60.f);

	// Stations
	{
		FBuildableRow& Row = Add(TEXT("Campfire"), TEXT("Campfire"), ACraftingStation::StaticClass(), { {TEXT("Wood"), 3}, {TEXT("Stone"), 2} },
			FVector(100.f, 100.f, 50.f), EPlaceholderShape::Cone, FLinearColor(0.9f, 0.3f, 0.05f), 100.f);
		Row.Station = EStationType::Campfire;
		Row.FavouredAffinity = EAetherAffinity::Fire;
	}
	{
		FBuildableRow& Row = Add(TEXT("Workbench"), TEXT("Workbench"), ACraftingStation::StaticClass(), { {TEXT("Wood"), 8}, {TEXT("Stone"), 2} },
			FVector(200.f, 90.f, 100.f), EPlaceholderShape::Cube, FLinearColor(0.45f, 0.28f, 0.1f), 200.f);
		Row.Station = EStationType::Workbench;
		Row.XP = 20.f;
		Row.FavouredAffinity = EAetherAffinity::Air;
	}
	{
		FBuildableRow& Row = Add(TEXT("Forge"), TEXT("Forge"), ACraftingStation::StaticClass(), { {TEXT("Stone"), 10}, {TEXT("Wood"), 4} },
			FVector(160.f, 160.f, 180.f), EPlaceholderShape::Cylinder, StoneColor, 300.f);
		Row.Station = EStationType::Forge;
		Row.XP = 25.f;
		Row.FavouredAffinity = EAetherAffinity::Fire;
	}
	{
		FBuildableRow& Row = Add(TEXT("FarmPlot"), TEXT("Farm Plot"), AFarmPlot::StaticClass(), { {TEXT("Wood"), 4}, {TEXT("Fiber"), 4} },
			FVector(200.f, 200.f, 25.f), EPlaceholderShape::Cube, FLinearColor(0.12f, 0.06f, 0.02f), 100.f);
		Row.FavouredAffinity = EAetherAffinity::Water;
	}
}

void UAetherboundDataSubsystem::AddDefaultQuests()
{
	auto Add = [this](const TCHAR* Id, const TCHAR* Title, const TArray<FName>& Prerequisites) -> FQuestRow&
	{
		FQuestRow& Row = Quests.Add(FName(Id));
		Row.Title = FText::FromString(Title);
		Row.Prerequisites = Prerequisites;
		return Row;
	};
	auto Objective = [](FQuestRow& Row, EQuestObjectiveType Type, const TCHAR* TargetID, int32 Count, const TCHAR* Description)
	{
		FQuestObjective& Obj = Row.Objectives.AddDefaulted_GetRef();
		Obj.Type = Type;
		Obj.TargetID = FName(TargetID);
		Obj.Count = Count;
		Obj.Description = FText::FromString(Description);
	};

	{
		FQuestRow& Row = Add(TEXT("FirstSteps"), TEXT("First Steps"), {});
		Objective(Row, EQuestObjectiveType::GatherItem, TEXT("Wood"), 5, TEXT("Gather wood"));
		Objective(Row, EQuestObjectiveType::GatherItem, TEXT("Stone"), 5, TEXT("Gather stone"));
		Row.RewardItems = { {TEXT("Berry"), 5}, {TEXT("Water"), 3} };
		Row.RewardSkill = ESkillType::Crafting;
		Row.RewardXP = 25.f;
	}
	{
		FQuestRow& Row = Add(TEXT("AWildSpark"), TEXT("A Wild Spark"), { TEXT("FirstSteps") });
		Objective(Row, EQuestObjectiveType::CraftItem, TEXT("AetherSnare"), 2, TEXT("Craft Aether Snares"));
		Objective(Row, EQuestObjectiveType::CaptureAetherkin, TEXT("Fire"), 1, TEXT("Capture a Fire Aetherkin"));
		Row.RewardItems = { {TEXT("AetherShard"), 2} };
		Row.RewardSkill = ESkillType::Taming;
		Row.RewardXP = 50.f;
	}
	{
		FQuestRow& Row = Add(TEXT("LivingForge"), TEXT("The Living Forge"), { TEXT("AWildSpark") });
		Objective(Row, EQuestObjectiveType::BuildStructure, TEXT("Forge"), 1, TEXT("Build a Forge"));
		Objective(Row, EQuestObjectiveType::ActivateResonance, TEXT("Fire"), 1, TEXT("Bring a Fire Aetherkin near a structure"));
		Objective(Row, EQuestObjectiveType::CraftItem, TEXT("EmberAlloy"), 1, TEXT("Forge Ember Alloy with Fire resonance"));
		Row.RewardItems = { {TEXT("AetherShard"), 5} };
		Row.RewardSkill = ESkillType::Resonance;
		Row.RewardXP = 150.f;
	}
	{
		FQuestRow& Row = Add(TEXT("GreenThumb"), TEXT("Green Thumb"), { TEXT("FirstSteps") });
		Objective(Row, EQuestObjectiveType::BuildStructure, TEXT("FarmPlot"), 1, TEXT("Build a Farm Plot"));
		Objective(Row, EQuestObjectiveType::ReachSkillLevel, TEXT("Farming"), 2, TEXT("Reach Farming level 2"));
		Row.RewardItems = { {TEXT("BerrySeed"), 10} };
		Row.RewardSkill = ESkillType::Farming;
		Row.RewardXP = 50.f;
	}
}
