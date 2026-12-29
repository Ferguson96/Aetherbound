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
	Wild		UMETA(DisplayName = "Wild"),
	Weakened	UMETA(DisplayName = "Weakened"),
	Captured	UMETA(DisplayName = "Captured"),
	Bonded		UMETA(DisplayName = "Bonded"),
	Active		UMETA(DisplayName = "Active")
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
