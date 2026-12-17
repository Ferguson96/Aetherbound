#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "AetherkinTypes.h"
#include "AetherkinInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UAetherkinInterface : public UInterface
{
	GENERATED_BODY()
};

class AETHERBOUND_API IAetherkinInterface
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Aetherkin")
	EAetherAffinity GetAffinity() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Aetherkin")
	EAetherkinState GetState() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Aetherkin")
	void SetState(EAetherkinState NewState);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Aetherkin")
	float GetCaptureResistance() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Aetherkin")
	bool TryCapture(AActor* Capturer, float CapturePower);
};