#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CaptureDevice.generated.h"

UCLASS()
class AETHERBOUND_API ACaptureDevice : public AActor
{
	GENERATED_BODY()

public:
	ACaptureDevice();

	UFUNCTION(BlueprintCallable)
	void UseDevice(AActor* User);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float CapturePowerBonus = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Capture")
	float Range = 700.f;

protected:
	UPROPERTY(VisibleAnywhere)
	UStaticMeshComponent* MeshComp;
};