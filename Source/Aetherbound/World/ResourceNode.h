#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/AetherboundDataTypes.h"
#include "Interfaces/InteractableInterface.h"
#include "ResourceNode.generated.h"

class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EResourceNodeType : uint8
{
	Tree,
	Rock,
	CopperVein,
	BerryBush,
	FiberPlant,
	WaterSource,
	/** Use the values set on the actor. */
	Custom
};

/** A tree, rock, bush... Gather with the Interact key. Runs out after MaxCharges and grows back. */
UCLASS()
class AETHERBOUND_API AResourceNode : public AActor, public IInteractableInterface
{
	GENERATED_BODY()

public:
	AResourceNode();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual FText GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const override;
	virtual void Interact_Implementation(AAetherboundCharacter* Player) override;

	/** Presets fill in everything below; pick Custom to set it by hand. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Resource")
	EResourceNodeType NodeType = EResourceNodeType::Tree;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	FItemAmount Yield;

	/** Optional extra drop. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	FItemAmount BonusYield = FItemAmount(FName(), 1);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BonusChance = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	ESkillType Skill = ESkillType::Foraging;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	int32 RequiredLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	float XPPerGather = 8.f;

	/** 0 = never runs out. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	int32 MaxCharges = 5;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	float RespawnTime = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	float StaminaCost = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	float GatherCooldown = 0.6f;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> NodeMesh;

private:
	void ApplyPreset();
	void Respawn();

	int32 ChargesLeft = 0;
	float LastGatherTime = -1000.f;
	bool bDepleted = false;
	FTimerHandle RespawnTimer;
};
