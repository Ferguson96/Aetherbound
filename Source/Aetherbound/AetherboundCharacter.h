#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Components/SurvivalComponent.h"
#include "AetherboundCharacter.generated.h"

UCLASS()
class AETHERBOUND_API AAetherboundCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AAetherboundCharacter();

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "Aetherkin")
	void AttemptCapture();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USurvivalComponent* SurvivalComp;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float BaseCapturePower = 35.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float CaptureRange = 600.f;

protected:
	virtual void BeginPlay() override;

	void MoveForward(float Value);
	void MoveRight(float Value);
	void StartSprint();
	void StopSprint();

private:
	bool bIsSprinting = false;
};
#include "Components/InventoryComponent.h"
#include "Components/PartyComponent.h"

// Inside class:
UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
UInventoryComponent* InventoryComp;

UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
UPartyComponent* PartyComp;