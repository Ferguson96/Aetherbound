#include "Components/QuestComponent.h"
#include "Building/BuildableStructure.h"
#include "Components/InventoryComponent.h"
#include "Components/PartyComponent.h"
#include "Components/ResonanceComponent.h"
#include "Components/SkillComponent.h"
#include "Data/AetherboundDataSubsystem.h"
#include "Engine/World.h"
#include "EngineUtils.h"

UQuestComponent::UQuestComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UQuestComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UInventoryComponent* Inventory = GetOwner()->FindComponentByClass<UInventoryComponent>())
	{
		Inventory->OnInventoryChanged.AddDynamic(this, &UQuestComponent::DeliverPendingRewards);
	}
	StartAvailableQuests();
}

void UQuestComponent::StartAvailableQuests()
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	if (!Data)
	{
		return;
	}

	TArray<FName> Started;
	for (const TPair<FName, FQuestRow>& Pair : Data->GetQuests())
	{
		const FName QuestID = Pair.Key;
		const bool bAlreadyActive = ActiveQuests.ContainsByPredicate([QuestID](const FQuestProgress& Progress) { return Progress.QuestID == QuestID; });
		const bool bLocked = Pair.Value.Prerequisites.ContainsByPredicate([this](const FName& Required) { return !IsQuestComplete(Required); });
		if (bAlreadyActive || bLocked || IsQuestComplete(QuestID))
		{
			continue;
		}

		FQuestProgress& Progress = ActiveQuests.AddDefaulted_GetRef();
		Progress.QuestID = QuestID;
		for (const FQuestObjective& Objective : Pair.Value.Objectives)
		{
			Progress.Counts.Add(FMath::Min(GetInitialCount(Objective), Objective.Count));
		}
		Started.Add(QuestID);
	}

	for (const FName QuestID : Started)
	{
		OnQuestStarted.Broadcast(QuestID);
	}
	if (Started.Num() > 0)
	{
		CompleteFinishedQuests();
	}
}

int32 UQuestComponent::GetInitialCount(const FQuestObjective& Objective) const
{
	const AActor* MyOwner = GetOwner();
	const bool bAny = Objective.TargetID.IsNone();
	int32 Count = 0;

	switch (Objective.Type)
	{
	case EQuestObjectiveType::GatherItem:
	case EQuestObjectiveType::CraftItem:
		if (const UInventoryComponent* Inventory = MyOwner->FindComponentByClass<UInventoryComponent>())
		{
			Count = Inventory->GetItemCount(Objective.TargetID);
		}
		break;
	case EQuestObjectiveType::CaptureAetherkin:
		if (const UPartyComponent* PartyComponent = MyOwner->FindComponentByClass<UPartyComponent>())
		{
			for (const FStoredAetherkin& Member : PartyComponent->Party)
			{
				Count += bAny || Objective.TargetID == FName(*AetherAffinity::ToString(Member.Affinity)) ? 1 : 0;
			}
		}
		break;
	case EQuestObjectiveType::BuildStructure:
		for (TActorIterator<ABuildableStructure> It(GetWorld()); It; ++It)
		{
			Count += bAny || It->BuildableID == Objective.TargetID ? 1 : 0;
		}
		break;
	case EQuestObjectiveType::ActivateResonance:
		for (TActorIterator<ABuildableStructure> It(GetWorld()); It; ++It)
		{
			for (const EAetherAffinity Affinity : { EAetherAffinity::Fire, EAetherAffinity::Water, EAetherAffinity::Earth, EAetherAffinity::Air, EAetherAffinity::Shadow, EAetherAffinity::Light })
			{
				if (It->ResonanceComp->IsResonating(Affinity) && (bAny || Objective.TargetID == FName(*AetherAffinity::ToString(Affinity))))
				{
					++Count;
				}
			}
		}
		break;
	case EQuestObjectiveType::ReachSkillLevel:
		if (const USkillComponent* Skills = MyOwner->FindComponentByClass<USkillComponent>())
		{
			const int64 Value = StaticEnum<ESkillType>()->GetValueByNameString(Objective.TargetID.ToString());
			Count = Value != INDEX_NONE ? Skills->GetLevel(static_cast<ESkillType>(Value)) : 0;
		}
		break;
	default:
		break;
	}
	return Count;
}

