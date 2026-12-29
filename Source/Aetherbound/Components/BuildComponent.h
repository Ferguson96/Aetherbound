#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/AetherboundDataTypes.h"
#include "BuildComponent.generated.h"

class ABuildableStructure;
class UStaticMeshComponent;

/** Build mode: shows a green/red ghost of the chosen structure, checks the spot, pays the cost and places it. */
UCLASS(ClassGroup=(Aetherbound), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API UBuildComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBuildComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Building")
	bool BeginPlacing(FName BuildableID);

	UFUNCTION(BlueprintCallable, Category = "Building")
	void StopPlacing();

	UFUNCTION(BlueprintPure, Category = "Building")
	bool IsPlacing() const { return !PlacingID.IsNone(); }

	UFUNCTION(BlueprintCallable, Category = "Building")
	void RotateGhost();

	/** Places the structure and stays in build mode while the player can afford another. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	bool ConfirmPlacement();

	/** Removes the structure the camera points at and refunds half its cost. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	bool DemolishAimed();

	/** Fully repairs the structure the camera points at. Costs up to half its price, depending on the damage. */
	UFUNCTION(BlueprintCallable, Category = "Building")
	bool RepairAimed();

	/** Empty if the player can afford and is skilled enough for it, otherwise the reason. */
	UFUNCTION(BlueprintPure, Category = "Building")
	FString GetBlockReason(FName BuildableID) const;

	static ABuildableStructure* SpawnStructure(UWorld* World, FName BuildableID, const FTransform& Transform);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building")
	float BuildRange = 1000.f;

	/** Half of a 400 cm floor, so walls line up with floor edges. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Building", meta = (ClampMin = "1.0"))
	float GridSize = 200.f;

private:
	ABuildableStructure* GetAimedStructure() const;
	bool TraceView(FHitResult& OutHit) const;
	bool IsPlacementValid(const FBuildableRow& Definition, const FHitResult& Hit) const;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> GhostMesh;

	FName PlacingID;
	FVector GhostLocation = FVector::ZeroVector;
	float GhostYaw = 0.f;
	bool bGhostValid = false;
};
