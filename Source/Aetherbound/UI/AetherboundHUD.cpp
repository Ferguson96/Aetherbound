#include "UI/AetherboundHUD.h"
#include "AetherboundCharacter.h"
#include "Building/CraftingStation.h"
#include "Building/StorageChest.h"
#include "Components/BuildComponent.h"
#include "Components/CombatComponent.h"
#include "Components/CraftingComponent.h"
#include "Components/InteractionComponent.h"
#include "Components/InventoryComponent.h"
#include "Components/PartyComponent.h"
#include "Components/QuestComponent.h"
#include "Components/ResonanceComponent.h"
#include "Components/SkillComponent.h"
#include "Components/SurvivalComponent.h"
#include "Creatures/AetherkinBase.h"
#include "Data/AetherboundDataSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Systems/AetherboundRaidSubsystem.h"

static const FLinearColor HudPanelColor(0.f, 0.f, 0.f, 0.55f);
static const FLinearColor HudDimColor(0.6f, 0.6f, 0.6f);
static constexpr float HudLine = 20.f;

struct FHudMenuLine
{
	FString Text;
	FLinearColor Color;
};

static FString DescribeItems(const TArray<FItemAmount>& Items, const UAetherboundDataSubsystem& Data)
{
	TArray<FString> Parts;
	for (const FItemAmount& Item : Items)
	{
		Parts.Add(FString::Printf(TEXT("%d %s"), Item.Quantity, *Data.GetItemName(Item.ItemID)));
	}
	return FString::Join(Parts, TEXT(", "));
}

void AAetherboundHUD::DrawHUD()
{
	Super::DrawHUD();

	const AAetherboundCharacter* Player = Cast<AAetherboundCharacter>(GetOwningPawn());
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	if (!Canvas || !Player || !Data)
	{
		return;
	}
	UIScale = FMath::Max(Canvas->SizeY / 1080.f, 0.75f);

	DrawAetherkinLabels(*Player);
	DrawStructureHealth(*Player);
	DrawRaid();
	DrawSurvival(*Player);
	DrawParty(*Player);
	DrawQuests(*Player, *Data);
	DrawMessages(*Player);
	DrawMenu(*Player, *Data);

	const float PromptY = Canvas->SizeY * 0.72f;
	if (Player->BuildComp->IsPlacing())
	{
		DrawCentered(TEXT("[LMB] Place   [R] Rotate   [X] Demolish aimed   [RMB] Cancel"), PromptY, FLinearColor::White);
	}
	else
	{
		const FText Prompt = Player->InteractionComp->GetPrompt();
		if (!Prompt.IsEmpty())
		{
			DrawCentered(FString::Printf(TEXT("[E] %s"), *Prompt.ToString()), PromptY, FLinearColor::White);
		}
	}

	if (Player->IsDebugOverlayEnabled())
	{
		DrawDebug(*Player);
	}
}

void AAetherboundHUD::DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color)
{
	UFont* Font = GEngine->GetMediumFont();
	DrawText(Text, FLinearColor::Black, X + 1.f, Y + 1.f, Font, UIScale);
	DrawText(Text, Color, X, Y, Font, UIScale);
}

void AAetherboundHUD::DrawCentered(const FString& Text, float Y, const FLinearColor& Color)
{
	float Width = 0.f;
	float Height = 0.f;
	GetTextSize(Text, Width, Height, GEngine->GetMediumFont(), UIScale);
	DrawLabel(Text, (Canvas->SizeX - Width) * 0.5f, Y, Color);
}

void AAetherboundHUD::DrawBar(float X, float Y, float Width, float Fraction, const FLinearColor& Color, const FString& Label)
{
	const float Height = 18.f * UIScale;
	DrawRect(HudPanelColor, X, Y, Width, Height);
	DrawRect(Color, X + 2.f, Y + 2.f, (Width - 4.f) * FMath::Clamp(Fraction, 0.f, 1.f), Height - 4.f);
	DrawLabel(Label, X + 6.f, Y + 1.f);
}

