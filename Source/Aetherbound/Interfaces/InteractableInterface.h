#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InteractableInterface.generated.h"

class AAetherboundCharacter;

UINTERFACE(MinimalAPI, Blueprintable)
class UInteractableInterface : public UInterface
{
	GENERATED_BODY()
};

/** Anything the player can use with the Interact key. Call through IInteractableInterface::Execute_*. */
class AETHERBOUND_API IInteractableInterface
{
	GENERATED_BODY()

public:
	/** Text shown on the HUD. Return empty to be ignored. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	FText GetInteractionPrompt(AAetherboundCharacter* Player) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	void Interact(AAetherboundCharacter* Player);
};
