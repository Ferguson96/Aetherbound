#include "Creatures/AetherkinBase.h"
#include "Aetherbound.h"
#include "AI/AetherkinAIController.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/CharacterMovementComponent.h"

AAetherkinBase::AAetherkinBase()
{
	PrimaryActorTick.bCanEverTick = false;

	AIControllerClass = AAetherkinAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->bOrientRotationToMovement = true;
		Move->RotationRate = FRotator(0.f, 360.f, 0.f);
		Move->MaxWalkSpeed = 300.f;
	}
}

void AAetherkinBase::BeginPlay()
{
	Super::BeginPlay();

	BaseWalkSpeed = GetCharacterMovement() ? GetCharacterMovement()->MaxWalkSpeed : 300.f;
	Stats.CurrentHealth = Stats.MaxHealth;
	ApplyMovementForState();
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
	if (CurrentState == NewState)
	{
		return;
	}

	const EAetherkinState OldState = CurrentState;
	CurrentState = NewState;
	ApplyMovementForState();

	UE_LOG(LogAetherbound, Verbose, TEXT("%s state %s -> %s"), *GetName(),
		*UEnum::GetValueAsString(OldState), *UEnum::GetValueAsString(NewState));

	OnStateChanged.Broadcast(OldState, NewState);
}

float AAetherkinBase::GetCaptureResistance_Implementation() const
{
	return Stats.CaptureResistance;
}

bool AAetherkinBase::TryCapture_Implementation(AActor* Capturer, float CapturePower)
{
	if (!IsCapturable())
	{
		return false;
	}

	const float Chance = FMath::Clamp(CapturePower / (Stats.CaptureResistance + CapturePower), 0.05f, 0.95f);
	const bool bSuccess = FMath::FRand() <= Chance;

	UE_LOG(LogAetherbound, Log, TEXT("Capture attempt on %s: chance %.0f%% -> %s"),
		*GetName(), Chance * 100.f, bSuccess ? TEXT("SUCCESS") : TEXT("failed"));

	if (bSuccess)
	{
		IAetherkinInterface::Execute_SetState(this, EAetherkinState::Captured);
	}

	return bSuccess;
}

float AAetherkinBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	// Only creatures roaming the world can be hurt for now (bonded/active combat comes later).
	if (bDefeated || !IsInWild())
	{
		return 0.f;
	}

	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage <= 0.f)
	{
		return 0.f;
	}

	SetHealth(Stats.CurrentHealth - ActualDamage);

	if (Stats.CurrentHealth <= 0.f)
	{
		HandleDefeated(DamageCauser);
	}
	else if (CurrentState == EAetherkinState::Wild && GetHealthPercent() <= WeakenedHealthThreshold)
	{
		IAetherkinInterface::Execute_SetState(this, EAetherkinState::Weakened);
	}

	return ActualDamage;
}

void AAetherkinBase::ForceWeaken()
{
	if (bDefeated || CurrentState != EAetherkinState::Wild)
	{
		return;
	}

	SetHealth(FMath::Min(Stats.CurrentHealth, Stats.MaxHealth * WeakenedHealthThreshold));
	IAetherkinInterface::Execute_SetState(this, EAetherkinState::Weakened);
}

float AAetherkinBase::GetHealthPercent() const
{
	return Stats.MaxHealth > 0.f ? Stats.CurrentHealth / Stats.MaxHealth : 0.f;
}

bool AAetherkinBase::IsInWild() const
{
	return CurrentState == EAetherkinState::Wild || CurrentState == EAetherkinState::Weakened;
}

void AAetherkinBase::SetHealth(float NewHealth)
{
	Stats.CurrentHealth = FMath::Clamp(NewHealth, 0.f, Stats.MaxHealth);
	OnHealthChanged.Broadcast(Stats.CurrentHealth, Stats.MaxHealth);
}

void AAetherkinBase::HandleDefeated(AActor* DefeatedBy)
{
	bDefeated = true;

	if (UCharacterMovementComponent* Move = GetCharacterMovement())
	{
		Move->StopMovementImmediately();
		Move->DisableMovement();
	}

	UE_LOG(LogAetherbound, Log, TEXT("%s was defeated by %s"), *GetName(), *GetNameSafe(DefeatedBy));
	OnDefeated.Broadcast(DefeatedBy);

	DetachFromControllerPendingDestroy();
	SetLifeSpan(FMath::Max(DefeatedLifeSpan, 0.01f));
}

void AAetherkinBase::ApplyMovementForState()
{
	UCharacterMovementComponent* Move = GetCharacterMovement();
	if (!Move || BaseWalkSpeed <= 0.f)
	{
		return;
	}

	switch (CurrentState)
	{
	case EAetherkinState::Weakened:
		Move->MaxWalkSpeed = BaseWalkSpeed * WeakenedSpeedMultiplier;
		break;
	case EAetherkinState::Captured:
	case EAetherkinState::Bonded:
		Move->StopMovementImmediately();
		Move->MaxWalkSpeed = BaseWalkSpeed;
		break;
	default:
		Move->MaxWalkSpeed = BaseWalkSpeed;
		break;
	}
}
