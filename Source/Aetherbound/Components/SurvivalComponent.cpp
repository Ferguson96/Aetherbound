#include "Components/SurvivalComponent.h"

USurvivalComponent::USurvivalComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void USurvivalComponent::BeginPlay()
{
	Super::BeginPlay();
	CurrentHunger = MaxHunger;
	CurrentThirst = MaxThirst;
	CurrentStamina = MaxStamina;
}

void USurvivalComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	CurrentHunger = FMath::Clamp(CurrentHunger - HungerDrainRate * DeltaTime, 0.f, MaxHunger);
	CurrentThirst = FMath::Clamp(CurrentThirst - ThirstDrainRate * DeltaTime, 0.f, MaxThirst);

	if (bIsSprinting)
	{
		CurrentStamina = FMath::Clamp(CurrentStamina - StaminaDrainRate * DeltaTime, 0.f, MaxStamina);
	}
	else
	{
		CurrentStamina = FMath::Clamp(CurrentStamina + StaminaRegenRate * DeltaTime, 0.f, MaxStamina);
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
	CurrentStamina = FMath::Clamp(CurrentStamina + Amount, 0.f, MaxStamina);
}

bool USurvivalComponent::HasEnoughStamina(float Required) const
{
	return CurrentStamina >= Required;
}