#include "Building/BuildableStructure.h"
#include "AetherboundCharacter.h"
#include "Components/QuestComponent.h"
#include "Components/ResonanceComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkillComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/PlaceholderVisuals.h"
#include "Data/AetherboundDataSubsystem.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ABuildableStructure::ABuildableStructure()
{
	PrimaryActorTick.bCanEverTick = false;

	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	StructureMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StructureMesh"));
	StructureMesh->SetupAttachment(RootComponent);
	StructureMesh->SetCollisionProfileName(TEXT("BlockAll"));

	ResonanceComp = CreateDefaultSubobject<UResonanceComponent>(TEXT("ResonanceComp"));
}

const FBuildableRow* ABuildableStructure::GetDefinition() const
{
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	return Data ? Data->FindBuildable(BuildableID) : nullptr;
}

FString ABuildableStructure::GetStructureName() const
{
	const FBuildableRow* Definition = GetDefinition();
	return Definition ? Definition->DisplayName.ToString() : BuildableID.ToString();
}

void ABuildableStructure::BeginPlay()
{
	// Set up before Super so Blueprint BeginPlay sees finished values.
	if (const FBuildableRow* Definition = GetDefinition())
	{
		MaxHealth = Definition->MaxHealth;
		CurrentHealth = MaxHealth;
		FavouredAffinity = Definition->FavouredAffinity;

		if (UStaticMesh* RealMesh = Definition->Mesh.LoadSynchronous())
		{
			StructureMesh->SetStaticMesh(RealMesh);
		}
		else if (!StructureMesh->GetStaticMesh())
		{
			PlaceholderVisuals::Apply(StructureMesh, Definition->PlaceholderShape, Definition->Size, Definition->PlaceholderColor);
			StructureMesh->SetRelativeLocation(FVector(0.f, 0.f, Definition->Size.Z * 0.5f));
		}
		ClosedMeshLocation = StructureMesh->GetRelativeLocation();
	}

	Super::BeginPlay();

	ResonanceComp->OnResonanceActivated.AddDynamic(this, &ABuildableStructure::HandleResonanceActivated);
	GetWorldTimerManager().SetTimer(RepairTimer, this, &ABuildableStructure::PassiveRepair, 1.f, true);
}

void ABuildableStructure::PassiveRepair()
{
	const float Earth = ResonanceComp->GetStrength(EAetherAffinity::Earth);
	const bool bTwilight = ResonanceComp->HasHybrid(EHybridResonance::Twilight);
	if (Earth > 0.f || bTwilight)
	{
		CurrentHealth = FMath::Min(CurrentHealth + EarthRepairRate * (Earth + (bTwilight ? 1.f : 0.f)), MaxHealth);
	}
}

void ABuildableStructure::HandleResonanceActivated(EAetherAffinity Affinity)
{
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0));
	if (!Player)
	{
		return;
	}

	Player->QuestComp->NotifyEvent(EQuestObjectiveType::ActivateResonance, FName(*AetherAffinity::ToString(Affinity)), 1);

	// Only the structure's own affinity gives a message, or a big base would flood the screen.
	if (Affinity == FavouredAffinity && Affinity != EAetherAffinity::Earth)
	{
		Player->ShowMessage(FString::Printf(TEXT("%s resonates with %s!"), *GetStructureName(), *AetherAffinity::ToString(Affinity)), AetherAffinity::GetColor(Affinity));
	}
}

float ABuildableStructure::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	float Reduced = DamageAmount / ResonanceComp->GetMultiplier(EAetherAffinity::Earth);
	if (ResonanceComp->HasHybrid(EHybridResonance::Twilight))
	{
		Reduced *= 0.5f; // Twilight ward
	}
	const float ActualDamage = Super::TakeDamage(Reduced, DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage > 0.f)
	{
		CurrentHealth = FMath::Max(CurrentHealth - ActualDamage, 0.f);
		if (CurrentHealth <= 0.f)
		{
			if (AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
			{
				Player->ShowMessage(FString::Printf(TEXT("%s was destroyed!"), *GetStructureName()), FLinearColor::Red);
			}
			Destroy();
		}
	}
	return ActualDamage;
}

void ABuildableStructure::WriteSave(FSavedStructure& Data) const
{
	Data.BuildableID = BuildableID;
	Data.Transform = GetActorTransform();
	Data.Health = CurrentHealth;
}

void ABuildableStructure::ReadSave(const FSavedStructure& Data)
{
	CurrentHealth = FMath::Clamp(Data.Health, 1.f, MaxHealth);
}
