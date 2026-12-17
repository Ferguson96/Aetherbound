#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SurvivalComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API USurvivalComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USurvivalComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable)
	void AddHunger(float Amount);

	UFUNCTION(BlueprintCallable)
	void AddThirst(float Amount);

	UFUNCTION(BlueprintCallable)
	void AddStamina(float Amount);

	UFUNCTION(BlueprintCallable)
	bool HasEnoughStamina(float Required) const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival")
	float MaxHunger = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival")
	float MaxThirst = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival")
	float MaxStamina = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival")
	float CurrentHunger = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival")
	float CurrentThirst = 100.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Survival")
	float CurrentStamina = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float HungerDrainRate = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float ThirstDrainRate = 0.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float StaminaRegenRate = 8.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Survival|Rates")
	float StaminaDrainRate = 12.f;

protected:
	virtual void BeginPlay() override;

private:
	bool bIsSprinting = false;
};