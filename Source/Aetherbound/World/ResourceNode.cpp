#include "World/ResourceNode.h"
#include "AetherboundCharacter.h"
#include "Components/InventoryComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkillComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SurvivalComponent.h"
#include "Core/PlaceholderVisuals.h"
#include "Data/AetherboundDataSubsystem.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "TimerManager.h"

AResourceNode::AResourceNode()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	NodeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("NodeMesh"));
	NodeMesh->SetupAttachment(RootComponent);
	NodeMesh->SetCollisionProfileName(TEXT("BlockAll"));
}

void AResourceNode::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyPreset();
}

void AResourceNode::BeginPlay()
{
	Super::BeginPlay();
	ChargesLeft = MaxCharges;
}

void AResourceNode::ApplyPreset()
{
	EPlaceholderShape Shape = EPlaceholderShape::Cube;
	FVector Size(100.f);
	FLinearColor Color = FLinearColor::Gray;

	auto Preset = [this](const TCHAR* ItemID, int32 Quantity, ESkillType InSkill, int32 Level, float XP, int32 Charges)
	{
		Yield = FItemAmount(FName(ItemID), Quantity);
		Skill = InSkill;
		RequiredLevel = Level;
		XPPerGather = XP;
		MaxCharges = Charges;
	};

	switch (NodeType)
	{
	case EResourceNodeType::Tree:
		Preset(TEXT("Wood"), 2, ESkillType::Woodcutting, 1, 8.f, 6);
		Shape = EPlaceholderShape::Cylinder;
		Size = FVector(70.f, 70.f, 500.f);
		Color = FLinearColor(0.2f, 0.11f, 0.04f);
		break;
	case EResourceNodeType::Rock:
		Preset(TEXT("Stone"), 2, ESkillType::Mining, 1, 8.f, 6);
		Shape = EPlaceholderShape::Sphere;
		Size = FVector(180.f, 150.f, 130.f);
		Color = FLinearColor(0.25f, 0.25f, 0.27f);
		break;
	case EResourceNodeType::CopperVein:
		Preset(TEXT("CopperOre"), 1, ESkillType::Mining, 2, 14.f, 5);
		Shape = EPlaceholderShape::Sphere;
		Size = FVector(150.f, 150.f, 130.f);
		Color = FLinearColor(0.6f, 0.22f, 0.07f);
		break;
	case EResourceNodeType::BerryBush:
		Preset(TEXT("Berry"), 2, ESkillType::Foraging, 1, 7.f, 4);
		BonusYield = FItemAmount(FName(TEXT("BerrySeed")), 1);
		BonusChance = 0.4f;
		Shape = EPlaceholderShape::Sphere;
		Size = FVector(110.f, 110.f, 90.f);
		Color = FLinearColor(0.45f, 0.03f, 0.2f);
		break;
	case EResourceNodeType::FiberPlant:
		Preset(TEXT("Fiber"), 2, ESkillType::Foraging, 1, 6.f, 4);
		Shape = EPlaceholderShape::Cone;
		Size = FVector(70.f, 70.f, 110.f);
		Color = FLinearColor(0.2f, 0.5f, 0.1f);
		break;
	case EResourceNodeType::WaterSource:
		Preset(TEXT("Water"), 1, ESkillType::Foraging, 1, 1.f, 0);
		Shape = EPlaceholderShape::Cylinder;
		Size = FVector(350.f, 350.f, 15.f);
		Color = FLinearColor(0.03f, 0.25f, 0.7f);
		break;
	default:
		break;
	}

	// A mesh assigned in a Blueprint child wins over the placeholder.
	if (!NodeMesh->GetStaticMesh() || NodeMesh->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Engine/BasicShapes")))
	{
		PlaceholderVisuals::Apply(NodeMesh, Shape, Size, Color);
		NodeMesh->SetRelativeLocation(FVector(0.f, 0.f, Size.Z * 0.5f));
	}
}

FText AResourceNode::GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const
{
	if (bDepleted || !Player)
	{
		return FText::GetEmpty();
	}

	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	const FString ItemName = Data ? Data->GetItemName(Yield.ItemID) : Yield.ItemID.ToString();
	if (Player->SkillComp->GetLevel(Skill) < RequiredLevel)
	{
		return FText::FromString(FString::Printf(TEXT("%s (needs %s level %d)"), *ItemName, *USkillComponent::GetSkillName(Skill), RequiredLevel));
	}
	return FText::FromString(FString::Printf(TEXT("Gather %s"), *ItemName));
}

void AResourceNode::Interact_Implementation(AAetherboundCharacter* Player)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Player || bDepleted || Now - LastGatherTime < GatherCooldown)
	{
		return;
	}
	if (Player->SkillComp->GetLevel(Skill) < RequiredLevel)
	{
		Player->ShowMessage(FString::Printf(TEXT("You need %s level %d."), *USkillComponent::GetSkillName(Skill), RequiredLevel), FLinearColor::Yellow);
		return;
	}
	if (!Player->SurvivalComp->HasEnoughStamina(StaminaCost))
	{
		Player->ShowMessage(TEXT("Too tired."), FLinearColor::Yellow);
		return;
	}

	float Multiplier = 1.f;
	const FItemRow* Tool = Player->InventoryComp->GetEquippedToolData();
	if (Tool && Tool->GatherMultiplier > 1.f && Tool->GatherSkill == Skill)
	{
		Multiplier = Tool->GatherMultiplier;
	}
	// Every 5 levels past the requirement adds 20%.
	Multiplier *= 1.f + 0.2f * ((Player->SkillComp->GetLevel(Skill) - RequiredLevel) / 5);

	if (!Player->GiveGatheredItem(Yield.ItemID, FMath::Max(1, FMath::RoundToInt32(Yield.Quantity * Multiplier))))
	{
		return;
	}
	LastGatherTime = Now;
	Player->SurvivalComp->AddStamina(-StaminaCost);
	Player->SkillComp->AddXP(Skill, XPPerGather);
	if (!BonusYield.ItemID.IsNone() && FMath::FRand() < BonusChance)
	{
		Player->GiveGatheredItem(BonusYield.ItemID, BonusYield.Quantity);
	}

	if (MaxCharges > 0 && --ChargesLeft <= 0)
	{
		bDepleted = true;
		SetActorHiddenInGame(true);
		SetActorEnableCollision(false);
		GetWorldTimerManager().SetTimer(RespawnTimer, this, &AResourceNode::Respawn, FMath::Max(RespawnTime, 0.1f), false);
	}
}

void AResourceNode::Respawn()
{
	bDepleted = false;
	ChargesLeft = MaxCharges;
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}
