#include "Components/InteractionComponent.h"
#include "AetherboundCharacter.h"
#include "Engine/World.h"
#include "Interfaces/InteractableInterface.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"

UInteractionComponent::UInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	GetWorld()->GetTimerManager().SetTimer(FocusTimer, this, &UInteractionComponent::UpdateFocus, 0.1f, true);
}

void UInteractionComponent::UpdateFocus()
{
	FocusedActor.Reset();
	AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwner());
	if (!Player)
	{
		return;
	}

	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldStatic));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_WorldDynamic));
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	TArray<AActor*> Ignored;
	Ignored.Add(Player);
	TArray<AActor*> Nearby;
	UKismetSystemLibrary::SphereOverlapActors(this, Player->GetActorLocation(), InteractRadius, ObjectTypes, nullptr, Ignored, Nearby);

	// Prefer what the camera points at over what's merely close.
	const FVector ViewDirection = FRotator(0.f, Player->GetControlRotation().Yaw, 0.f).Vector();
	float BestScore = -1.f;
	for (AActor* Candidate : Nearby)
	{
		if (!Candidate || !Candidate->GetClass()->ImplementsInterface(UInteractableInterface::StaticClass())
			|| IInteractableInterface::Execute_GetInteractionPrompt(Candidate, Player).IsEmpty())
		{
			continue;
		}

		const FVector ToCandidate = Candidate->GetActorLocation() - Player->GetActorLocation();
		const float Facing = FVector::DotProduct(ViewDirection, ToCandidate.GetSafeNormal2D());
		const float Closeness = 1.f - FMath::Clamp(static_cast<float>(ToCandidate.Size2D()) / (InteractRadius * 2.f), 0.f, 1.f);
		const float Score = Facing + Closeness;
		if (Score > BestScore)
		{
			BestScore = Score;
			FocusedActor = Candidate;
		}
	}
}

FText UInteractionComponent::GetPrompt() const
{
	AActor* Target = FocusedActor.Get();
	return Target ? IInteractableInterface::Execute_GetInteractionPrompt(Target, Cast<AAetherboundCharacter>(GetOwner())) : FText::GetEmpty();
}

void UInteractionComponent::TryInteract()
{
	if (AActor* Target = FocusedActor.Get())
	{
		IInteractableInterface::Execute_Interact(Target, Cast<AAetherboundCharacter>(GetOwner()));
	}
}
