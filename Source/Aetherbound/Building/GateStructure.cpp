#include "Building/GateStructure.h"
#include "Components/StaticMeshComponent.h"

FText AGateStructure::GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const
{
	return FText::FromString(bOpen ? TEXT("Close Gate") : TEXT("Open Gate"));
}

void AGateStructure::Interact_Implementation(AAetherboundCharacter* Player)
{
	const FBuildableRow* Definition = GetDefinition();
	if (!Definition)
	{
		return;
	}

	bOpen = !bOpen;
	// Leave the top 5 cm showing so it can still be found and aimed at.
	const double Offset = bOpen ? 5.0 - Definition->Size.Z : 0.0;
	StructureMesh->SetRelativeLocation(ClosedMeshLocation + FVector(0.0, 0.0, Offset));
}
