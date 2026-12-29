#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InteractionComponent.generated.h"

/** Finds the best nearby interactable and uses it on request. */
UCLASS(ClassGroup=(Aetherbound), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void TryInteract();

	/** Prompt for the current target, empty if there is none. */
	UFUNCTION(BlueprintPure, Category = "Interaction")
	FText GetPrompt() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	float InteractRadius = 250.f;

protected:
	virtual void BeginPlay() override;

private:
	void UpdateFocus();

	TWeakObjectPtr<AActor> FocusedActor;
	FTimerHandle FocusTimer;
};