void AAetherboundHUD::DrawSurvival(const AAetherboundCharacter& Player)
{
	const USurvivalComponent& Survival = *Player.SurvivalComp;
	const float X = 24.f * UIScale;
	const float Width = 260.f * UIScale;
	const float Step = 22.f * UIScale;
	float Y = Canvas->SizeY - 24.f * UIScale - Step * 5.f;

	DrawBar(X, Y, Width, Survival.GetHealthPercent(), FLinearColor(0.7f, 0.05f, 0.05f), FString::Printf(TEXT("Health %.0f"), Survival.CurrentHealth));
	DrawBar(X, Y += Step, Width, Survival.GetStaminaPercent(), FLinearColor(0.75f, 0.6f, 0.05f), FString::Printf(TEXT("Stamina %.0f"), Survival.CurrentStamina));
	DrawBar(X, Y += Step, Width, Survival.GetHungerPercent(), FLinearColor(0.6f, 0.3f, 0.05f), FString::Printf(TEXT("Hunger %.0f"), Survival.CurrentHunger));
	DrawBar(X, Y += Step, Width, Survival.GetThirstPercent(), FLinearColor(0.05f, 0.3f, 0.75f), FString::Printf(TEXT("Thirst %.0f"), Survival.CurrentThirst));

	const UInventoryComponent& Inventory = *Player.InventoryComp;
	const UAetherboundDataSubsystem* Data = UAetherboundDataSubsystem::Get(this);
	const FString Tool = Inventory.EquippedTool.IsNone() ? TEXT("Fists") : Data->GetItemName(Inventory.EquippedTool);
	const FString Device = Inventory.EquippedDevice.IsNone() ? TEXT("no snare")
		: FString::Printf(TEXT("%s x%d"), *Data->GetItemName(Inventory.EquippedDevice), Inventory.GetItemCount(Inventory.EquippedDevice));
	DrawLabel(FString::Printf(TEXT("%s (%.0f dmg) | %s"), *Tool, Player.CombatComp->GetAttackDamage(), *Device), X, Y + Step);
}

void AAetherboundHUD::DrawParty(const AAetherboundCharacter& Player)
{
	const UPartyComponent& PartyComponent = *Player.PartyComp;
	const float Width = 400.f * UIScale;
	const float Step = 22.f * UIScale;
	const float X = Canvas->SizeX - Width - 24.f * UIScale;
	float Y = Canvas->SizeY - 24.f * UIScale - Step * PartyComponent.GetPartySize();

	for (int32 i = 0; i < PartyComponent.GetPartySize(); ++i)
	{
		const FStoredAetherkin& Member = PartyComponent.Party[i];
		const AAetherkinBase* Summoned = PartyComponent.GetSummonedActor(i);
		const FAetherkinStats& Stats = Summoned ? Summoned->Stats : Member.Stats;
		const TCHAR* Status = !Summoned ? TEXT("resting") : Summoned->bStaying ? TEXT("staying") : TEXT("following");
		DrawBar(X, Y, Width, Stats.MaxHealth > 0.f ? Stats.CurrentHealth / Stats.MaxHealth : 0.f, AetherAffinity::GetColor(Member.Affinity),
			FString::Printf(TEXT("%d %s Lv %d  Bond %d  %s"), i + 1, *Member.GetFullName(), Stats.Level, Member.GetBondLevel(), Status));
		Y += Step;
	}
}

void AAetherboundHUD::DrawQuests(const AAetherboundCharacter& Player, const UAetherboundDataSubsystem& Data)
{
	const float X = Canvas->SizeX - 384.f * UIScale;
	float Y = 24.f * UIScale;
	for (const FQuestProgress& Progress : Player.QuestComp->GetActiveQuests())
	{
		const FQuestRow* Quest = Data.FindQuest(Progress.QuestID);
		if (!Quest)
		{
			continue;
		}
		DrawLabel(Quest->Title.ToString(), X, Y, FLinearColor(1.f, 0.8f, 0.2f));
		Y += HudLine * UIScale;
		for (int32 i = 0; i < Quest->Objectives.Num() && i < Progress.Counts.Num(); ++i)
		{
			const FQuestObjective& Objective = Quest->Objectives[i];
			const bool bDone = Progress.Counts[i] >= Objective.Count;
			DrawLabel(FString::Printf(TEXT("  %s  %d/%d"), *Objective.Description.ToString(), Progress.Counts[i], Objective.Count), X, Y, bDone ? FLinearColor::Green : FLinearColor::White);
			Y += HudLine * UIScale;
		}
		Y += 8.f * UIScale;
	}
}

void AAetherboundHUD::DrawMessages(const AAetherboundCharacter& Player)
{
	const FString Aura = Player.ResonanceComp->Describe();
	if (!Aura.IsEmpty())
	{
		DrawLabel(FString::Printf(TEXT("Your resonance: %s"), *Aura), 24.f * UIScale, 24.f * UIScale, FLinearColor(0.4f, 0.9f, 1.f));
	}

	const float Now = GetWorld()->GetTimeSeconds();
	float Y = Canvas->SizeY * 0.12f;
	for (const FPlayerMessage& Message : Player.GetMessages())
	{
		if (Message.ExpireTime > Now)
		{
			DrawCentered(Message.Text, Y, Message.Color);
			Y += HudLine * UIScale;
		}
	}
}

