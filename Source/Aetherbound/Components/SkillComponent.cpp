#include "Components/SkillComponent.h"
#include "Components/PartyComponent.h"
#include "GameFramework/Actor.h"

USkillComponent::USkillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

float USkillComponent::GetXPForLevel(int32 Level) const
{
	// Level 2 = 100, level 3 = 280, level 5 = 880, level 10 = 3780...
	const float N = static_cast<float>(FMath::Max(Level, 1) - 1);
	return 40.f * N * N + 60.f * N;
}

float USkillComponent::GetXP(ESkillType Skill) const
{
	const float* XP = SkillXP.Find(Skill);
	return XP ? *XP : 0.f;
}

int32 USkillComponent::GetLevel(ESkillType Skill) const
{
	const float XP = GetXP(Skill);
	int32 Result = 1;
	while (Result < MaxLevel && XP >= GetXPForLevel(Result + 1))
	{
		++Result;
	}
	return Result;
}

float USkillComponent::GetLevelProgress(ESkillType Skill) const
{
	const int32 Current = GetLevel(Skill);
	if (Current >= MaxLevel)
	{
		return 1.f;
	}
	const float Start = GetXPForLevel(Current);
	return (GetXP(Skill) - Start) / (GetXPForLevel(Current + 1) - Start);
}

float USkillComponent::GetXPMultiplier(ESkillType Skill) const
{
	const UPartyComponent* PartyComponent = GetOwner() ? GetOwner()->FindComponentByClass<UPartyComponent>() : nullptr;
	const int32 Matching = PartyComponent ? PartyComponent->CountSummoned(GetMatchingAffinity(Skill)) : 0;
	return 1.f + FMath::Min(Matching * XPBonusPerAetherkin, MaxXPBonus);
}

float USkillComponent::AddXP(ESkillType Skill, float BaseAmount)
{
	if (BaseAmount <= 0.f)
	{
		return 0.f;
	}

	const int32 OldLevel = GetLevel(Skill);
	const float Gained = BaseAmount * GetXPMultiplier(Skill);
	const float NewTotal = GetXP(Skill) + Gained;
	SkillXP.Add(Skill, NewTotal);
	OnSkillXPGained.Broadcast(Skill, Gained, NewTotal);

	const int32 NewLevel = GetLevel(Skill);
	if (NewLevel > OldLevel)
	{
		OnSkillLevelUp.Broadcast(Skill, NewLevel);
	}
	return Gained;
}

EAetherAffinity USkillComponent::GetMatchingAffinity(ESkillType Skill)
{
	switch (Skill)
	{
	case ESkillType::Smithing:
	case ESkillType::Cooking:		return EAetherAffinity::Fire;
	case ESkillType::Farming:
	case ESkillType::Foraging:		return EAetherAffinity::Water;
	case ESkillType::Mining:
	case ESkillType::Building:		return EAetherAffinity::Earth;
	case ESkillType::Woodcutting:
	case ESkillType::Crafting:		return EAetherAffinity::Air;
	case ESkillType::Combat:		return EAetherAffinity::Shadow;
	case ESkillType::Taming:
	case ESkillType::Resonance:		return EAetherAffinity::Light;
	default:						return EAetherAffinity::None;
	}
}

FString USkillComponent::GetSkillName(ESkillType Skill)
{
	return StaticEnum<ESkillType>()->GetNameStringByValue(static_cast<int64>(Skill));
}
