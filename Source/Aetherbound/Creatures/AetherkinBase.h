#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interfaces/AetherkinInterface.h"
#include "AetherkinTypes.h"
#include "AetherkinBase.generated.h"

UCLASS()
class AETHERBOUND_API AAetherkinBase : public ACharacter, public IAetherkinInterface
{
	GENERATED_BODY()

public:
	AAetherkinBase();

	virtual EAetherAffinity GetAffinity_Implementation() const override;
	virtual EAetherkinState GetState_Implementation() const override;
	virtual void SetState_Implementation(EAetherkinState NewState) override;
	virtual float GetCaptureResistance_Implementation() const override;
	virtual bool TryCapture_Implementation(AActor* Capturer, float CapturePower) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin")
	EAetherAffinity Affinity = EAetherAffinity::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin")
	EAetherkinState CurrentState = EAetherkinState::Wild;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin")
	FAetherkinStats Stats;

protected:
	virtual void BeginPlay() override;
};