void AAetherboundHUD::DrawAetherkinLabels(const AAetherboundCharacter& Player)
{
	for (TActorIterator<AAetherkinBase> It(GetWorld()); It; ++It)
	{
		const AAetherkinBase* Aetherkin = *It;
		if (!Aetherkin->IsInWild() || Aetherkin->IsDefeated() || Player.GetDistanceTo(Aetherkin) > 2500.f)
		{
			continue;
		}

		const FVector Screen = Project(Aetherkin->GetActorLocation() + FVector(0.f, 0.f, 90.f));
		if (Screen.Z <= 0.f)
		{
			continue; // Behind the camera.
		}

		const bool bWeakened = Aetherkin->CurrentState == EAetherkinState::Weakened;
		const float Width = 180.f * UIScale;
		DrawBar(Screen.X - Width * 0.5f, Screen.Y, Width, Aetherkin->GetHealthPercent(), bWeakened ? FLinearColor(0.8f, 0.5f, 0.f) : FLinearColor(0.6f, 0.05f, 0.05f),
			FString::Printf(TEXT("%s Lv %d"), *Aetherkin->GetAetherkinName(), Aetherkin->Stats.Level));
		if (bWeakened)
		{
			DrawLabel(TEXT("[F] Capture"), Screen.X - Width * 0.5f, Screen.Y + HudLine * UIScale, FLinearColor::Yellow);
		}
	}
}

void AAetherboundHUD::DrawStructureHealth(const AAetherboundCharacter& Player)
{
	for (TActorIterator<ABuildableStructure> It(GetWorld()); It; ++It)
	{
		const ABuildableStructure* Structure = *It;
		if (Structure->CurrentHealth >= Structure->MaxHealth || Player.GetDistanceTo(Structure) > 1500.f)
		{
			continue;
		}
		const FVector Screen = Project(Structure->GetActorLocation() + FVector(0.f, 0.f, 120.f));
		if (Screen.Z > 0.f)
		{
			const float Width = 150.f * UIScale;
			DrawBar(Screen.X - Width * 0.5f, Screen.Y, Width, Structure->CurrentHealth / Structure->MaxHealth, FLinearColor(0.45f, 0.45f, 0.5f), TEXT("[T] Repair"));
		}
	}
}

void AAetherboundHUD::DrawRaid()
{
	const UAetherboundRaidSubsystem* Raids = GetWorld()->GetSubsystem<UAetherboundRaidSubsystem>();
	if (Raids && Raids->IsRaidActive())
	{
		DrawCentered(FString::Printf(TEXT("RAID - %d left"), Raids->GetRaidersLeft()), Canvas->SizeY * 0.07f, FLinearColor::Red);
	}
}

