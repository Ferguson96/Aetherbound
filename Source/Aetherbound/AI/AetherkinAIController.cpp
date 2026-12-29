#include "AI/AetherkinAIController.h"
#include "Creatures/AetherkinBase.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"

AAetherkinAIController::AAetherkinAIController()
{
	PrimaryActorTick.bCanEverTick = false;
}

void AAetherkinAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	HomeLocation = InPawn ? InPawn->GetActorLocation() : FVector::ZeroVector;

	if (AAetherkinBase* Aetherkin = Cast<AAetherkinBase>(InPawn))
	{
		Aetherkin->OnStateChanged.AddDynamic(this, &AAetherkinAIController::HandlePawnStateChanged);
	}

	StartPatrol();
}

void AAetherkinAIController::OnUnPossess()
{
	if (AAetherkinBase* Aetherkin = Cast<AAetherkinBase>(GetPawn()))
	{
		Aetherkin->OnStateChanged.RemoveDynamic(this, &AAetherkinAIController::HandlePawnStateChanged);
	}

	StopPatrol();
	Super::OnUnPossess();
}

void AAetherkinAIController::StartPatrol()
{
	if (!CanPatrol())
	{
		return;
	}

	bPatrolling = true;
	ScheduleNextMove();
}

void AAetherkinAIController::StopPatrol()
{
	bPatrolling = false;
	GetWorldTimerManager().ClearTimer(PatrolTimerHandle);
	StopMovement();
}

void AAetherkinAIController::HandlePawnStateChanged(EAetherkinState OldState, EAetherkinState NewState)
{
	if (NewState == EAetherkinState::Wild)
	{
		StartPatrol();
	}
	else
	{
		StopPatrol();
	}
}

bool AAetherkinAIController::CanPatrol() const
{
	const APawn* MyPawn = GetPawn();
	if (!MyPawn)
	{
		return false;
	}

	// Pawns that implement the interface only patrol while Wild; anything else just wanders.
	if (MyPawn->GetClass()->ImplementsInterface(UAetherkinInterface::StaticClass()))
	{
		return IAetherkinInterface::Execute_GetState(MyPawn) == EAetherkinState::Wild;
	}
	return true;
}

void AAetherkinAIController::ScheduleNextMove()
{
	if (!bPatrolling)
	{
		return;
	}

	const float Wait = FMath::FRandRange(MinWaitTime, FMath::Max(MinWaitTime, MaxWaitTime));
	GetWorldTimerManager().SetTimer(PatrolTimerHandle, this, &AAetherkinAIController::MoveToNextPatrolPoint, FMath::Max(Wait, 0.1f), false);
}

void AAetherkinAIController::MoveToNextPatrolPoint()
{
	if (!bPatrolling || !CanPatrol())
	{
		return;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Destination;
	if (NavSys && NavSys->GetRandomReachablePointInRadius(HomeLocation, PatrolRadius, Destination))
	{
		const EPathFollowingRequestResult::Type Result = MoveToLocation(Destination.Location, AcceptanceRadius);
		if (Result == EPathFollowingRequestResult::RequestSuccessful)
		{
			return; // OnMoveCompleted schedules the next move.
		}
	}

	// No nav mesh, no reachable point, or already there: try again later.
	ScheduleNextMove();
}

void AAetherkinAIController::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	Super::OnMoveCompleted(RequestID, Result);
	ScheduleNextMove();
}
