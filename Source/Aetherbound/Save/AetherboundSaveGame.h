#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Components/InventoryComponent.h"
#include "Data/AetherboundDataTypes.h"
#include "AetherboundSaveGame.generated.h"

/** A recipe being worked on at a station. */
USTRUCT(BlueprintType)
struct FCraftJob
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Crafting")
	FName RecipeID;

	/** Seconds of work done. */
	UPROPERTY(BlueprintReadOnly, Category = "Crafting")
	float Progress = 0.f;
};

USTRUCT()
struct FSavedStructure
{
	GENERATED_BODY()

	UPROPERTY()
	FName BuildableID;

	UPROPERTY()
	FTransform Transform;

	UPROPERTY()
	float Health = 1.f;

	// Crafting stations
	UPROPERTY()
	TArray<FCraftJob> CraftQueue;

	UPROPERTY()
	TArray<FItemAmount> FinishedItems;

	/** Storage chests */
	UPROPERTY()
	TArray<FInventorySlot> StoredItems;

	/** Farm plots: seconds grown, or -1 when nothing is planted. */
	UPROPERTY()
	float CropGrowth = -1.f;
};

USTRUCT(BlueprintType)
struct FQuestProgress
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	FName QuestID;

	/** One entry per objective. */
	UPROPERTY(BlueprintReadOnly, Category = "Quest")
	TArray<int32> Counts;
};

UCLASS()
class AETHERBOUND_API UAetherboundSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Bump when the layout changes in a way old saves can't handle. */
	static constexpr int32 CurrentVersion = 1;

	UPROPERTY()
	int32 SaveVersion = 0;

	UPROPERTY()
	FString MapName;

	UPROPERTY()
	FTransform PlayerTransform;

	UPROPERTY()
	bool bHasRespawnPoint = false;

	UPROPERTY()
	FTransform RespawnPoint;

	UPROPERTY()
	float Health = 100.f;

	UPROPERTY()
	float Hunger = 100.f;

	UPROPERTY()
	float Thirst = 100.f;

	UPROPERTY()
	float Stamina = 100.f;

	UPROPERTY()
	TArray<FInventorySlot> InventorySlots;

	UPROPERTY()
	FName EquippedTool;

	UPROPERTY()
	FName EquippedDevice;

	UPROPERTY()
	TArray<FStoredAetherkin> Party;

	UPROPERTY()
	TMap<ESkillType, float> SkillXP;

	UPROPERTY()
	TArray<FQuestProgress> ActiveQuests;

	UPROPERTY()
	TArray<FName> CompletedQuests;

	UPROPERTY()
	TArray<FItemAmount> PendingRewards;

	UPROPERTY()
	TArray<FSavedStructure> Structures;
};
