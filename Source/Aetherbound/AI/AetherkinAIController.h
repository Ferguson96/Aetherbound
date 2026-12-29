#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "AetherkinTypes.h"
#include "AetherkinAIController.generated.h"

/**
 * Basic wild Aetherkin behaviour: wander between random reachable points around
 * the spot it was possessed at, waiting a random time between moves.
 * Patrol only runs while the pawn is Wild; it stops on any other state and resumes if it returns to Wild.
 * Requires a NavMeshBoundsVolume in the level.
 */
UCLASS()
class AETHERBOUND_API AAetherkinAIController : public AAIController
{
	GENERATED_BODY()

public:
	AAetherkinAIController();

	UFUNCTION(BlueprintCallable, Category = "Aetherkin|AI")
	void StartPatrol();

	UFUNCTION(BlueprintCallable, Category = "Aetherkin|AI")
	void StopPatrol();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI", meta = (ClampMin = "0.0"))
	float PatrolRadius = 1200.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI", meta = (ClampMin = "0.0"))
	float MinWaitTime = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI", meta = (ClampMin = "0.0"))
	float MaxWaitTime = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aetherkin|AI", meta = (ClampMin = "0.0"))
	float AcceptanceRadius = 50.f;

	UFUNCTION(BlueprintPure, Category = "Aetherkin|AI")
	FVector GetHomeLocation() const { return HomeLocation; }

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result) override;

	UFUNCTION()
	void HandlePawnStateChanged(EAetherkinState OldState, EAetherkinState NewState);

private:
	bool CanPatrol() const;
	void MoveToNextPatrolPoint();
	void ScheduleNextMove();

	FVector HomeLocation = FVector::ZeroVector;
	FTimerHandle PatrolTimerHandle;
	bool bPatrolling = false;
};
