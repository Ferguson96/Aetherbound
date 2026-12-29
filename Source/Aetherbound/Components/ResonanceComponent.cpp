#include "Components/ResonanceComponent.h"
#include "AetherboundCharacter.h"
#include "Components/SkillComponent.h"
#include "Creatures/AetherkinBase.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

UResonanceComponent::UResonanceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UResonanceComponent::BeginPlay()
{
	Super::BeginPlay();

	// Random first delay so a big base doesn't scan all in the same frame.
	GetWorld()->GetTimerManager().SetTimer(UpdateTimer, this, &UResonanceComponent::UpdateResonance, UpdateInterval, true, FMath::FRandRange(0.05f, UpdateInterval));
}

float UResonanceComponent::GetStrength(EAetherAffinity Affinity) const
{
	const float* Found = Strengths.Find(Affinity);
	return Found ? *Found : 0.f;
}

float UResonanceComponent::GetMultiplier(EAetherAffinity Affinity) const
{
	return 1.f + FMath::Min(GetStrength(Affinity) * BonusPerStrength, MaxBonus);
}

void UResonanceComponent::UpdateResonance()
{
	const AActor* MyOwner = GetOwner();
	if (!MyOwner)
	{
		return;
	}

	// Each Resonance level makes every bond resonate 2% stronger.
	const AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	const float SkillFactor = Player ? 1.f + 0.02f * (Player->SkillComp->GetLevel(ESkillType::Resonance) - 1) : 1.f;

	TMap<EAetherAffinity, float> NewStrengths;
	for (TActorIterator<AAetherkinBase> It(GetWorld()); It; ++It)
	{
		const AAetherkinBase* Aetherkin = *It;
		if (Aetherkin->CurrentState != EAetherkinState::Active || Aetherkin->IsDefeated() || Aetherkin->Affinity == EAetherAffinity::None
			|| FVector::DistSquared(MyOwner->GetActorLocation(), Aetherkin->GetActorLocation()) > FMath::Square(Radius))
		{
			continue;
		}
		NewStrengths.FindOrAdd(Aetherkin->Affinity) += SkillFactor * (1.f + 0.1f * (Aetherkin->GetBondLevel() - 1) + 0.25f * Aetherkin->EvolutionStage);
	}

	TArray<EAetherAffinity> Present;
	NewStrengths.GetKeys(Present);

	TArray<EAetherAffinity> NewlyActive;
	bool bChanged = NewStrengths.Num() != Strengths.Num();
	for (const EAetherAffinity Affinity : Present)
	{
		const float Old = GetStrength(Affinity);
		if (Old <= 0.f)
		{
			NewlyActive.Add(Affinity);
		}
		bChanged |= !FMath::IsNearlyEqual(Old, NewStrengths[Affinity]);
	}
	if (!bChanged)
	{
		return;
	}

	Strengths = NewStrengths;
	ActiveHybrids.Reset();
	for (int32 i = 0; i < Present.Num(); ++i)
	{
		for (int32 j = i + 1; j < Present.Num(); ++j)
		{
			const EHybridResonance Hybrid = AetherAffinity::GetHybrid(Present[i], Present[j]);
			if (Hybrid != EHybridResonance::None)
			{
				ActiveHybrids.AddUnique(Hybrid);
			}
		}
	}

	OnResonanceChanged.Broadcast();
	for (const EAetherAffinity Affinity : NewlyActive)
	{
		OnResonanceActivated.Broadcast(Affinity);
	}
}

FString UResonanceComponent::Describe() const
{
	TArray<FString> Parts;
	for (const TPair<EAetherAffinity, float>& Pair : Strengths)
	{
		Parts.Add(FString::Printf(TEXT("%s %.1f"), *AetherAffinity::ToString(Pair.Key), Pair.Value));
	}
	for (const EHybridResonance Hybrid : ActiveHybrids)
	{
		Parts.Add(AetherAffinity::ToString(Hybrid));
	}
	return FString::Join(Parts, TEXT(", "));
}
