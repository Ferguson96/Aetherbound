#include "Creatures/AetherkinBase.h"
#include "Aetherbound.h"
#include "AetherboundCharacter.h"
#include "AI/AetherkinAIController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/PlaceholderVisuals.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AAetherkinBase::AAetherkinBase()
{
	PrimaryActorTick.bCanEverTick = false;

	AIControllerClass = AAetherkinAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	GetCapsuleComponent()->InitCapsuleSize(45.f, 50.f);

	PlaceholderMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlaceholderMesh"));
	PlaceholderMesh->SetupAttachment(RootComponent);
	PlaceholderMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	bUseControllerRotationYaw = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->bOrientRotationToMovement = true;
		Movement->RotationRate = FRotator(0.f, 360.f, 0.f);
		Movement->MaxWalkSpeed = 300.f;
	}
}

void AAetherkinBase::BeginPlay()
{
	Super::BeginPlay();

	BaseWalkSpeed = GetCharacterMovement() ? GetCharacterMovement()->MaxWalkSpeed : 300.f;
	if (!bRestoredFromStorage)
	{
		Stats.CurrentHealth = Stats.MaxHealth;
	}
	ApplyMovementForState();

	if (bUsePlaceholderMesh && !GetMesh()->GetSkeletalMeshAsset())
	{
		PlaceholderVisuals::Apply(PlaceholderMesh, EPlaceholderShape::Sphere, FVector(90.f), AetherAffinity::GetColor(Affinity));
	}
	ApplyStageVisuals();
}

int32 AAetherkinBase::GetBondLevel() const
{
	return FStoredAetherkin::BondLevelFromXP(BondXP);
}

FString AAetherkinBase::GetAetherkinName() const
{
	return AetherAffinity::MakeName(Nickname, Affinity, EvolutionStage);
}

void AAetherkinBase::InitWildLevel(int32 NewLevel)
{
	Stats.Level = FMath::Max(NewLevel, 1);
	const float Scale = 1.f + 0.12f * (Stats.Level - 1);
	Stats.MaxHealth *= Scale;
	Stats.CurrentHealth = Stats.MaxHealth;
	Stats.CaptureResistance *= Scale;
	AttackDamage *= Scale;
}

EAetherkinTemperament AAetherkinBase::GetTemperament() const
{
	if (Temperament != EAetherkinTemperament::FromAffinity)
	{
		return Temperament;
	}
	switch (Affinity)
	{
	case EAetherAffinity::Shadow:	return EAetherkinTemperament::Aggressive;
	case EAetherAffinity::Air:
	case EAetherAffinity::Light:	return EAetherkinTemperament::Skittish;
	default:						return EAetherkinTemperament::Calm;
	}
}

void AAetherkinBase::AddGrowthXP(float Amount)
{
	if (CurrentState != EAetherkinState::Active || bDefeated || Amount <= 0.f)
	{
		return;
	}

	GrowthXP += Amount;
	bool bLevelled = false;
	while (Stats.Level < MaxLevel && GrowthXP >= 40.f * Stats.Level)
	{
		GrowthXP -= 40.f * Stats.Level;

		// Same curve as wild levels (12% of level 1 per level), applied as a ratio so evolution bonuses are kept.
		const float Ratio = (1.f + 0.12f * Stats.Level) / (1.f + 0.12f * (Stats.Level - 1));
		++Stats.Level;
		Stats.MaxHealth *= Ratio;
		Stats.CurrentHealth *= Ratio;
		AttackDamage *= Ratio;
		bLevelled = true;
	}

	if (bLevelled)
	{
		if (AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner()))
		{
			Player->ShowMessage(FString::Printf(TEXT("%s reached level %d!"), *GetAetherkinName(), Stats.Level), AetherAffinity::GetColor(Affinity));
		}
	}
	TryEvolve();
}

void AAetherkinBase::TryEvolve()
{
	const bool bReady = (EvolutionStage == 0 && Stats.Level >= 8 && GetBondLevel() >= 3)
		|| (EvolutionStage == 1 && Stats.Level >= 18 && GetBondLevel() >= 6);
	if (!bReady)
	{
		return;
	}

	const FString OldName = GetAetherkinName();
	++EvolutionStage;
	Stats.MaxHealth *= 1.4f;
	Stats.CurrentHealth = Stats.MaxHealth;
	AttackDamage *= 1.4f;
	ApplyStageVisuals();
	OnHealthChanged.Broadcast(Stats.CurrentHealth, Stats.MaxHealth);

	if (AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner()))
	{
		Player->ShowMessage(FString::Printf(TEXT("%s evolved into %s!"), *OldName, *GetAetherkinName()), FLinearColor(1.f, 0.8f, 0.2f));
	}
}

