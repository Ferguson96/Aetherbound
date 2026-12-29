#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AetherkinTypes.h"
#include "PartyComponent.generated.h"

class AAetherkinBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPartyChanged);

/**
 * The player's bonded Aetherkin (max 6), stored as data.
 * Any of them can be summoned into the world as Active companions; resting ones slowly heal.
 */
UCLASS(ClassGroup=(Aetherbound), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API UPartyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPartyComponent();

	/** Stores a captured Aetherkin and removes its world actor. Fails if the party is full. */
	UFUNCTION(BlueprintCallable, Category = "Party")
	bool AddAetherkin(AAetherkinBase* Aetherkin);

	/** Permanently releases a party member. */
	UFUNCTION(BlueprintCallable, Category = "Party")
	bool ReleaseAetherkin(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Party")
	bool SummonAetherkin(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Party")
	bool RecallAetherkin(int32 Index);

	/** Summon if resting, recall if summoned. */
	UFUNCTION(BlueprintCallable, Category = "Party")
	bool ToggleSummon(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Party")
	void RecallAll();

	/** The world actor for a party member, or null if it's resting. */
	UFUNCTION(BlueprintPure, Category = "Party")
	AAetherkinBase* GetSummonedActor(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "Party")
	int32 CountSummoned(EAetherAffinity Affinity) const;

	UFUNCTION(BlueprintPure, Category = "Party")
	int32 GetPartySize() const { return Party.Num(); }

	UFUNCTION(BlueprintPure, Category = "Party")
	bool IsFull() const { return Party.Num() >= MaxPartySize; }

	/** Shares combat experience with every summoned companion. */
	void GrantGrowthXP(float Amount);

	/** Orders every following companion to attack Target. */
	void CommandAttack(AActor* Target);

	/** Copies live health and bond from summoned actors into the stored data. */
	void SyncFromWorld();
	void RestoreParty(const TArray<FStoredAetherkin>& SavedParty);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party", meta = (ClampMin = "1"))
	int32 MaxPartySize = 6;

	/** Fraction of max health a resting Aetherkin regains per second. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party")
	float RestingHealRate = 0.02f;

	/** An Aetherkin needs at least this health fraction to be summoned. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party")
	float MinHealthToSummon = 0.25f;

	/** Bond XP per second while summoned (100 per bond level). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party")
	float BondXPPerSecond = 0.5f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Party")
	TArray<FStoredAetherkin> Party;

	UPROPERTY(BlueprintAssignable, Category = "Party|Events")
	FOnPartyChanged OnPartyChanged;

protected:
	virtual void BeginPlay() override;

private:
	void UpdateParty();
	void SyncMember(FStoredAetherkin& Member) const;

	UPROPERTY(Transient)
	TMap<FGuid, TObjectPtr<AAetherkinBase>> SummonedActors;

	FTimerHandle UpdateTimer;
};
