#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CaptureDevice.generated.h"

class UStaticMeshComponent;

/**
 * World actor version of a capture device: adds CapturePowerBonus on top of the user's base power.
 * Will become an equippable inventory item in the item-system milestone.
 */
UCLASS()
class AETHERBOUND_API ACaptureDevice : public AActor
{
	GENERATED_BODY()

public:
	ACaptureDevice();

	/** Returns true on a successful capture. User must be an AAetherboundCharacter. */
	UFUNCTION(BlueprintCallable, Category = "Capture")
	bool UseDevice(AActor* User);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float CapturePowerBonus = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float Range = 700.f;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeshComp;
};
