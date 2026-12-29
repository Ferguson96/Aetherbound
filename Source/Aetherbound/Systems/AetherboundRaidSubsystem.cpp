#include "Systems/AetherboundRaidSubsystem.h"
#include "AetherboundCharacter.h"
#include "Building/BuildableStructure.h"
#include "Components/SkillComponent.h"
#include "Components/SurvivalComponent.h"
#include "Creatures/AetherkinBase.h"
#include "Data/AetherboundSettings.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "World/AetherkinSpawner.h"

static constexpr float RaidWarningSeconds = 30.f;
static constexpr float RaidMaxSeconds = 300.f;
static constexpr float RaidSpawnDistance = 2500.f;

bool UAetherboundRaidSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UAetherboundRaidSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	ResetCountdown();
	InWorld.GetTimerManager().SetTimer(UpdateTimer, this, &UAetherboundRaidSubsystem::UpdateRaids, 1.f, true);
}

void UAetherboundRaidSubsystem::ResetCountdown()
{
	SecondsUntilRaid = FMath::Max(GetDefault<UAetherboundSettings>()->RaidIntervalMinutes, 1.f) * 60.f;
	bWarned = false;
}

int32 UAetherboundRaidSubsystem::MeasureBase(FVector& OutCenter) const
{
	int32 Count = 0;
	FVector Sum = FVector::ZeroVector;
	for (TActorIterator<ABuildableStructure> It(GetWorld()); It; ++It)
	{
		Sum += It->GetActorLocation();
		++Count;
	}
	OutCenter = Count > 0 ? Sum / Count : FVector::ZeroVector;
	return Count;
}

void UAetherboundRaidSubsystem::UpdateRaids()
{
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player)
	{
		return;
	}

	if (bRaidActive)
	{
		RaidSeconds += 1.f;
		// Captured raiders are destroyed, so they count as dealt with. Weakened ones are out of the fight.
		Raiders.RemoveAll([](const TWeakObjectPtr<AAetherkinBase>& Raider)
		{
			return !Raider.IsValid() || Raider->IsDefeated() || Raider->CurrentState != EAetherkinState::Wild;
		});
		if (Raiders.Num() == 0 || RaidSeconds >= RaidMaxSeconds)
		{
			FinishRaid();
		}
		return;
	}

	const UAetherboundSettings* Settings = GetDefault<UAetherboundSettings>();
	FVector Center;
	if (!Settings->bEnableRaids || Player->SurvivalComp->IsDead() || MeasureBase(Center) < Settings->MinStructuresForRaid)
	{
		return; // The countdown only runs while there is a base worth attacking.
	}

	SecondsUntilRaid -= 1.f;
	if (!bWarned && SecondsUntilRaid <= RaidWarningSeconds)
	{
		bWarned = true;
		Player->ShowMessage(TEXT("The aether is stirring. Something is coming for your base..."), FLinearColor(1.f, 0.4f, 0.1f));
	}
	if (SecondsUntilRaid <= 0.f)
	{
		StartRaid();
	}
}

bool UAetherboundRaidSubsystem::StartRaid()
{
	FVector Center;
	const int32 Structures = MeasureBase(Center);
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (bRaidActive || Structures == 0 || !Player)
	{
		return false;
	}

	const EAetherAffinity Affinities[] = { EAetherAffinity::Fire, EAetherAffinity::Water, EAetherAffinity::Earth,
		EAetherAffinity::Air, EAetherAffinity::Shadow, EAetherAffinity::Light };
	const EAetherAffinity RaidAffinity = Affinities[FMath::RandRange(0, UE_ARRAY_COUNT(Affinities) - 1)];
	const int32 RaiderCount = FMath::Min(2 + Structures / 8, 8);
	const int32 RaiderLevel = FMath::Clamp(1 + Structures / 10 + Player->SkillComp->GetLevel(ESkillType::Combat) / 5, 1, 30);

	// They all come from one side.
	const float RaidAngle = FMath::FRandRange(0.f, 360.f);
	for (int32 i = 0; i < RaiderCount; ++i)
	{
		const FVector Spot = Center + FRotator(0.f, RaidAngle + i * 6.f, 0.f).Vector() * RaidSpawnDistance;
		if (AAetherkinBase* Raider = AAetherkinSpawner::SpawnWild(GetWorld(), nullptr, RaidAffinity, RaiderLevel, Spot))
		{
			Raider->bFrenzied = true;
			Raiders.Add(Raider);
		}
	}
	if (Raiders.Num() == 0)
	{
		return false;
	}

	bRaidActive = true;
	RaidSeconds = 0.f;
	Player->ShowMessage(FString::Printf(TEXT("%d frenzied %s Aetherkin are attacking your base!"), Raiders.Num(), *AetherAffinity::ToString(RaidAffinity)), FLinearColor::Red);
	return true;
}

void UAetherboundRaidSubsystem::FinishRaid()
{
	const bool bBeaten = Raiders.Num() == 0;
	CancelRaid();

	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player)
	{
		return;
	}
	FVector Center;
	if (bBeaten && MeasureBase(Center) > 0)
	{
		Player->ShowMessage(TEXT("Your base is safe. The raid is over."), FLinearColor::Green);
		Player->GiveGatheredItem(TEXT("AetherShard"), 3);
		Player->SkillComp->AddXP(ESkillType::Combat, 50.f);
	}
	else
	{
		Player->ShowMessage(TEXT("The raid has passed."), FLinearColor::Yellow);
	}
}

void UAetherboundRaidSubsystem::CancelRaid()
{
	for (const TWeakObjectPtr<AAetherkinBase>& Raider : Raiders)
	{
		if (Raider.IsValid())
		{
			Raider->Destroy();
		}
	}
	Raiders.Reset();
	bRaidActive = false;
	ResetCountdown();
}
