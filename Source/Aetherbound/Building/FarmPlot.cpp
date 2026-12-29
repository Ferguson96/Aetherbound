#include "Building/FarmPlot.h"
#include "AetherboundCharacter.h"
#include "Components/InventoryComponent.h"
#include "Components/QuestComponent.h"
#include "Components/ResonanceComponent.h"
#include "Components/SkillComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/PlaceholderVisuals.h"
#include "Data/AetherboundDataSubsystem.h"
#include "TimerManager.h"

AFarmPlot::AFarmPlot()
{
	CropMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CropMesh"));
	CropMesh->SetupAttachment(RootComponent);
	CropMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AFarmPlot::BeginPlay()
{
	Super::BeginPlay();
	GetWorldTimerManager().SetTimer(GrowTimer, this, &AFarmPlot::Grow, 1.f, true);
	UpdateCropVisual();
}

void AFarmPlot::Grow()
{
	if (bPlanted && Growth < GrowTime)
	{
		Growth += ResonanceComp->GetMultiplier(EAetherAffinity::Water);
		UpdateCropVisual();
	}
}

int32 AFarmPlot::GetYield() const
{
	const float Multiplier = ResonanceComp->GetMultiplier(EAetherAffinity::Water) * (ResonanceComp->HasHybrid(EHybridResonance::Growth) ? 2.f : 1.f);
	return FMath::Max(1, FMath::RoundToInt32(BaseYield * Multiplier));
}

void AFarmPlot::UpdateCropVisual()
{
	CropMesh->SetVisibility(bPlanted);
	if (bPlanted)
	{
		const float Fraction = FMath::Clamp(Growth / GrowTime, 0.f, 1.f);
		const float Height = FMath::Lerp(15.f, 100.f, Fraction);
		PlaceholderVisuals::Apply(CropMesh, EPlaceholderShape::Cone, FVector(110.f, 110.f, Height),
			IsReady() ? FLinearColor(0.7f, 0.05f, 0.25f) : FLinearColor(0.1f, 0.45f, 0.08f));
		CropMesh->SetRelativeLocation(FVector(0.f, 0.f, 25.f + Height * 0.5f));
	}
}

FText AFarmPlot::GetInteractionPrompt_Implementation(AAetherboundCharacter* Player) const
{
	if (!bPlanted)
	{
		const bool bHasSeed = Player && Player->InventoryComp->HasItem(SeedItem, 1);
		return FText::FromString(bHasSeed ? TEXT("Plant Berry Seed") : TEXT("Farm Plot (needs a Berry Seed)"));
	}
	if (IsReady())
	{
		return FText::FromString(FString::Printf(TEXT("Harvest (x%d)"), GetYield()));
	}
	return FText::FromString(FString::Printf(TEXT("Growing... %.0f%%"), 100.f * Growth / GrowTime));
}

void AFarmPlot::Interact_Implementation(AAetherboundCharacter* Player)
{
	if (!Player)
	{
		return;
	}

	if (!bPlanted)
	{
		if (Player->InventoryComp->RemoveItem(SeedItem, 1))
		{
			bPlanted = true;
			Growth = 0.f;
			Player->SkillComp->AddXP(ESkillType::Farming, 5.f);
			UpdateCropVisual();
		}
		return;
	}

	if (IsReady())
	{
		if (!Player->GiveGatheredItem(CropItem, GetYield()))
		{
			return; // Inventory full: leave the crop.
		}
		Player->GiveGatheredItem(SeedItem, FMath::RandRange(1, 2));
		Player->SkillComp->AddXP(ESkillType::Farming, HarvestXP);
		bPlanted = false;
		Growth = 0.f;
		UpdateCropVisual();
	}
}

void AFarmPlot::WriteSave(FSavedStructure& Data) const
{
	Super::WriteSave(Data);
	Data.CropGrowth = bPlanted ? Growth : -1.f;
}

void AFarmPlot::ReadSave(const FSavedStructure& Data)
{
	Super::ReadSave(Data);
	bPlanted = Data.CropGrowth >= 0.f;
	Growth = FMath::Max(Data.CropGrowth, 0.f);
	UpdateCropVisual();
}