void AAetherkinBase::ApplyStageVisuals()
{
	if (EvolutionStage > 0)
	{
		SetActorScale3D(FVector(1.f + 0.3f * EvolutionStage));
	}
}

void AAetherkinBase::RecoverFromWeakened()
{
	if (CurrentState == EAetherkinState::Weakened && !bDefeated)
	{
		bFrenzied = false; // A recovered raider has calmed down.
		SetHealth(FMath::Max(Stats.CurrentHealth, Stats.MaxHealth * 0.5f));
		IAetherkinInterface::Execute_SetState(this, EAetherkinState::Wild);
	}
}

FStoredAetherkin AAetherkinBase::MakeStoredData() const
{
	FStoredAetherkin Data;
	Data.Id = StoredId.IsValid() ? StoredId : FGuid::NewGuid();
	Data.SpeciesClass = GetClass();
	Data.Nickname = Nickname;
	Data.GrowthXP = GrowthXP;
	Data.EvolutionStage = EvolutionStage;
	Data.Affinity = Affinity;
	Data.Stats = Stats;
	Data.AttackDamage = AttackDamage;
	Data.BondXP = BondXP;
	return Data;
}

void AAetherkinBase::InitFromStoredData(const FStoredAetherkin& Data)
{
	StoredId = Data.Id;
	Nickname = Data.Nickname;
	GrowthXP = Data.GrowthXP;
	EvolutionStage = Data.EvolutionStage;
	Affinity = Data.Affinity;
	Stats = Data.Stats;
	AttackDamage = Data.AttackDamage;
	BondXP = Data.BondXP;
	CurrentState = EAetherkinState::Active;
	bRestoredFromStorage = true;
}

FText AAetherkinBase::GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const
{
	if (bDefeated || CurrentState != EAetherkinState::Active || GetOwner() != Player)
	{
		return FText::GetEmpty();
	}
	return FText::FromString(FString::Printf(TEXT("%s: %s"), *GetAetherkinName(), bStaying ? TEXT("Follow me") : TEXT("Stay here")));
}

void AAetherkinBase::Interact_Implementation(AAetherboundCharacter* Player)
{
	if (CurrentState == EAetherkinState::Active && GetOwner() == Player)
	{
		bStaying = !bStaying;
		if (AAetherkinAIController* AI = Cast<AAetherkinAIController>(GetController()))
		{
			AI->SetHomeLocation(GetActorLocation()); // Guard this spot.
		}
	}
}

float AAetherkinBase::GetGapTo(const AActor* Target) const
{
	if (Target->IsA<APawn>())
	{
		return GetDistanceTo(Target) - GetSimpleCollisionRadius() - Target->GetSimpleCollisionRadius();
	}
	const FBox Bounds = Target->GetComponentsBoundingBox();
	return FMath::Sqrt(static_cast<float>(Bounds.ComputeSquaredDistanceToPoint(GetActorLocation()))) - GetSimpleCollisionRadius();
}

bool AAetherkinBase::PerformAttack(AActor* Target)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Target || bDefeated || Now - LastAttackTime < AttackCooldown || GetGapTo(Target) > AttackRange)
	{
		return false;
	}
	LastAttackTime = Now;

	float Damage = AttackDamage;
	if (const AAetherkinBase* Other = Cast<AAetherkinBase>(Target))
	{
		Damage *= AetherAffinity::GetDamageMultiplier(Affinity, Other->Affinity);
	}
	UGameplayStatics::ApplyDamage(Target, Damage, GetController(), this, UDamageType::StaticClass());
	return true;
}

EAetherAffinity AAetherkinBase::GetAffinity_Implementation() const
{
	return Affinity;
}

EAetherkinState AAetherkinBase::GetState_Implementation() const
{
	return CurrentState;
}

void AAetherkinBase::SetState_Implementation(EAetherkinState NewState)
{
	if (CurrentState == NewState)
	{
		return;
	}

	const EAetherkinState OldState = CurrentState;
	CurrentState = NewState;
	ApplyMovementForState();
	if (NewState == EAetherkinState::Weakened)
	{
		GetWorldTimerManager().SetTimer(RecoverTimer, this, &AAetherkinBase::RecoverFromWeakened, FMath::Max(RecoverTime, 1.f), false);
	}
	else
	{
		GetWorldTimerManager().ClearTimer(RecoverTimer);
	}

	UE_LOG(LogAetherbound, Verbose, TEXT("%s state %s -> %s"), *GetName(),
		*UEnum::GetValueAsString(OldState), *UEnum::GetValueAsString(NewState));

	OnStateChanged.Broadcast(OldState, NewState);
}

