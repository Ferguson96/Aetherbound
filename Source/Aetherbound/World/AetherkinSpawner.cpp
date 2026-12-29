#include "World/AetherkinSpawner.h"
#include "Components/SceneComponent.h"
#include "Creatures/AetherkinBase.h"
#include "Engine/World.h"
#include "TimerManager.h"

AAetherkinSpawner::AAetherkinSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AAetherkinSpawner::BeginPlay()
{
	Super::BeginPlay();
	for (int32 i = 0; i < MaxAlive; ++i)
	{
		SpawnOne();
	}
	GetWorldTimerManager().SetTimer(RefillTimer, this, &AAetherkinSpawner::Refill, FMath::Max(RespawnInterval, 1.f), true);
}

void AAetherkinSpawner::Refill()
{
	// Captured ones are destroyed when stored, so they drop out here as well.
	Alive.RemoveAll([](const TWeakObjectPtr<AAetherkinBase>& Entry) { return !Entry.IsValid() || Entry->IsDefeated(); });
	if (Alive.Num() < MaxAlive)
	{
		SpawnOne();
	}
}

bool AAetherkinSpawner::SpawnOne()
{
	const FVector Offset = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector() * FMath::FRandRange(0.f, SpawnRadius);
	AAetherkinBase* Spawned = SpawnWild(GetWorld(), Species, Affinity, FMath::RandRange(MinLevel, FMath::Max(MinLevel, MaxLevel)), GetActorLocation() + Offset);
	if (Spawned)
	{
		Alive.Add(Spawned);
	}
	return Spawned != nullptr;
}

AAetherkinBase* AAetherkinSpawner::SpawnWild(UWorld* World, TSubclassOf<AAetherkinBase> SpeciesClass, EAetherAffinity SpawnAffinity, int32 SpawnLevel, const FVector& Location)
{
	if (!World)
	{
		return nullptr;
	}

	FVector SpawnLocation = Location;
	FHitResult Ground;
	if (World->LineTraceSingleByChannel(Ground, Location + FVector(0.f, 0.f, 500.f), Location - FVector(0.f, 0.f, 3000.f), ECC_WorldStatic))
	{
		SpawnLocation = Ground.ImpactPoint + FVector(0.f, 0.f, 60.f);
	}

	UClass* ClassToSpawn = SpeciesClass ? SpeciesClass.Get() : AAetherkinBase::StaticClass();
	const FTransform SpawnTransform(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), SpawnLocation);
	AAetherkinBase* Spawned = World->SpawnActorDeferred<AAetherkinBase>(ClassToSpawn, SpawnTransform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Spawned)
	{
		Spawned->Affinity = SpawnAffinity;
		Spawned->InitWildLevel(SpawnLevel);
		Spawned->FinishSpawning(SpawnTransform);
	}
	return Spawned;
}
