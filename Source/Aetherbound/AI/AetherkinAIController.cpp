#include "AI/AetherkinAIController.h"
#include "AetherboundCharacter.h"
#include "Building/BuildableStructure.h"
#include "Components/SurvivalComponent.h"
#include "Creatures/AetherkinBase.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "TimerManager.h"

AAetherkinAIController::AAetherkinAIController()
{
	PrimaryActorTick.bCanEverTick = true; // AAIController uses tick to update focus/rotation.
}

void AAetherkinAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	HomeLocation = InPawn ? InPawn->GetActorLocation() : FVector::ZeroVector;
	NextPatrolTime = GetWorld()->GetTimeSeconds() + FMath::FRandRange(0.5f, FMath::Max(MaxWaitTime, 0.5f));
	GetWorldTimerManager().SetTimer(ThinkTimer, this, &AAetherkinAIController::Think, ThinkInterval, true, FMath::FRandRange(0.05f, ThinkInterval));
}

void AAetherkinAIController::OnUnPossess()
{
	GetWorldTimerManager().ClearTimer(ThinkTimer);
	CombatTarget.Reset();
	Super::OnUnPossess();
}

void AAetherkinAIController::SetCombatTarget(AActor* NewTarget)
{
	const AAetherkinBase* Aetherkin = Cast<AAetherkinBase>(GetPawn());
	if (!Aetherkin || !NewTarget || NewTarget == Aetherkin || CombatTarget.Get() == NewTarget)
	{
		return;
	}
	if (Aetherkin->CurrentState != EAetherkinState::Wild && Aetherkin->CurrentState != EAetherkinState::Active)
	{
		return;
	}

	StopMovement();
	if (Aetherkin->CurrentState == EAetherkinState::Wild && !Aetherkin->bFrenzied && Aetherkin->GetTemperament() == EAetherkinTemperament::Skittish)
	{
		FleeFrom = NewTarget;
		FleeUntil = GetWorld()->GetTimeSeconds() + 3.f;
		return;
	}
	CombatTarget = NewTarget;
}

void AAetherkinAIController::Think()
{
	AAetherkinBase* Aetherkin = Cast<AAetherkinBase>(GetPawn());
	if (!Aetherkin || Aetherkin->IsDefeated())
	{
		return;
	}

	const bool bCanAct = Aetherkin->CurrentState == EAetherkinState::Wild || Aetherkin->CurrentState == EAetherkinState::Active;
	if (!bCanAct)
	{
		CombatTarget.Reset();
		if (GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			StopMovement();
		}
		return;
	}

	if (FleeFrom.IsValid())
	{
		if (Aetherkin->CurrentState == EAetherkinState::Wild && GetWorld()->GetTimeSeconds() < FleeUntil)
		{
			ThinkFlee(*Aetherkin);
			return;
		}
		FleeFrom.Reset();
		StopMovement();
	}

	if (CombatTarget.IsValid())
	{
		if (IsValidCombatTarget(*Aetherkin))
		{
			ThinkCombat(*Aetherkin);
			return;
		}
		CombatTarget.Reset();
		StopMovement();
	}

	// Nothing to fight: look for trouble if that's the job.
	if (AActor* NewTarget = Aetherkin->bFrenzied ? FindRaidTarget(*Aetherkin)
		: Aetherkin->CurrentState == EAetherkinState::Active ? FindRaiderToFight(*Aetherkin) : FindIntruder(*Aetherkin))
	{
		SetCombatTarget(NewTarget);
		return;
	}

	if (Aetherkin->CurrentState == EAetherkinState::Active)
	{
		ThinkFollow(*Aetherkin);
	}
	else
	{
		ThinkPatrol();
	}
}

AActor* AAetherkinAIController::FindIntruder(const AAetherkinBase& Aetherkin) const
{
	if (Aetherkin.GetTemperament() != EAetherkinTemperament::Aggressive || FVector::Dist(Aetherkin.GetActorLocation(), HomeLocation) > PatrolRadius + 200.0)
	{
		return nullptr; // Go home first after chasing someone off.
	}
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	return Player && !Player->SurvivalComp->IsDead() && Player->GetDistanceTo(&Aetherkin) <= AggroRadius ? Player : nullptr;
}

void AAetherkinAIController::ThinkFlee(const AAetherkinBase& Aetherkin)
{
	if (GetMoveStatus() == EPathFollowingStatus::Idle)
	{
		const FVector Away = (Aetherkin.GetActorLocation() - FleeFrom->GetActorLocation()).GetSafeNormal2D();
		MoveToLocation(Aetherkin.GetActorLocation() + Away * 900.f, 50.f, true, false, false);
	}
}

AActor* AAetherkinAIController::FindRaidTarget(const AAetherkinBase& Aetherkin) const
{
	const FVector MyLocation = Aetherkin.GetActorLocation();
	AActor* Best = nullptr;
	double BestDistSq = FMath::Square(700.0);

	// Defenders nearby come first.
	for (TActorIterator<AAetherkinBase> It(GetWorld()); It; ++It)
	{
		const double DistSq = FVector::DistSquared(MyLocation, It->GetActorLocation());
		if (It->CurrentState == EAetherkinState::Active && !It->IsDefeated() && DistSq < BestDistSq)
		{
			Best = *It;
			BestDistSq = DistSq;
		}
	}
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (Player && !Player->SurvivalComp->IsDead() && FVector::DistSquared(MyLocation, Player->GetActorLocation()) < BestDistSq)
	{
		Best = Player;
	}
	if (Best)
	{
		return Best;
	}

	BestDistSq = TNumericLimits<double>::Max();
	for (TActorIterator<ABuildableStructure> It(GetWorld()); It; ++It)
	{
		const double DistSq = FVector::DistSquared(MyLocation, It->GetActorLocation());
		if (DistSq < BestDistSq)
		{
			Best = *It;
			BestDistSq = DistSq;
		}
	}
	return Best;
}

