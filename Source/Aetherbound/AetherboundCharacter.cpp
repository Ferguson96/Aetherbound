#include "AetherboundCharacter.h"
#include "Components/SurvivalComponent.h"
#include "Interfaces/AetherkinInterface.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"

AAetherboundCharacter::AAetherboundCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	SurvivalComp = CreateDefaultSubobject<USurvivalComponent>(TEXT("SurvivalComp"));
}

void AAetherboundCharacter::BeginPlay()
{
	Super::BeginPlay();
}

void AAetherboundCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AAetherboundCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis("MoveForward", this, &AAetherboundCharacter::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight", this, &AAetherboundCharacter::MoveRight);
	PlayerInputComponent->BindAction("Sprint", IE_Pressed, this, &AAetherboundCharacter::StartSprint);
	PlayerInputComponent->BindAction("Sprint", IE_Released, this, &AAetherboundCharacter::StopSprint);
	PlayerInputComponent->BindAction("Capture", IE_Pressed, this, &AAetherboundCharacter::AttemptCapture);
}

void AAetherboundCharacter::MoveForward(float Value)
{
	if (Controller && Value != 0.f)
	{
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);
		const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		AddMovementInput(Direction, Value);
	}
}

void AAetherboundCharacter::MoveRight(float Value)
{
	if (Controller && Value != 0.f)
	{
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);
		const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
		AddMovementInput(Direction, Value);
	}
}

void AAetherboundCharacter::StartSprint()
{
	if (SurvivalComp && SurvivalComp->HasEnoughStamina(5.f))
	{
		bIsSprinting = true;
		GetCharacterMovement()->MaxWalkSpeed = 900.f;
	}
}

void AAetherboundCharacter::StopSprint()
{
	bIsSprinting = false;
	GetCharacterMovement()->MaxWalkSpeed = 600.f;
}

void AAetherboundCharacter::AttemptCapture()
{
	if (bSuccess)
{
	SurvivalComp->AddStamina(-15.f);

	AAetherkinBase* Captured = Cast<AAetherkinBase>(Hit.GetActor());
	if (Captured && PartyComp)
	{
		PartyComp->AddAetherkin(Captured);
		// Optional: hide or disable the world actor
		Captured->SetActorHiddenInGame(true);
		Captured->SetActorEnableCollision(false);
	}
}

	FVector Start = GetActorLocation() + FVector(0, 0, 50.f);
	FVector End = Start + (GetActorForwardVector() * CaptureRange);

	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(this);

	FHitResult Hit;
	bool bHit = UKismetSystemLibrary::SphereTraceSingle(
		this,
		Start,
		End,
		80.f,
		UEngineTypes::ConvertToTraceType(ECC_Pawn),
		false,
		IgnoredActors,
		EDrawDebugTrace::None,
		Hit,
		true
	);

	if (bHit && Hit.GetActor())
	{
		if (Hit.GetActor()->GetClass()->ImplementsInterface(UAetherkinInterface::StaticClass()))
		{
			bool bSuccess = IAetherkinInterface::Execute_TryCapture(Hit.GetActor(), this, BaseCapturePower);

			if (bSuccess)
			{
				SurvivalComp->AddStamina(-15.f);
				// TODO: Add to player inventory / party later
			}
		}
	}
}
InventoryComp = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComp"));
PartyComp = CreateDefaultSubobject<UPartyComponent>(TEXT("PartyComp"));