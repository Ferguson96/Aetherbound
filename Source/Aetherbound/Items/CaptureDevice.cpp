#include "Items/CaptureDevice.h"
#include "Aetherbound.h"
#include "AetherboundCharacter.h"
#include "Components/StaticMeshComponent.h"

ACaptureDevice::ACaptureDevice()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	RootComponent = MeshComp;
}

bool ACaptureDevice::UseDevice(AActor* User)
{
	AAetherboundCharacter* Character = Cast<AAetherboundCharacter>(User);
	if (!Character)
	{
		UE_LOG(LogAetherbound, Warning, TEXT("CaptureDevice used by %s, which isn't an AetherboundCharacter."), *GetNameSafe(User));
		return false;
	}

	// Same capture path as the bare-handed capture, so party/stamina/LOS rules stay in one place.
	return Character->TryCaptureInFront(Character->BaseCapturePower + CapturePowerBonus, Range);
}
