#include "Components/SurvivalComponent.h"
#include "GameFramework/Actor.h"

USurvivalComponent::USurvivalComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void USurvivalComponent::BeginPlay()
{
	Super::BeginPlay();
	RestoreAll();
}

void USurvivalComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (bIsDead)
	{
		return;
	}

	CurrentHunger = FMath::Clamp(CurrentHunger - HungerDrainRate * DeltaTime, 0.f, MaxHunger);
	CurrentThirst = FMath::Clamp(CurrentThirst - ThirstDrainRate * DeltaTime, 0.f, MaxThirst);

	if (bIsSprinting && IsOwnerMoving())
	{
		AddStamina(-StaminaDrainRate * DeltaTime);
	}
	else if (!bIsSprinting)
	{
		AddStamina(StaminaRegenRate * DeltaTime);
	}

	float SurvivalDamage = 0.f;
	if (CurrentHunger <= 0.f)
	{
		SurvivalDamage += StarvationDamageRate * DeltaTime;
	}
	if (CurrentThirst <= 0.f)
	{
		SurvivalDamage += DehydrationDamageRate * DeltaTime;
	}
	if (SurvivalDamage > 0.f)
	{
		AddHealth(-SurvivalDamage);
	}
}

void USurvivalComponent::AddHealth(float Amount)
{
	if (bIsDead)
	{
		return;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.f, MaxHealth);
	if (CurrentHealth <= 0.f)
	{
		bIsDead = true;
		bIsSprinting = false;
		OnHealthDepleted.Broadcast();
	}
}

void USurvivalComponent::AddHunger(float Amount)
{
	CurrentHunger = FMath::Clamp(CurrentHunger + Amount, 0.f, MaxHunger);
}

void USurvivalComponent::AddThirst(float Amount)
{
	CurrentThirst = FMath::Clamp(CurrentThirst + Amount, 0.f, MaxThirst);
}

void USurvivalComponent::AddStamina(float Amount)
{
	const bool bHadStamina = CurrentStamina > 0.f;
	CurrentStamina = FMath::Clamp(CurrentStamina + Amount, 0.f, MaxStamina);
	if (bHadStamina && CurrentStamina <= 0.f)
	{
		OnStaminaDepleted.Broadcast();
	}
}

void USurvivalComponent::RestoreAll()
{
	bIsDead = false;
	CurrentHealth = MaxHealth;
	CurrentHunger = MaxHunger;
	CurrentThirst = MaxThirst;
	CurrentStamina = MaxStamina;
}

void USurvivalComponent::RestoreValues(float Health, float Hunger, float Thirst, float Stamina)
{
	bIsDead = false;
	CurrentHealth = FMath::Clamp(Health, 1.f, MaxHealth);
	CurrentHunger = FMath::Clamp(Hunger, 0.f, MaxHunger);
	CurrentThirst = FMath::Clamp(Thirst, 0.f, MaxThirst);
	CurrentStamina = FMath::Clamp(Stamina, 0.f, MaxStamina);
}

bool USurvivalComponent::HasEnoughStamina(float Required) const
{
	return CurrentStamina >= Required;
}

void USurvivalComponent::SetSprinting(bool bNewSprinting)
{
	bIsSprinting = bNewSprinting && !bIsDead;
}

bool USurvivalComponent::IsOwnerMoving() const
{
	const AActor* MyOwner = GetOwner();
	return MyOwner && MyOwner->GetVelocity().SizeSquared2D() > 1.f;
}
