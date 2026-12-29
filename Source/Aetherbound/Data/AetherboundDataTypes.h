#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Templates/SubclassOf.h"
#include "AetherkinTypes.h"
#include "AetherboundDataTypes.generated.h"

class ABuildableStructure;
class UStaticMesh;

UENUM(BlueprintType)
enum class ESkillType : uint8
{
	Woodcutting,
	Mining,
	Foraging,
	Farming,
	Smithing,
	Crafting,
	Cooking,
	Building,
	Combat,
	Taming,
	Resonance
};

UENUM(BlueprintType)
enum class EItemType : uint8
{
	Resource,
	Consumable,
	/** Equips in the main hand (weapons and gathering tools). */
	Tool,
	/** Equips in the capture slot; one is used up per capture attempt. */
	CaptureDevice
};

UENUM(BlueprintType)
enum class EStationType : uint8
{
	/** Craftable anywhere, by hand. */
	Hand,
	Workbench,
	Forge,
	Campfire
};

UENUM(BlueprintType)
enum class EPlaceholderShape : uint8
{
	Cube,
	Sphere,
	Cylinder,
	Cone
};

UENUM(BlueprintType)
enum class EQuestObjectiveType : uint8
{
	/** TargetID = item ID. */
	GatherItem,
	/** TargetID = item ID of the output. */
	CraftItem,
	/** TargetID = affinity name (e.g. Fire). */
	DefeatAetherkin,
	/** TargetID = affinity name. */
	CaptureAetherkin,
	/** TargetID = buildable ID. */
	BuildStructure,
	/** TargetID = skill name; Count = level to reach. */
	ReachSkillLevel,
	/** TargetID = affinity name. Fires when a structure starts resonating with it. */
	ActivateResonance
};

USTRUCT(BlueprintType)
struct FItemAmount
{
	GENERATED_BODY()

	FItemAmount() = default;
	FItemAmount(FName InItemID, int32 InQuantity) : ItemID(InItemID), Quantity(InQuantity) {}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FName ItemID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	int32 Quantity = 1;
};

/** Item definition. Row name = item ID. */
USTRUCT(BlueprintType)
struct FItemRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	EItemType Type = EItemType::Resource;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStack = 99;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Consumable")
	float HealthRestore = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Consumable")
	float HungerRestore = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Consumable")
	float ThirstRestore = 0.f;

	/** Added to melee damage while equipped. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
	float AttackDamage = 0.f;

	/** Gathering skill this tool helps with (only if GatherMultiplier > 1). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
	ESkillType GatherSkill = ESkillType::Woodcutting;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
	float GatherMultiplier = 1.f;

	/** Added to capture power while equipped. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float CapturePower = 0.f;
};

/** Crafting recipe. Row name = recipe ID. */
USTRUCT(BlueprintType)
struct FRecipeRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe")
	EStationType Station = EStationType::Hand;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe")
	TArray<FItemAmount> Ingredients;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe")
	FItemAmount Output;

	/** Seconds at a station before resonance bonuses. Hand crafting is instant. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe")
	float CraftTime = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe")
	ESkillType Skill = ESkillType::Crafting;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe")
	int32 RequiredLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe")
	float XP = 10.f;

	/** If set, the station must be resonating with this affinity: how Resonance unlocks new recipes. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recipe")
	EAetherAffinity RequiredResonance = EAetherAffinity::None;
};

/** Placeable structure. Row name = buildable ID. */
USTRUCT(BlueprintType)
struct FBuildableRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	TSubclassOf<ABuildableStructure> StructureClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	TArray<FItemAmount> Cost;

	/** Footprint in cm. Also the size of the placeholder shape. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	FVector Size = FVector(100.f);

	/** Real mesh, pivot at the bottom centre. If empty, a coloured placeholder shape is used. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	TSoftObjectPtr<UStaticMesh> Mesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	EPlaceholderShape PlaceholderShape = EPlaceholderShape::Cube;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	FLinearColor PlaceholderColor = FLinearColor::Gray;

	/** Snap to the building grid (floors, walls) instead of placing freely (stations). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	bool bSnapToGrid = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	float MaxHealth = 200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	int32 RequiredLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	float XP = 10.f;

	/** For crafting stations: which recipes it offers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	EStationType Station = EStationType::Hand;

	/** Affinity that powers this structure's main bonus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buildable")
	EAetherAffinity FavouredAffinity = EAetherAffinity::None;
};

USTRUCT(BlueprintType)
struct FQuestObjective
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	EQuestObjectiveType Type = EQuestObjectiveType::GatherItem;

	/** What to match (see EQuestObjectiveType). None matches anything. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FName TargetID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	int32 Count = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FText Description;
};

/** Quest definition. Row name = quest ID. */
USTRUCT(BlueprintType)
struct FQuestRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	FText Title;

	/** Starts by itself once these quests are complete (empty = from the beginning). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	TArray<FName> Prerequisites;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	TArray<FQuestObjective> Objectives;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	TArray<FItemAmount> RewardItems;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	ESkillType RewardSkill = ESkillType::Resonance;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest")
	float RewardXP = 0.f;
};
