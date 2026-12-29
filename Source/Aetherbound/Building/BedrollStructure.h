#pragma once

#include "CoreMinimal.h"
#include "Building/BuildableStructure.h"
#include "Interfaces/InteractableInterface.h"
#include "BedrollStructure.generated.h"

/** Interact to make this the place you return to after falling. */
UCLASS()
class AETHERBOUND_API ABedrollStructure : public ABuildableStructure, public IInteractableInterface
{
	GENERATED_BODY()

public:
	virtual FText GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const override;
	virtual void Interact_Implementation(AAetherboundCharacter* Player) override;
};
