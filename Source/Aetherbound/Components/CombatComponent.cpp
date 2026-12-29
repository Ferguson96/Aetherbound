#include "Components/CombatComponent.h"
#include "AetherboundCharacter.h"
#include "Animation/AnimMontage.h"
#include "Components/InventoryComponent.h"
#include "Components/PartyComponent.h"
#include "Components/ResonanceComponent.h"
#include "Components/SkillComponent.h"
#include "Components/SurvivalComponent.h"
#include "Creatures/AetherkinBase.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

UCombatComponent::UCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

float UCombatComponent::GetAttackDamage() const
{
	const AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner());
	if (!Player)
	{
		return BaseDamage;
	}
	const FItemRow* Weapon = Player->InventoryComp->GetEquippedToolData();
	const float WeaponDamage = Weapon ? Weapon->AttackDamage : 0.f;
	return (BaseDamage + WeaponDamage) * (1.f + DamagePerLevel * (Player->SkillComp->GetLevel(ESkillType::Combat) - 1))
		* Player->ResonanceComp->GetMultiplier(EAetherAffinity::Fire);
}

bool UCombatComponent::TryAttack()
{
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner());
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Player || Player->SurvivalComp->IsDead() || Now - LastAttackTime < AttackCooldown || !Player->SurvivalComp->HasEnoughStamina(StaminaCost))
	{
		return false;
	}
	LastAttackTime = Now;
	Player->SurvivalComp->AddStamina(-StaminaCost);

	// Face where the camera looks, so the swing matches what the player sees.
	const FRotator Facing(0.f, Player->GetControlRotation().Yaw, 0.f);
	Player->SetActorRotation(Facing);
	if (AttackMontage)
	{
		Player->PlayAnimMontage(AttackMontage);
	}

	const FVector Start = Player->GetActorLocation();
	const FVector End = Start + Facing.Vector() * AttackRange;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	TArray<AActor*> Ignored;
	Ignored.Add(Player);
	TArray<FHitResult> Hits;
	UKismetSystemLibrary::SphereTraceMultiForObjects(this, Start, End, AttackRadius, ObjectTypes, false, Ignored,
		Player->IsDebugOverlayEnabled() ? EDrawDebugTrace::ForDuration : EDrawDebugTrace::None, Hits, true);

	TArray<AActor*> Damaged;
	for (const FHitResult& Hit : Hits)
	{
		AActor* Target = Hit.GetActor();
		if (!Target || Target->GetOwner() == Player || Damaged.Contains(Target))
		{
			continue;
		}

		const float Dealt = UGameplayStatics::ApplyDamage(Target, GetAttackDamage(), Player->GetController(), Player, UDamageType::StaticClass());
		if (Dealt <= 0.f)
		{
			continue;
		}
		Damaged.Add(Target);
		Player->SkillComp->AddXP(ESkillType::Combat, Dealt * XPPerDamage);

		const AAetherkinBase* Aetherkin = Cast<AAetherkinBase>(Target);
		if (Aetherkin && Aetherkin->CurrentState == EAetherkinState::Wild)
		{
			Player->PartyComp->CommandAttack(Target);
		}
	}

	OnMeleeAttack.Broadcast(Damaged.Num() > 0);
	return true;
}
