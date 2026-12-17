#include "Creatures/AetherkinBase.h"

AAetherkinBase::AAetherkinBase()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AAetherkinBase::BeginPlay()
{
	Super::BeginPlay();
	Stats.CurrentHealth = Stats.MaxHealth;
}

EAetherAffinity AAetherkinBase::GetAffinity_Implementation() const
{
	return Affinity;
}

EAetherkinState AAetherkinBase::GetState_Implementation() const
{
	return CurrentState;
}

void AAetherkinBase::SetState_Implementation(EAetherkinState NewState)
{
	CurrentState = NewState;
}

float AAetherkinBase::GetCaptureResistance_Implementation() const
{
	return Stats.CaptureResistance;
}

bool AAetherkinBase::TryCapture_Implementation(AActor* Capturer, float CapturePower)
{
	if (CurrentState != EAetherkinState::Weakened)
	{
		return false;
	}

	const float Chance = FMath::Clamp(CapturePower / (Stats.CaptureResistance + CapturePower), 0.05f, 0.95f);
	const bool bSuccess = FMath::FRand() <= Chance;

	if (bSuccess)
	{
		SetState(EAetherkinState::Captured);
	}

	return bSuccess;
}