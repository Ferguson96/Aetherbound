#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/AetherboundDataTypes.h"
#include "SkillComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnSkillLevelUp, ESkillType, Skill, int32, NewLevel);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnSkillXPGained, ESkillType, Skill, float, Amount, float, TotalXP);

/** XP and levels for every skill. Summoned Aetherkin with a skill's matching affinity speed it up. */
UCLASS(ClassGroup=(Aetherbound), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API USkillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USkillComponent();

	/** Adds BaseAmount times the Aetherkin multiplier. Returns the XP actually gained. */
	UFUNCTION(BlueprintCallable, Category = "Skills")
	float AddXP(ESkillType Skill, float BaseAmount);

	UFUNCTION(BlueprintPure, Category = "Skills")
	int32 GetLevel(ESkillType Skill) const;

	UFUNCTION(BlueprintPure, Category = "Skills")
	float GetXP(ESkillType Skill) const;

	/** 0-1 progress towards the next level (1 at max level). */
	UFUNCTION(BlueprintPure, Category = "Skills")
	float GetLevelProgress(ESkillType Skill) const;

	/** 1.0 plus XPBonusPerAetherkin for each matching summoned Aetherkin, up to MaxXPBonus. */
	UFUNCTION(BlueprintPure, Category = "Skills")
	float GetXPMultiplier(ESkillType Skill) const;

	/** Total XP needed to be at the given level. */
	UFUNCTION(BlueprintPure, Category = "Skills")
	float GetXPForLevel(int32 Level) const;

	static EAetherAffinity GetMatchingAffinity(ESkillType Skill);
	static FString GetSkillName(ESkillType Skill);

	const TMap<ESkillType, float>& GetAllXP() const { return SkillXP; }
	void RestoreXP(const TMap<ESkillType, float>& SavedXP) { SkillXP = SavedXP; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills", meta = (ClampMin = "2"))
	int32 MaxLevel = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills")
	float XPBonusPerAetherkin = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills")
	float MaxXPBonus = 1.f;

	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnSkillLevelUp OnSkillLevelUp;

	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnSkillXPGained OnSkillXPGained;

private:
	UPROPERTY()
	TMap<ESkillType, float> SkillXP;
};
