#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "AetherkinTypes.h"
#include "AetherkinAIController.generated.h"

class AAetherkinBase;

/**
 * Aetherkin behaviour, re-evaluated every ThinkInterval:
 *  - Wild: wander around home; when hurt fight back or run, depending on temperament; give up beyond LeashDistance.
 *  - Frenzied (raids): go for the player or companions when close, otherwise the nearest structure.
 *  - Weakened: stop.
 *  - Active (summoned): attack the commanded target, otherwise follow the owner, or guard a spot if told to stay. Attack raiders on sight.
 * Uses the nav mesh when there is one and falls back to walking straight at the goal.
 */
UCLASS()
class AETHERBOUND_API AAetherkinAIController : public AAIController
{
	GENERATED_BODY()

public:
	AAetherkinAIController();

	/** Start fighting Target. Ignored unless the Aetherkin is Wild or Active. */
	UFUNCTION(BlueprintCallable, Category = "Aetherkin|AI")
	void SetCombatTarget(AActor* NewTarget);

	void SetHomeLocation(const FVector& NewHome) { HomeLocation = NewHome; }

	/** Companions attack frenzied raiders that come this close, even while staying. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI")
	float DefendRadius = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI", meta = (ClampMin = "0.0"))
	float PatrolRadius = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI", meta = (ClampMin = "0.0"))
	float MinWaitTime = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI", meta = (ClampMin = "0.0"))
	float MaxWaitTime = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI", meta = (ClampMin = "0.05"))
	float ThinkInterval = 0.25f;

	/** Aggressive Aetherkin attack a player within this distance. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI")
	float AggroRadius = 700.f;

	/** Give up a fight this far from home (wild) or from the owner (companion). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI")
	float LeashDistance = 2500.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI")
	float FollowDistance = 350.f;

	/** Companions further than this from the owner teleport back. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI")
	float TeleportDistance = 4000.f;

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	void Think();
	void ThinkCombat(AAetherkinBase& Aetherkin);
	void ThinkFollow(AAetherkinBase& Aetherkin);
	void ThinkPatrol();
	void ThinkFlee(const AAetherkinBase& Aetherkin);
	/** The player, if this Aetherkin is Aggressive and they came too close. */
	AActor* FindIntruder(const AAetherkinBase& Aetherkin) const;
	AActor* FindRaidTarget(const AAetherkinBase& Aetherkin) const;
	AActor* FindRaiderToFight(const AAetherkinBase& Aetherkin) const;
	bool IsValidCombatTarget(const AAetherkinBase& Aetherkin) const;
	void MoveTowards(AActor* Goal, float AcceptanceRadius);

	/** Skittish Aetherkin run from this until FleeUntil. */
	TWeakObjectPtr<AActor> FleeFrom;
	float FleeUntil = 0.f;
	TWeakObjectPtr<AActor> CombatTarget;
	FVector HomeLocation = FVector::ZeroVector;
	float NextPatrolTime = 0.f;
	FTimerHandle ThinkTimer;
};
