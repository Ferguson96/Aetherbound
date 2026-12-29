#include "Save/AetherboundSaveSubsystem.h"
#include "Aetherbound.h"
#include "AetherboundCharacter.h"
#include "Building/BuildableStructure.h"
#include "Components/BuildComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/PartyComponent.h"
#include "Components/QuestComponent.h"
#include "Components/SkillComponent.h"
#include "Components/SurvivalComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Save/AetherboundSaveGame.h"
#include "Systems/AetherboundRaidSubsystem.h"

static const TCHAR* AetherSaveSlot = TEXT("Aetherbound");

bool UAetherboundSaveSubsystem::HasSave() const
{
	return UGameplayStatics::DoesSaveGameExist(AetherSaveSlot, 0);
}

bool UAetherboundSaveSubsystem::SaveGame(AAetherboundCharacter* Player)
{
	if (!Player || Player->SurvivalComp->IsDead())
	{
		return false;
	}

	UAetherboundSaveGame* Save = Cast<UAetherboundSaveGame>(UGameplayStatics::CreateSaveGameObject(UAetherboundSaveGame::StaticClass()));
	if (!Save)
	{
		return false;
	}

	Save->SaveVersion = UAetherboundSaveGame::CurrentVersion;
	Save->MapName = UGameplayStatics::GetCurrentLevelName(Player);
	Save->PlayerTransform = Player->GetActorTransform();

	Save->bHasRespawnPoint = true;
	Save->RespawnPoint = Player->GetRespawnPoint();

	Save->Health = Player->SurvivalComp->CurrentHealth;
	Save->Hunger = Player->SurvivalComp->CurrentHunger;
	Save->Thirst = Player->SurvivalComp->CurrentThirst;
	Save->Stamina = Player->SurvivalComp->CurrentStamina;

	Save->InventorySlots = Player->InventoryComp->Slots;
	Save->EquippedTool = Player->InventoryComp->EquippedTool;
	Save->EquippedDevice = Player->InventoryComp->EquippedDevice;

	Player->PartyComp->SyncFromWorld();
	Save->Party = Player->PartyComp->Party;
	Save->SkillXP = Player->SkillComp->GetAllXP();
	Player->QuestComp->WriteSave(*Save);

	for (TActorIterator<ABuildableStructure> It(Player->GetWorld()); It; ++It)
	{
		It->WriteSave(Save->Structures.AddDefaulted_GetRef());
	}

	const bool bSaved = UGameplayStatics::SaveGameToSlot(Save, AetherSaveSlot, 0);
	UE_LOG(LogAetherbound, Log, TEXT("Save %s (%d structures)"), bSaved ? TEXT("written") : TEXT("FAILED"), Save->Structures.Num());
	return bSaved;
}

bool UAetherboundSaveSubsystem::LoadGame(AAetherboundCharacter* Player)
{
	if (!Player || !HasSave())
	{
		return false;
	}

	const UAetherboundSaveGame* Save = Cast<UAetherboundSaveGame>(UGameplayStatics::LoadGameFromSlot(AetherSaveSlot, 0));
	if (!Save || Save->SaveVersion != UAetherboundSaveGame::CurrentVersion || Save->MapName != UGameplayStatics::GetCurrentLevelName(Player))
	{
		UE_LOG(LogAetherbound, Warning, TEXT("Save is unreadable, from another version, or from another map."));
		return false;
	}

	Player->CloseMenus();
	Player->BuildComp->StopPlacing();
	Player->QuestComp->Reset();
	if (UAetherboundRaidSubsystem* Raids = Player->GetWorld()->GetSubsystem<UAetherboundRaidSubsystem>())
	{
		Raids->CancelRaid();
	}
	if (Save->bHasRespawnPoint)
	{
		Player->SetRespawnPoint(Save->RespawnPoint);
	}
	Player->PartyComp->RestoreParty(Save->Party);

	// Replace the structures. Collect first: destroying while iterating is asking for trouble.
	TArray<ABuildableStructure*> Existing;
	for (TActorIterator<ABuildableStructure> It(Player->GetWorld()); It; ++It)
	{
		Existing.Add(*It);
	}
	for (ABuildableStructure* Structure : Existing)
	{
		Structure->Destroy();
	}
	for (const FSavedStructure& Data : Save->Structures)
	{
		if (ABuildableStructure* Structure = UBuildComponent::SpawnStructure(Player->GetWorld(), Data.BuildableID, Data.Transform))
		{
			Structure->ReadSave(Data);
		}
	}

	Player->InventoryComp->RestoreInventory(Save->InventorySlots, Save->EquippedTool, Save->EquippedDevice);
	Player->SkillComp->RestoreXP(Save->SkillXP);
	Player->QuestComp->ReadSave(*Save);

	Player->Revive(Save->PlayerTransform);
	Player->SurvivalComp->RestoreValues(Save->Health, Save->Hunger, Save->Thirst, Save->Stamina);
	return true;
}
