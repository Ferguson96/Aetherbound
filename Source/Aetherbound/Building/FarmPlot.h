#pragma once

#include "CoreMinimal.h"
#include "Building/BuildableStructure.h"
#include "Interfaces/InteractableInterface.h"
#include "FarmPlot.generated.h"

/** Plant berry seeds and harvest them later. Water resonance speeds growth and raises yield; Growth (Water + Earth) doubles the harvest. */
UCLASS()
class AETHERBOUND_API AFarmPlot : public ABuildableStructure, public IInteractableInterface
{
	GENERATED_BODY()

public:
	AFarmPlot();

	virtual FText GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const override;
	virtual void Interact_Implementation(AAetherboundCharacter* Player) override;

	virtual void WriteSave(FSavedStructure& Data) const override;
	virtual void ReadSave(const FSavedStructure& Data) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Farming")
	FName SeedItem = TEXT("BerrySeed");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Farming")
	FName CropItem = TEXT("Berry");

	/** Seconds to grow without resonance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Farming", meta = (ClampMin = "1.0"))
	float GrowTime = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Farming")
	int32 BaseYield = 6;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Farming")
	float HarvestXP = 30.f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CropMesh;

private:
	bool IsReady() const { return bPlanted && Growth >= GrowTime; }
	int32 GetYield() const;
	void Grow();
	void UpdateCropVisual();

	bool bPlanted = false;
	float Growth = 0.f;
	FTimerHandle GrowTimer;
};