void UQuestComponent::NotifyEvent(EQuestObjectiveType Type, FName TargetID, int32 Count)
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	if (!Data || Count <= 0)
	{
		return;
	}

	for (FQuestProgress& Progress : ActiveQuests)
	{
		const FQuestRow* Quest = Data->FindQuest(Progress.QuestID);
		if (!Quest)
		{
			continue;
		}
		for (int32 i = 0; i < Quest->Objectives.Num() && i < Progress.Counts.Num(); ++i)
		{
			const FQuestObjective& Objective = Quest->Objectives[i];
			if (Objective.Type == Type && (Objective.TargetID.IsNone() || Objective.TargetID == TargetID))
			{
				const int32 NewCount = Type == EQuestObjectiveType::ReachSkillLevel ? FMath::Max(Progress.Counts[i], Count) : Progress.Counts[i] + Count;
				Progress.Counts[i] = FMath::Min(NewCount, Objective.Count);
			}
		}
	}

	CompleteFinishedQuests();
}

bool UQuestComponent::IsFinished(const FQuestProgress& Progress) const
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	const FQuestRow* Quest = Data ? Data->FindQuest(Progress.QuestID) : nullptr;
	if (!Quest)
	{
		return false;
	}
	for (int32 i = 0; i < Quest->Objectives.Num(); ++i)
	{
		if (!Progress.Counts.IsValidIndex(i) || Progress.Counts[i] < Quest->Objectives[i].Count)
		{
			return false;
		}
	}
	return true;
}

void UQuestComponent::CompleteFinishedQuests()
{
	// Rewards can trigger more quest events, so take one finished quest off the list at a time.
	bool bCompletedAny = false;
	while (true)
	{
		const int32 Index = ActiveQuests.IndexOfByPredicate([this](const FQuestProgress& Progress) { return IsFinished(Progress); });
		if (Index == INDEX_NONE)
		{
			break;
		}

		const FName QuestID = ActiveQuests[Index].QuestID;
		ActiveQuests.RemoveAt(Index);
		CompletedQuests.AddUnique(QuestID);
		bCompletedAny = true;

		const FQuestRow* Quest = UAetherboundDataSubsystem::Get(this)->FindQuest(QuestID);
		OnQuestCompleted.Broadcast(QuestID);
		PendingRewards.Append(Quest->RewardItems);
		DeliverPendingRewards();
		if (USkillComponent* Skills = GetOwner()->FindComponentByClass<USkillComponent>())
		{
			Skills->AddXP(Quest->RewardSkill, Quest->RewardXP);
		}
	}

	if (bCompletedAny)
	{
		StartAvailableQuests();
	}
}

void UQuestComponent::DeliverPendingRewards()
{
	UInventoryComponent* Inventory = GetOwner()->FindComponentByClass<UInventoryComponent>();
	if (bDelivering || !Inventory)
	{
		return; // Adding items fires OnInventoryChanged, which calls this again.
	}

	bDelivering = true;
	for (int32 i = PendingRewards.Num() - 1; i >= 0; --i)
	{
		if (Inventory->AddItem(PendingRewards[i].ItemID, PendingRewards[i].Quantity))
		{
			PendingRewards.RemoveAt(i);
		}
	}
	bDelivering = false;
}

void UQuestComponent::WriteSave(UAetherboundSaveGame& Save) const
{
	Save.ActiveQuests = ActiveQuests;
	Save.CompletedQuests = CompletedQuests;
	Save.PendingRewards = PendingRewards;
}

void UQuestComponent::Reset()
{
	ActiveQuests.Empty();
	CompletedQuests.Empty();
	PendingRewards.Empty();
}

void UQuestComponent::ReadSave(const UAetherboundSaveGame& Save)
{
	ActiveQuests = Save.ActiveQuests;
	CompletedQuests = Save.CompletedQuests;
	PendingRewards = Save.PendingRewards;
	StartAvailableQuests(); // Picks up quests added since the save was made.
}
