#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/AetherboundDataTypes.h"
#include "Save/AetherboundSaveGame.h"
#include "QuestComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnQuestEvent, FName, QuestID);

/**
 * Tracks data-driven quests. Quests start by themselves once their prerequisites are done.
 * Other systems report what happened through NotifyEvent.
 */
UCLASS(ClassGroup=(Aetherbound), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API UQuestComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UQuestComponent();

	/** Report progress. For ReachSkillLevel, Count is the new level rather than an increment. */
	UFUNCTION(BlueprintCallable, Category = "Quests")
	void NotifyEvent(EQuestObjectiveType Type, FName TargetID, int32 Count);

	UFUNCTION(BlueprintPure, Category = "Quests")
	bool IsQuestComplete(FName QuestID) const { return CompletedQuests.Contains(QuestID); }

	const TArray<FQuestProgress>& GetActiveQuests() const { return ActiveQuests; }

	void WriteSave(UAetherboundSaveGame& Save) const;
	/** Drops current progress before a load, so restoring the inventory can't hand out old rewards. */
	void Reset();
	void ReadSave(const UAetherboundSaveGame& Save);

	UPROPERTY(BlueprintAssignable, Category = "Quests|Events")
	FOnQuestEvent OnQuestStarted;

	UPROPERTY(BlueprintAssignable, Category = "Quests|Events")
	FOnQuestEvent OnQuestCompleted;

protected:
	virtual void BeginPlay() override;

private:
	void StartAvailableQuests();
	void CompleteFinishedQuests();
	bool IsFinished(const FQuestProgress& Progress) const;
	/** Progress already made before the quest started (items held, structures built...). */
	int32 GetInitialCount(const FQuestObjective& Objective) const;

	UFUNCTION()
	void DeliverPendingRewards();

	UPROPERTY()
	TArray<FQuestProgress> ActiveQuests;

	UPROPERTY()
	TArray<FName> CompletedQuests;

	/** Rewards that didn't fit in the inventory yet. */
	UPROPERTY()
	TArray<FItemAmount> PendingRewards;

	bool bDelivering = false;
};
