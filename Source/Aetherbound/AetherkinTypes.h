#pragma once

#include "CoreMinimal.h"
#include "Templates/SubclassOf.h"
#include "AetherkinTypes.generated.h"

class AAetherkinBase;

UENUM(BlueprintType)
enum class EAetherAffinity : uint8
{
	None		UMETA(DisplayName = "None"),
	Fire		UMETA(DisplayName = "Fire"),
	Water		UMETA(DisplayName = "Water"),
	Earth		UMETA(DisplayName = "Earth"),
	Air			UMETA(DisplayName = "Air"),
	Shadow		UMETA(DisplayName = "Shadow"),
	Light		UMETA(DisplayName = "Light")
};

UENUM(BlueprintType)
enum class EAetherkinState : uint8
{
	Wild		UMETA(DisplayName = "Wild"),
	Weakened	UMETA(DisplayName = "Weakened"),
	Captured	UMETA(DisplayName = "Captured"),
	Bonded		UMETA(DisplayName = "Bonded"),
	Active		UMETA(DisplayName = "Active")
};

/** How a wild Aetherkin reacts to the player. */
UENUM(BlueprintType)
enum class EAetherkinTemperament : uint8
{
	/** Shadow is Aggressive, Air and Light are Skittish, the rest are Calm. */
	FromAffinity	UMETA(DisplayName = "From Affinity"),
	/** Fights back when hurt. */
	Calm			UMETA(DisplayName = "Calm"),
	/** Attacks players who come close. */
	Aggressive		UMETA(DisplayName = "Aggressive"),
	/** Runs away when hurt. */
	Skittish		UMETA(DisplayName = "Skittish")
};

/** Produced when two different affinities resonate at the same place. */
UENUM(BlueprintType)
enum class EHybridResonance : uint8
{
	None		UMETA(DisplayName = "None"),
	Steam		UMETA(DisplayName = "Steam (Fire + Water)"),
	Magma		UMETA(DisplayName = "Magma (Fire + Earth)"),
	Growth		UMETA(DisplayName = "Growth (Water + Earth)"),
	Storm		UMETA(DisplayName = "Storm (Water + Air)"),
	Twilight	UMETA(DisplayName = "Twilight (Shadow + Light)")
};

USTRUCT(BlueprintType)
struct FAetherkinStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float CurrentHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "0.0"))
	float CaptureResistance = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "1"))
	int32 Level = 1;
};

/** A bonded Aetherkin as plain data, so it can be summoned, recalled and saved. */
USTRUCT(BlueprintType)
struct FStoredAetherkin
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin")
	FGuid Id;

	/** Class to spawn when summoned. */
	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin")
	TSubclassOf<AAetherkinBase> SpeciesClass;

	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin")
	FString Nickname;

	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin")
	EAetherAffinity Affinity = EAetherAffinity::None;

	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin")
	FAetherkinStats Stats;

	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin")
	float AttackDamage = 8.f;

	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin")
	float BondXP = 0.f;

	/** Progress towards the next level. */
	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin")
	float GrowthXP = 0.f;

	/** 0 = base form, 1 = Greater, 2 = Elder. */
	UPROPERTY(BlueprintReadOnly, Category = "Aetherkin")
	int32 EvolutionStage = 0;

	FString GetFullName() const;

	/** Bond level 1-10; every 100 bond XP is a level. Higher bond means stronger resonance. */
	int32 GetBondLevel() const { return BondLevelFromXP(BondXP); }
	static int32 BondLevelFromXP(float XP) { return FMath::Clamp(1 + FMath::FloorToInt32(XP / 100.f), 1, 10); }
};

/** Shared affinity rules and lookups. */
namespace AetherAffinity
{
	/** 1.5 when Attacker beats Defender, 0.67 when it loses, else 1. Water > Fire > Air > Earth > Water; Shadow and Light beat each other. */
	AETHERBOUND_API float GetDamageMultiplier(EAetherAffinity Attacker, EAetherAffinity Defender);
	AETHERBOUND_API EHybridResonance GetHybrid(EAetherAffinity A, EAetherAffinity B);
	AETHERBOUND_API FLinearColor GetColor(EAetherAffinity Affinity);
	/** "Elder Fire Aetherkin", or the nickname with its stage in front. */
	AETHERBOUND_API FString MakeName(const FString& Nickname, EAetherAffinity Affinity, int32 EvolutionStage);
	AETHERBOUND_API FString ToString(EAetherAffinity Affinity);
	AETHERBOUND_API FString ToString(EHybridResonance Hybrid);
}
