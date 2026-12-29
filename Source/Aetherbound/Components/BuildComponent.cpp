#include "Components/BuildComponent.h"
#include "AetherboundCharacter.h"
#include "Building/BuildableStructure.h"
#include "Components/InventoryComponent.h"
#include "Components/QuestComponent.h"
#include "Components/SkillComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/PlaceholderVisuals.h"
#include "Data/AetherboundDataSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

UBuildComponent::UBuildComponent()
{
	// Ticks only while placing, to move the ghost.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

FString UBuildComponent::GetBlockReason(FName BuildableID) const
{
	const AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner());
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	const FBuildableRow* Definition = Data ? Data->FindBuildable(BuildableID) : nullptr;
	if (!Player || !Definition)
	{
		return TEXT("Unknown structure");
	}
	if (Player->SkillComp->GetLevel(ESkillType::Building) < Definition->RequiredLevel)
	{
		return FString::Printf(TEXT("Needs Building %d"), Definition->RequiredLevel);
	}
	if (!Player->InventoryComp->HasItems(Definition->Cost))
	{
		return TEXT("Missing materials");
	}
	return FString();
}

bool UBuildComponent::BeginPlacing(FName BuildableID)
{
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner());
	if (!Player)
	{
		return false;
	}
	const FString Reason = GetBlockReason(BuildableID);
	if (!Reason.IsEmpty())
	{
		Player->ShowMessage(Reason, FLinearColor::Yellow);
		return false;
	}

	StopPlacing();
	PlacingID = BuildableID;
	bGhostValid = false;

	const FBuildableRow* Definition = UAetherboundDataSubsystem::Get(this)->FindBuildable(BuildableID);
	GhostMesh = NewObject<UStaticMeshComponent>(Player);
	GhostMesh->SetUsingAbsoluteLocation(true);
	GhostMesh->SetUsingAbsoluteRotation(true);
	GhostMesh->SetUsingAbsoluteScale(true);
	GhostMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GhostMesh->SetCastShadow(false);
	GhostMesh->SetupAttachment(Player->GetRootComponent());
	GhostMesh->RegisterComponent();
	PlaceholderVisuals::Apply(GhostMesh, Definition->PlaceholderShape, Definition->Size, FLinearColor::Red);

	SetComponentTickEnabled(true);
	return true;
}

void UBuildComponent::StopPlacing()
{
	PlacingID = FName();
	SetComponentTickEnabled(false);
	if (GhostMesh)
	{
		GhostMesh->DestroyComponent();
		GhostMesh = nullptr;
	}
}

void UBuildComponent::RotateGhost()
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	const FBuildableRow* Definition = Data ? Data->FindBuildable(PlacingID) : nullptr;
	if (Definition)
	{
		GhostYaw = FMath::Fmod(GhostYaw + (Definition->bSnapToGrid ? 90.f : 45.f), 360.f);
	}
}

bool UBuildComponent::TraceView(FHitResult& OutHit) const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const APlayerController* PC = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	if (!PC)
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AetherBuildTrace), false, OwnerPawn);
	return GetWorld()->LineTraceSingleByChannel(OutHit, ViewLocation, ViewLocation + ViewRotation.Vector() * (BuildRange + 600.f), ECC_Visibility, Params);
}

void UBuildComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	const FBuildableRow* Definition = Data ? Data->FindBuildable(PlacingID) : nullptr;
	if (!Definition || !GhostMesh)
	{
		return;
	}

	FHitResult Hit;
	const bool bHit = TraceView(Hit);
	GhostMesh->SetVisibility(bHit);
	bGhostValid = false;
	if (!bHit)
	{
		return;
	}

	GhostLocation = Hit.ImpactPoint;
	float Yaw = GhostYaw;
	if (Definition->bSnapToGrid)
	{
		GhostLocation.X = FMath::GridSnap(GhostLocation.X, static_cast<double>(GridSize));
		GhostLocation.Y = FMath::GridSnap(GhostLocation.Y, static_cast<double>(GridSize));
		Yaw = FMath::GridSnap(GhostYaw, 90.f);
	}

	GhostMesh->SetWorldLocationAndRotation(GhostLocation + FVector(0.f, 0.f, Definition->Size.Z * 0.5f), FRotator(0.f, Yaw, 0.f));
	bGhostValid = IsPlacementValid(*Definition, Hit);
	PlaceholderVisuals::SetColor(GhostMesh, bGhostValid ? FLinearColor(0.05f, 0.8f, 0.1f) : FLinearColor(0.8f, 0.05f, 0.05f));
}

