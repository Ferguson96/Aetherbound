#include "Items/CaptureDevice.h"
#include "Interfaces/AetherkinInterface.h"
#include "Kismet/KismetSystemLibrary.h"

ACaptureDevice::ACaptureDevice()
{
	PrimaryActorTick.bCanEverTick = false;

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	RootComponent = MeshComp;
}

void ACaptureDevice::UseDevice(AActor* User)
{
	if (!User) return;

	FVector Start = User->GetActorLocation() + FVector(0, 0, 50.f);
	FVector End = Start + (User->GetActorForwardVector() * Range);

	TArray<AActor*> Ignored;
	Ignored.Add(User);
	Ignored.Add(this);

	FHitResult Hit;
	bool bHit = UKismetSystemLibrary::SphereTraceSingle(
		this,
		Start,
		End,
		90.f,
		UEngineTypes::ConvertToTraceType(ECC_Pawn),
		false,
		Ignored,
		EDrawDebugTrace::None,
		Hit,
		true
	);

	if (bHit && Hit.GetActor() && Hit.GetActor()->GetClass()->ImplementsInterface(UAetherkinInterface::StaticClass()))
	{
		IAetherkinInterface::Execute_TryCapture(Hit.GetActor(), User, CapturePowerBonus);
	}
}