void AAetherboundHUD::DrawMenu(const AAetherboundCharacter& Player, const UAetherboundDataSubsystem& Data)
{
	const EPlayerMenu Menu = Player.GetOpenMenu();
	if (Menu == EPlayerMenu::None)
	{
		return;
	}

	TArray<FHudMenuLine> Lines;
	FString Title;

	if (Menu == EPlayerMenu::Inventory)
	{
		const UInventoryComponent& Inventory = *Player.InventoryComp;
		Title = FString::Printf(TEXT("Inventory (%d/%d) - number key to use or equip"), Inventory.Slots.Num(), Inventory.MaxSlots);
		for (const FInventorySlot& Slot : Inventory.Slots)
		{
			const bool bEquipped = Slot.ItemID == Inventory.EquippedTool || Slot.ItemID == Inventory.EquippedDevice;
			const FItemRow* Item = Data.FindItem(Slot.ItemID);
			const bool bUsable = Item && Item->Type != EItemType::Resource;
			Lines.Add({ FString::Printf(TEXT("%s x%d%s"), *Data.GetItemName(Slot.ItemID), Slot.Quantity, bEquipped ? TEXT("  [equipped]") : TEXT("")),
				bEquipped ? FLinearColor::Green : bUsable ? FLinearColor::White : HudDimColor });
		}
	}
	else if (Menu == EPlayerMenu::Crafting)
	{
		const ACraftingStation* Station = Player.GetMenuStation();
		Title = Station ? FString::Printf(TEXT("%s - x%.2f speed"), *Station->GetStructureName(), Station->GetSpeedMultiplier()) : FString(TEXT("Hand Crafting"));
		for (const FName RecipeID : Player.CraftingComp->GetRecipesFor(Station))
		{
			const FRecipeRow* Recipe = Data.FindRecipe(RecipeID);
			const FString Reason = Player.CraftingComp->GetBlockReason(RecipeID, Station);
			FString Text = FString::Printf(TEXT("%s x%d  <-  %s"), *Data.GetItemName(Recipe->Output.ItemID), Recipe->Output.Quantity, *DescribeItems(Recipe->Ingredients, Data));
			if (!Reason.IsEmpty())
			{
				Text += FString::Printf(TEXT("  (%s)"), *Reason);
			}
			Lines.Add({ Text, Reason.IsEmpty() ? FLinearColor::White : HudDimColor });
		}
	}
	else if (Menu == EPlayerMenu::Storage)
	{
		const AStorageChest* Chest = Player.GetMenuChest();
		Title = TEXT("Storage - number key to take, E to store all resources");
		if (Chest)
		{
			for (const FInventorySlot& Slot : Chest->StorageComp->Slots)
			{
				Lines.Add({ FString::Printf(TEXT("%s x%d"), *Data.GetItemName(Slot.ItemID), Slot.Quantity), FLinearColor::White });
			}
		}
	}
	else
	{
		Title = TEXT("Build");
		for (const TPair<FName, FBuildableRow>& Pair : Data.GetBuildables())
		{
			const FString Reason = Player.BuildComp->GetBlockReason(Pair.Key);
			FString Text = FString::Printf(TEXT("%s  <-  %s"), *Pair.Value.DisplayName.ToString(), *DescribeItems(Pair.Value.Cost, Data));
			if (!Reason.IsEmpty())
			{
				Text += FString::Printf(TEXT("  (%s)"), *Reason);
			}
			Lines.Add({ Text, Reason.IsEmpty() ? FLinearColor::White : HudDimColor });
		}
	}

	const float X = 24.f * UIScale;
	const float Width = 640.f * UIScale;
	const float Step = HudLine * UIScale;
	float Y = 120.f * UIScale;
	DrawRect(HudPanelColor, X - 10.f, Y - 10.f, Width, Step * (AAetherboundCharacter::MenuPageSize + 5) + 20.f);

	DrawLabel(Title, X, Y, FLinearColor(1.f, 0.8f, 0.2f));
	Y += Step * 1.5f;

	const int32 First = Player.GetMenuPage() * AAetherboundCharacter::MenuPageSize;
	for (int32 i = First; i < Lines.Num() && i < First + AAetherboundCharacter::MenuPageSize; ++i)
	{
		DrawLabel(FString::Printf(TEXT("%d. %s"), i - First + 1, *Lines[i].Text), X, Y, Lines[i].Color);
		Y += Step;
	}
	if (Lines.Num() == 0)
	{
		DrawLabel(TEXT("Nothing here yet."), X, Y, HudDimColor);
		Y += Step;
	}
	if (Lines.Num() > AAetherboundCharacter::MenuPageSize)
	{
		DrawLabel(FString::Printf(TEXT("Page %d/%d (mouse wheel)"), Player.GetMenuPage() + 1, (Lines.Num() - 1) / AAetherboundCharacter::MenuPageSize + 1), X, Y, HudDimColor);
		Y += Step;
	}

	const ACraftingStation* Station = Menu == EPlayerMenu::Crafting ? Player.GetMenuStation() : nullptr;
	if (Station && Station->GetQueue().Num() > 0)
	{
		const FRecipeRow* Current = Data.FindRecipe(Station->GetQueue()[0].RecipeID);
		DrawBar(X, Y + Step * 0.5f, Width * 0.6f, Station->GetCurrentProgress(), FLinearColor(0.8f, 0.35f, 0.05f),
			FString::Printf(TEXT("%s (%d in queue)"), Current ? *Data.GetItemName(Current->Output.ItemID) : TEXT("?"), Station->GetQueue().Num()));
	}
}

void AAetherboundHUD::DrawDebug(const AAetherboundCharacter& Player)
{
	const float X = Canvas->SizeX * 0.42f;
	float Y = Canvas->SizeY * 0.3f;
	const UEnum* SkillEnum = StaticEnum<ESkillType>();
	for (int32 i = 0; i < SkillEnum->NumEnums() - 1; ++i)
	{
		const ESkillType Skill = static_cast<ESkillType>(SkillEnum->GetValueByIndex(i));
		DrawLabel(FString::Printf(TEXT("%s %d  (%.0f XP, x%.2f)"), *USkillComponent::GetSkillName(Skill), Player.SkillComp->GetLevel(Skill),
			Player.SkillComp->GetXP(Skill), Player.SkillComp->GetXPMultiplier(Skill)), X, Y, FLinearColor(0.4f, 0.9f, 1.f));
		Y += HudLine * UIScale;
	}
}