bool UBuildComponent::IsPlacementValid(const FBuildableRow& Definition, const FHitResult& Hit) const
{
	if (Hit.ImpactNormal.Z < 0.7f || FVector::Dist(GetOwner()->GetActorLocation(), GhostLocation) > BuildRange)
	{
		return false;
	}

	// Shrink the box a little so pieces may touch, and lift it off the ground it stands on.
	const FVector Extent(FMath::Max(Definition.Size.X * 0.5 - 12.0, 1.0), FMath::Max(Definition.Size.Y * 0.5 - 12.0, 1.0), FMath::Max(Definition.Size.Z * 0.5 - 6.0, 1.0));
	const FVector Center = GhostLocation + FVector(0.f, 0.f, Definition.Size.Z * 0.5f + 5.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AetherBuildOverlap), false);
	return !GetWorld()->OverlapBlockingTestByChannel(Center, GhostMesh->GetComponentQuat(), ECC_Pawn, FCollisionShape::MakeBox(Extent), Params);
}

bool UBuildComponent::ConfirmPlacement()
{
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner());
	if (!Player || !IsPlacing())
	{
		return false;
	}
	if (!bGhostValid)
	{
		Player->ShowMessage(TEXT("Can't build there."), FLinearColor::Yellow);
		return false;
	}

	const FName BuildableID = PlacingID;
	const FBuildableRow* Definition = UAetherboundDataSubsystem::Get(this)->FindBuildable(BuildableID);
	if (!Definition || !Player->InventoryComp->HasItems(Definition->Cost))
	{
		StopPlacing();
		return false;
	}

	const FTransform Transform(GhostMesh->GetComponentRotation(), GhostLocation);
	if (!SpawnStructure(GetWorld(), BuildableID, Transform))
	{
		return false;
	}
	Player->InventoryComp->RemoveItems(Definition->Cost);
	Player->SkillComp->AddXP(ESkillType::Building, Definition->XP);
	Player->QuestComp->NotifyEvent(EQuestObjectiveType::BuildStructure, BuildableID, 1);

	bGhostValid = false; // Re-checked next tick, so a double click can't stack two.
	if (!GetBlockReason(BuildableID).IsEmpty())
	{
		StopPlacing();
	}
	return true;
}

ABuildableStructure* UBuildComponent::SpawnStructure(UWorld* World, FName BuildableID, const FTransform& Transform)
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(World);
	const FBuildableRow* Definition = Data ? Data->FindBuildable(BuildableID) : nullptr;
	if (!Definition)
	{
		return nullptr;
	}

	UClass* StructureClass = Definition->StructureClass ? Definition->StructureClass.Get() : ABuildableStructure::StaticClass();
	ABuildableStructure* Structure = World->SpawnActorDeferred<ABuildableStructure>(StructureClass, Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Structure)
	{
		Structure->InitStructure(BuildableID);
		Structure->FinishSpawning(Transform);
	}
	return Structure;
}

ABuildableStructure* UBuildComponent::GetAimedStructure() const
{
	FHitResult Hit;
	if (!TraceView(Hit) || FVector::Dist(GetOwner()->GetActorLocation(), Hit.ImpactPoint) > BuildRange)
	{
		return nullptr;
	}
	return Cast<ABuildableStructure>(Hit.GetActor());
}

bool UBuildComponent::RepairAimed()
{
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner());
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	ABuildableStructure* Structure = GetAimedStructure();
	const FBuildableRow* Definition = Data && Structure ? Data->FindBuildable(Structure->BuildableID) : nullptr;
	if (!Player || !Definition || Structure->CurrentHealth >= Structure->MaxHealth)
	{
		return false;
	}

	const float DamageFraction = 1.f - Structure->CurrentHealth / Structure->MaxHealth;
	TArray<FItemAmount> Price;
	for (const FItemAmount& Cost : Definition->Cost)
	{
		const int32 Amount = FMath::RoundToInt32(Cost.Quantity * 0.5f * DamageFraction);
		if (Amount > 0)
		{
			Price.Add(FItemAmount(Cost.ItemID, Amount));
		}
	}
	if (!Player->InventoryComp->RemoveItems(Price))
	{
		Player->ShowMessage(TEXT("Missing materials to repair."), FLinearColor::Yellow);
		return false;
	}

	Structure->RepairFully();
	Player->ShowMessage(FString::Printf(TEXT("Repaired %s"), *Structure->GetStructureName()), FLinearColor::Green);
	return true;
}

bool UBuildComponent::DemolishAimed()
{
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner());
	ABuildableStructure* Structure = GetAimedStructure();
	if (!Player || !Structure)
	{
		return false;
	}
	FString Reason;
	if (!Structure->CanDemolish(Reason))
	{
		Player->ShowMessage(Reason, FLinearColor::Yellow);
		return false;
	}

	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	if (const FBuildableRow* Definition = Data->FindBuildable(Structure->BuildableID))
	{
		for (const FItemAmount& Cost : Definition->Cost)
		{
			Player->InventoryComp->AddItem(Cost.ItemID, Cost.Quantity / 2);
		}
	}
	Player->ShowMessage(FString::Printf(TEXT("Demolished %s"), *Structure->GetStructureName()), FLinearColor::White);
	Structure->Destroy();
	return true;
}
