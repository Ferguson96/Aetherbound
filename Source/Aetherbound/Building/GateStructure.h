#pragma once

#include "CoreMinimal.h"
#include "Building/BuildableStructure.h"
#include "Interfaces/InteractableInterface.h"
#include "GateStructure.generated.h"

/** A wall piece that slides into the ground to let you through. */
UCLASS()
class AETHERBOUND_API AGateStructure : public ABuildableStructure, public IInteractableInterface
{
	GENERATED_BODY()

public:
	virtual FText GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const override;
	virtual void Interact_Implementation(AAetherboundCharacter* Player) override;

private:
	bool bOpen = false;
};
