#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AetherkinTypes.h"
#include "AetherkinSpawner.generated.h"

/** Keeps a small population of wild Aetherkin around it. Drop one in the level for each affinity you want. */
UCLASS()
class AETHERBOUND_API AAetherkinSpawner : public AActor
{
	GENERATED_BODY()

public:
	AAetherkinSpawner();

	/** Spawns one wild Aetherkin, dropped onto the ground near Location. */
	static AAetherkinBase* SpawnWild(UWorld* World, TSubclassOf<AAetherkinBase> SpeciesClass, EAetherAffinity SpawnAffinity, int32 SpawnLevel, const FVector& Location);

	/** Species to spawn. Empty = the basic placeholder Aetherkin. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	TSubclassOf<AAetherkinBase> Species;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	EAetherAffinity Affinity = EAetherAffinity::Fire;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner", meta = (ClampMin = "1"))
	int32 MaxAlive = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	float SpawnRadius = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner", meta = (ClampMin = "1.0"))
	float RespawnInterval = 30.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner", meta = (ClampMin = "1"))
	int32 MinLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner", meta = (ClampMin = "1"))
	int32 MaxLevel = 3;

protected:
	virtual void BeginPlay() override;

private:
	bool SpawnOne();
	void Refill();

	TArray<TWeakObjectPtr<AAetherkinBase>> Alive;
	FTimerHandle RefillTimer;
};