float AAetherkinBase::GetCaptureResistance_Implementation() const
{
	return Stats.CaptureResistance;
}

bool AAetherkinBase::TryCapture_Implementation(AActor* Capturer, float CapturePower)
{
	if (!IsCapturable())
	{
		return false;
	}

	const float Chance = FMath::Clamp(CapturePower / (Stats.CaptureResistance + CapturePower), 0.05f, 0.95f);
	const bool bSuccess = FMath::FRand() <= Chance;

	UE_LOG(LogAetherbound, Log, TEXT("Capture attempt on %s: chance %.0f%% -> %s"),
		*GetName(), Chance * 100.f, bSuccess ? TEXT("SUCCESS") : TEXT("failed"));

	if (bSuccess)
	{
		IAetherkinInterface::Execute_SetState(this, EAetherkinState::Captured);
	}

	return bSuccess;
}

float AAetherkinBase::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bDefeated || (!IsInWild() && CurrentState != EAetherkinState::Active))
	{
		return 0.f;
	}

	// Companions can't be hurt by their owner or by each other.
	if (CurrentState == EAetherkinState::Active && DamageCauser && (DamageCauser == GetOwner() || DamageCauser->GetOwner() == GetOwner()))
	{
		return 0.f;
	}

	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage <= 0.f)
	{
		return 0.f;
	}

	SetHealth(Stats.CurrentHealth - ActualDamage);

	if (Stats.CurrentHealth <= 0.f)
	{
		HandleDefeated(DamageCauser);
	}
	else if (CurrentState == EAetherkinState::Wild && GetHealthPercent() <= WeakenedHealthThreshold)
	{
		IAetherkinInterface::Execute_SetState(this, EAetherkinState::Weakened);
	}
	else if (AAetherkinAIController* AI = Cast<AAetherkinAIController>(GetController()))
	{
		// Fight back. The controller ignores this while Weakened.
		AI->SetCombatTarget(DamageCauser);
	}

	return ActualDamage;
}

void AAetherkinBase::ForceWeaken()
{
	if (bDefeated || CurrentState != EAetherkinState::Wild)
	{
		return;
	}

	SetHealth(FMath::Min(Stats.CurrentHealth, Stats.MaxHealth * WeakenedHealthThreshold));
	IAetherkinInterface::Execute_SetState(this, EAetherkinState::Weakened);
}

float AAetherkinBase::GetHealthPercent() const
{
	return Stats.MaxHealth > 0.f ? Stats.CurrentHealth / Stats.MaxHealth : 0.f;
}

bool AAetherkinBase::IsInWild() const
{
	return CurrentState == EAetherkinState::Wild || CurrentState == EAetherkinState::Weakened;
}

void AAetherkinBase::SetHealth(float NewHealth)
{
	Stats.CurrentHealth = FMath::Clamp(NewHealth, 0.f, Stats.MaxHealth);
	OnHealthChanged.Broadcast(Stats.CurrentHealth, Stats.MaxHealth);
}

void AAetherkinBase::HandleDefeated(AActor* DefeatedBy)
{
	bDefeated = true;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->DisableMovement();
	}

	UE_LOG(LogAetherbound, Log, TEXT("%s was defeated by %s"), *GetName(), *GetNameSafe(DefeatedBy));
	OnDefeated.Broadcast(DefeatedBy);

	// Credit the player for their own kills and their companions' kills.
	if (IsInWild() && DefeatedBy)
	{
		AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(DefeatedBy);
		if (!Player)
		{
			Player = Cast<AAetherboundCharacter>(DefeatedBy->GetOwner());
		}
		if (Player)
		{
			Player->HandleAetherkinDefeated(this);
		}
	}

	DetachFromControllerPendingDestroy();
	SetLifeSpan(FMath::Max(DefeatedLifeSpan, 0.01f));
}

void AAetherkinBase::ApplyMovementForState()
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement || BaseWalkSpeed <= 0.f)
	{
		return;
	}

	switch (CurrentState)
	{
	case EAetherkinState::Weakened:
		Movement->MaxWalkSpeed = BaseWalkSpeed * WeakenedSpeedMultiplier;
		break;
	case EAetherkinState::Captured:
	case EAetherkinState::Bonded:
		Movement->StopMovementImmediately();
		Movement->MaxWalkSpeed = BaseWalkSpeed;
		break;
	case EAetherkinState::Active:
		Movement->MaxWalkSpeed = BaseWalkSpeed * 2.2f; // Keep up with the player.
		break;
	default:
		Movement->MaxWalkSpeed = BaseWalkSpeed;
		break;
	}
}
