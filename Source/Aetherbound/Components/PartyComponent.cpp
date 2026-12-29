#include "Components/PartyComponent.h"
#include "AI/AetherkinAIController.h"
#include "Creatures/AetherkinBase.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "TimerManager.h"

static constexpr float PartyUpdateInterval = 1.f;

UPartyComponent::UPartyComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPartyComponent::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetTimerManager().SetTimer(UpdateTimer, this, &UPartyComponent::UpdateParty, PartyUpdateInterval, true);
}

bool UPartyComponent::AddAetherkin(AAetherkinBase* Aetherkin)
{
	if (!Aetherkin || IsFull())
	{
		return false;
	}

	IAetherkinInterface::Execute_SetState(Aetherkin, EAetherkinState::Bonded);
	Party.Add(Aetherkin->MakeStoredData());
	Aetherkin->Destroy();
	OnPartyChanged.Broadcast();
	return true;
}

bool UPartyComponent::ReleaseAetherkin(int32 Index)
{
	if (!Party.IsValidIndex(Index))
	{
		return false;
	}

	RecallAetherkin(Index);
	Party.RemoveAt(Index);
	OnPartyChanged.Broadcast();
	return true;
}

AAetherkinBase* UPartyComponent::GetSummonedActor(int32 Index) const
{
	if (!Party.IsValidIndex(Index))
	{
		return nullptr;
	}
	const TObjectPtr<AAetherkinBase>* Found = SummonedActors.Find(Party[Index].Id);
	return Found && IsValid(*Found) && !(*Found)->IsDefeated() ? Found->Get() : nullptr;
}

bool UPartyComponent::SummonAetherkin(int32 Index)
{
	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !Party.IsValidIndex(Index) || GetSummonedActor(Index))
	{
		return false;
	}

	const FStoredAetherkin Member = Party[Index];
	if (!Member.SpeciesClass || Member.Stats.CurrentHealth < Member.Stats.MaxHealth * MinHealthToSummon)
	{
		return false;
	}

	// Fan companions out behind the player.
	const FVector Offset = FRotator(0.f, OwnerPawn->GetActorRotation().Yaw + 120.f + Index * 24.f, 0.f).Vector() * 220.f;
	const FTransform SpawnTransform(OwnerPawn->GetActorRotation(), OwnerPawn->GetActorLocation() + Offset);

	AAetherkinBase* Summoned = GetWorld()->SpawnActorDeferred<AAetherkinBase>(Member.SpeciesClass, SpawnTransform, OwnerPawn, OwnerPawn,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Summoned)
	{
		return false;
	}

	Summoned->InitFromStoredData(Member);
	Summoned->FinishSpawning(SpawnTransform);
	SummonedActors.Add(Member.Id, Summoned);
	OnPartyChanged.Broadcast();
	return true;
}

bool UPartyComponent::RecallAetherkin(int32 Index)
{
	AAetherkinBase* Summoned = GetSummonedActor(Index);
	if (!Summoned)
	{
		return false;
	}

	SyncMember(Party[Index]);
	SummonedActors.Remove(Party[Index].Id);
	Summoned->Destroy();
	OnPartyChanged.Broadcast();
	return true;
}

bool UPartyComponent::ToggleSummon(int32 Index)
{
	return GetSummonedActor(Index) ? RecallAetherkin(Index) : SummonAetherkin(Index);
}

void UPartyComponent::RecallAll()
{
	for (int32 i = 0; i < Party.Num(); ++i)
	{
		RecallAetherkin(i);
	}
}

int32 UPartyComponent::CountSummoned(EAetherAffinity Affinity) const
{
	int32 Count = 0;
	for (int32 i = 0; i < Party.Num(); ++i)
	{
		if (Party[i].Affinity == Affinity && GetSummonedActor(i))
		{
			++Count;
		}
	}
	return Count;
}

void UPartyComponent::GrantGrowthXP(float Amount)
{
	for (int32 i = 0; i < Party.Num(); ++i)
	{
		if (AAetherkinBase* Summoned = GetSummonedActor(i))
		{
			Summoned->AddGrowthXP(Amount);
		}
	}
}

void UPartyComponent::CommandAttack(AActor* Target)
{
	for (int32 i = 0; i < Party.Num(); ++i)
	{
		AAetherkinBase* Summoned = GetSummonedActor(i);
		if (Summoned && !Summoned->bStaying)
		{
			if (AAetherkinAIController* AI = Cast<AAetherkinAIController>(Summoned->GetController()))
			{
				AI->SetCombatTarget(Target);
			}
		}
	}
}

void UPartyComponent::SyncMember(FStoredAetherkin& Member) const
{
	const TObjectPtr<AAetherkinBase>* Found = SummonedActors.Find(Member.Id);
	if (Found && IsValid(*Found))
	{
		Member.Stats = (*Found)->Stats;
		Member.BondXP = (*Found)->BondXP;
		Member.AttackDamage = (*Found)->AttackDamage;
		Member.GrowthXP = (*Found)->GrowthXP;
		Member.EvolutionStage = (*Found)->EvolutionStage;
	}
}

void UPartyComponent::SyncFromWorld()
{
	for (FStoredAetherkin& Member : Party)
	{
		SyncMember(Member);
	}
}

void UPartyComponent::RestoreParty(const TArray<FStoredAetherkin>& SavedParty)
{
	RecallAll();
	SummonedActors.Empty();
	Party = SavedParty;
	OnPartyChanged.Broadcast();
}

void UPartyComponent::UpdateParty()
{
	bool bChanged = false;
	for (int32 i = 0; i < Party.Num(); ++i)
	{
		FStoredAetherkin& Member = Party[i];
		if (AAetherkinBase* Summoned = GetSummonedActor(i))
		{
			Summoned->BondXP += BondXPPerSecond * PartyUpdateInterval;
			SyncMember(Member);
		}
		else if (SummonedActors.Contains(Member.Id))
		{
			// Fainted (or removed by the level): back to resting.
			SyncMember(Member);
			SummonedActors.Remove(Member.Id);
			bChanged = true;
		}
		else
		{
			Member.Stats.CurrentHealth = FMath::Min(Member.Stats.CurrentHealth + Member.Stats.MaxHealth * RestingHealRate * PartyUpdateInterval, Member.Stats.MaxHealth);
		}
	}

	if (bChanged)
	{
		OnPartyChanged.Broadcast();
	}
}
