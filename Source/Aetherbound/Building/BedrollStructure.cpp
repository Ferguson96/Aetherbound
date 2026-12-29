#include "Building/BedrollStructure.h"
#include "AetherboundCharacter.h"

FText ABedrollStructure::GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const
{
	return FText::FromString(TEXT("Set respawn point"));
}

void ABedrollStructure::Interact_Implementation(AAetherboundCharacter* Player)
{
	if (Player)
	{
		// Standing height above the bedroll.
		Player->SetRespawnPoint(FTransform(GetActorRotation(), GetActorLocation() + FVector(0.f, 0.f, 120.f)));
		Player->ShowMessage(TEXT("You will return here if you fall."), FLinearColor::Green);
	}
}
