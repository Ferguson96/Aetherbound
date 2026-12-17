#pragma once

#include "CoreMinimal.h"
#include "AetherkinTypes.generated.h"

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
	Wild,
	Weakened,
	Captured,
	Bonded,
	Active
};

USTRUCT(BlueprintType)
struct FAetherkinStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CurrentHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CaptureResistance = 50.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Level = 1;
};