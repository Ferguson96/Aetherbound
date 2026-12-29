#include "Building/CraftingStation.h"
#include "AetherboundCharacter.h"
#include "Components/CraftingComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/ResonanceComponent.h"
#include "Components/SkillComponent.h"
#include "Data/AetherboundDataSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

static constexpr float CraftUpdateInterval = 0.1f;
static constexpr float AutoDeliverDistance = 800.f;

void ACraftingStation::BeginPlay()
{
	Super::BeginPlay();

	if (const FBuildableRow* Definition = GetDefinition())
	{
		StationType = Definition->Station;
	}
	GetWorldTimerManager().SetTimer(CraftTimer, this, &ACraftingStation::UpdateCrafting, CraftUpdateInterval, true);
}

float ACraftingStation::GetSpeedMultiplier() const
{
	return ResonanceComp->GetMultiplier(FavouredAffinity);
}

bool ACraftingStation::HasBonusOutputResonance() const
{
	switch (FavouredAffinity)
	{
	case EAetherAffinity::Fire:	return ResonanceComp->HasHybrid(EHybridResonance::Magma) || ResonanceComp->HasHybrid(EHybridResonance::Steam);
	case EAetherAffinity::Air:	return ResonanceComp->HasHybrid(EHybridResonance::Storm);
	default:					return false;
	}
}

float ACraftingStation::GetCurrentProgress() const
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	const FRecipeRow* Recipe = Data && Queue.Num() > 0 ? Data->FindRecipe(Queue[0].RecipeID) : nullptr;
	return Recipe && Recipe->CraftTime > 0.f ? FMath::Clamp(Queue[0].Progress / Recipe->CraftTime, 0.f, 1.f) : 0.f;
}

bool ACraftingStation::QueueRecipe(FName RecipeID)
{
	if (Queue.Num() >= MaxQueue)
	{
		return false;
	}
	FCraftJob& Job = Queue.AddDefaulted_GetRef();
	Job.RecipeID = RecipeID;
	return true;
}

void ACraftingStation::UpdateCrafting()
{
	if (Queue.Num() == 0)
	{
		return;
	}

	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	const FRecipeRow* Recipe = Data ? Data->FindRecipe(Queue[0].RecipeID) : nullptr;
	if (!Recipe)
	{
		Queue.RemoveAt(0); // Recipe no longer exists (old save).
		return;
	}

	// Work pauses if a required resonance is lost, and picks up again when it returns.
	if (Recipe->RequiredResonance != EAetherAffinity::None && !ResonanceComp->IsResonating(Recipe->RequiredResonance))
	{
		return;
	}

	Queue[0].Progress += CraftUpdateInterval * GetSpeedMultiplier();
	if (Queue[0].Progress >= Recipe->CraftTime)
	{
		const FName RecipeID = Queue[0].RecipeID;
		Queue.RemoveAt(0);
		CompleteJob(RecipeID);
	}
}

void ACraftingStation::CompleteJob(FName RecipeID)
{
	const FRecipeRow* Recipe = UAetherboundDataSubsystem::Get(this)->FindRecipe(RecipeID);
	FItemAmount Output = Recipe->Output;
	if (HasBonusOutputResonance() && FMath::FRand() < BonusOutputChance)
	{
		Output.Quantity *= 2;
	}
	FinishedItems.Add(Output);

	if (AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
	{
		Player->CraftingComp->GrantCraftRewards(*Recipe, Output.Quantity);
		if (GetSpeedMultiplier() > 1.f)
		{
			Player->SkillComp->AddXP(ESkillType::Resonance, Recipe->XP * 0.25f);
		}
		if (GetDistanceTo(Player) <= AutoDeliverDistance)
		{
			DeliverTo(Player);
		}
	}
}

void ACraftingStation::DeliverTo(AAetherboundCharacter* Player)
{
	for (int32 i = FinishedItems.Num() - 1; i >= 0; --i)
	{
		if (Player->InventoryComp->AddItem(FinishedItems[i].ItemID, FinishedItems[i].Quantity))
		{
			const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
			Player->ShowMessage(FString::Printf(TEXT("+%d %s"), FinishedItems[i].Quantity, *Data->GetItemName(FinishedItems[i].ItemID)), FLinearColor::Green);
			FinishedItems.RemoveAt(i);
		}
	}
}

FText ACraftingStation::GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const
{
	FString Prompt = FString::Printf(TEXT("Use %s"), *GetStructureName());
	const FString Resonance = ResonanceComp->Describe();
	if (!Resonance.IsEmpty())
	{
		Prompt += FString::Printf(TEXT("  [Resonance: %s | x%.2f speed]"), *Resonance, GetSpeedMultiplier());
	}
	return FText::FromString(Prompt);
}

void ACraftingStation::Interact_Implementation(AAetherboundCharacter* Player)
{
	if (Player)
	{
		DeliverTo(Player);
		Player->OpenCraftingMenu(this);
	}
}

void ACraftingStation::WriteSave(FSavedStructure& Data) const
{
	Super::WriteSave(Data);
	Data.CraftQueue = Queue;
	Data.FinishedItems = FinishedItems;
}

void ACraftingStation::ReadSave(const FSavedStructure& Data)
{
	Super::ReadSave(Data);
	Queue = Data.CraftQueue;
	FinishedItems = Data.FinishedItems;
}