AActor* AAetherkinAIController::FindRaiderToFight(const AAetherkinBase& Aetherkin) const
{
	AActor* Best = nullptr;
	double BestDistSq = FMath::Square(static_cast<double>(DefendRadius));
	for (TActorIterator<AAetherkinBase> It(GetWorld()); It; ++It)
	{
		const double DistSq = FVector::DistSquared(Aetherkin.GetActorLocation(), It->GetActorLocation());
		if (It->bFrenzied && It->CurrentState == EAetherkinState::Wild && !It->IsDefeated() && DistSq < BestDistSq)
		{
			Best = *It;
			BestDistSq = DistSq;
		}
	}
	return Best;
}

bool AAetherkinAIController::IsValidCombatTarget(const AAetherkinBase& Aetherkin) const
{
	const AActor* Target = CombatTarget.Get();
	if (!Target)
	{
		return false;
	}

	// Stop hitting Weakened creatures so companions don't ruin the capture.
	if (const AAetherkinBase* Other = Cast<AAetherkinBase>(Target))
	{
		if (Other->IsDefeated() || Other->CurrentState == EAetherkinState::Weakened)
		{
			return false;
		}
	}
	if (const AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(Target))
	{
		if (Player->SurvivalComp->IsDead())
		{
			return false;
		}
	}

	if (Aetherkin.bFrenzied)
	{
		return true;
	}

	const AActor* MyOwner = Aetherkin.GetOwner();
	const bool bCompanion = Aetherkin.CurrentState == EAetherkinState::Active && MyOwner && !Aetherkin.bStaying;
	const FVector Anchor = bCompanion ? MyOwner->GetActorLocation() : HomeLocation;
	return FVector::Dist(Anchor, Aetherkin.GetActorLocation()) <= LeashDistance;
}

void AAetherkinAIController::ThinkCombat(AAetherkinBase& Aetherkin)
{
	AActor* Target = CombatTarget.Get();
	const float Gap = Aetherkin.GetGapTo(Target);
	if (Gap <= Aetherkin.AttackRange)
	{
		if (GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			StopMovement();
		}
		Aetherkin.PerformAttack(Target);
	}
	else
	{
		MoveTowards(Target, Aetherkin.AttackRange * 0.5f);
	}
}

void AAetherkinAIController::ThinkFollow(AAetherkinBase& Aetherkin)
{
	AActor* MyOwner = Aetherkin.GetOwner();
	if (Aetherkin.bStaying && FVector::Dist2D(Aetherkin.GetActorLocation(), HomeLocation) > 250.0)
	{
		if (GetMoveStatus() == EPathFollowingStatus::Idle)
		{
			MoveToLocation(HomeLocation, 80.f, true, false, false); // Back to the post after a fight.
		}
		return;
	}
	if (!MyOwner || Aetherkin.bStaying)
	{
		if (GetMoveStatus() != EPathFollowingStatus::Idle)
		{
			StopMovement();
		}
		return;
	}

	const float Distance = Aetherkin.GetDistanceTo(MyOwner);
	if (Distance > TeleportDistance)
	{
		StopMovement();
		Aetherkin.TeleportTo(MyOwner->GetActorLocation() - MyOwner->GetActorForwardVector() * 200.f, MyOwner->GetActorRotation());
	}
	else if (Distance > FollowDistance)
	{
		MoveTowards(MyOwner, FollowDistance * 0.5f);
	}
}

void AAetherkinAIController::ThinkPatrol()
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		// Wait a random time after arriving, however long the walk takes.
		NextPatrolTime = Now + FMath::FRandRange(MinWaitTime, FMath::Max(MinWaitTime, MaxWaitTime));
		return;
	}
	if (Now < NextPatrolTime)
	{
		return;
	}

	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Destination;
	if (NavSys && NavSys->GetRandomReachablePointInRadius(HomeLocation, PatrolRadius, Destination))
	{
		MoveToLocation(Destination.Location, 50.f);
	}
	else
	{
		// No nav mesh: walk straight to a random nearby spot.
		const FVector Direction = FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f).Vector();
		MoveToLocation(HomeLocation + Direction * FMath::FRandRange(100.f, FMath::Max(PatrolRadius * 0.5f, 100.f)), 50.f, true, false, false);
	}
	NextPatrolTime = Now + MaxWaitTime; // In case the move failed.
}

void AAetherkinAIController::MoveTowards(AActor* Goal, float AcceptanceRadius)
{
	if (GetMoveStatus() == EPathFollowingStatus::Moving)
	{
		return; // Path following already tracks a moving goal.
	}
	if (MoveToActor(Goal, AcceptanceRadius) == EPathFollowingRequestResult::Failed)
	{
		MoveToActor(Goal, AcceptanceRadius, true, false);
	}
}
