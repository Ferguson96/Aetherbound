#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/AetherboundDataTypes.h"
#include "Save/AetherboundSaveGame.h"
#include "BuildableStructure.generated.h"

class UResonanceComponent;
class UStaticMeshComponent;

/**
 * Anything the player builds. Every structure resonates: nearby Earth Aetherkin repair it and reduce the damage it takes.
 * Subclasses (stations, farm plots) add their own resonance bonuses.
 */
UCLASS()
class AETHERBOUND_API ABuildableStructure : public AActor
{
	GENERATED_BODY()

public:
	ABuildableStructure();

	/** Must be called before BeginPlay (deferred spawn). */
	void InitStructure(FName InBuildableID) { BuildableID = InBuildableID; }

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	/** Return false with a reason to stop the player demolishing this. */
	virtual bool CanDemolish(FString& OutReason) const { return true; }

	void RepairFully() { CurrentHealth = MaxHealth; }

	virtual void WriteSave(FSavedStructure& Data) const;
	virtual void ReadSave(const FSavedStructure& Data);

	UFUNCTION(BlueprintPure, Category = "Structure")
	FString GetStructureName() const;

	/** Row name in the buildables data. Set this when placing a structure in the editor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Structure")
	FName BuildableID;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Structure")
	float MaxHealth = 200.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Structure")
	float CurrentHealth = 200.f;

	/** Health repaired per second per point of Earth resonance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Structure")
	float EarthRepairRate = 2.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> StructureMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UResonanceComponent> ResonanceComp;

protected:
	virtual void BeginPlay() override;

	const FBuildableRow* GetDefinition() const;

	/** Where the mesh sits normally, relative to the actor. */
	FVector ClosedMeshLocation = FVector::ZeroVector;

	EAetherAffinity FavouredAffinity = EAetherAffinity::None;

private:
	void PassiveRepair();

	UFUNCTION()
	void HandleResonanceActivated(EAetherAffinity Affinity);

	FTimerHandle RepairTimer;
};
