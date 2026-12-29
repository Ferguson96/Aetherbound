# Aetherbound — Technical Handoff

_Last updated: 2026-12-29. Keep this file and [CHANGELOG.md](../CHANGELOG.md) current whenever a system is added._

**Status:** first pass of every core system is written. It has been checked with a C++ compiler against mock Unreal headers, but **not yet compiled or played in Unreal 5.9**. Expect some build fixes and balancing.

## Source layout
```
Source/Aetherbound/
  AetherboundCharacter   Player: owns the components, input, menus, capture
  AetherkinTypes         Affinities, states, stats, stored Aetherkin, affinity rules
  AI/          AetherkinAIController     Patrol, fight, follow, stay
  Building/    BuildableStructure        Base for anything built; Earth repair and defence
               CraftingStation, FarmPlot, StorageChest, GateStructure, BedrollStructure
  Components/  Survival, Inventory, Party, Skill, Combat, Interaction, Crafting, Build, Quest (player)
               ResonanceComponent        On every structure and on the player
  Core/        Game mode, player controller, placeholder visuals
  Creatures/   AetherkinBase
  Data/        Row types, built-in content (AetherboundDataSubsystem), project settings
  Debug/       Ab* console commands
  Interfaces/  AetherkinInterface, InteractableInterface
  Items/       CaptureDevice (older world-actor version; snares are now inventory items)
  Save/        Save data and subsystem
  Systems/     AetherboundRaidSubsystem
  UI/          AetherboundHUD
  World/       ResourceNode, AetherkinSpawner
```

## How the systems connect
- **Data:** everything looks items, recipes, buildables and quests up by ID in `UAetherboundDataSubsystem`. Add built-in content there, or in DataTables.
- **Aetherkin:** `Wild → Weakened → Captured → Bonded` (data in `UPartyComponent`) `↔ Active` (summoned actor).
- **Resonance:** `UResonanceComponent` scans once a second for `Active` Aetherkin within 1000 units. Strength is 1 each, plus 10% per bond level and 25% per evolution, times 2% per Resonance skill level. Multiplier is 1 + 0.5 x strength, at most x3.
- **Quests:** systems report to `UQuestComponent::NotifyEvent`. Prerequisites start the next quest automatically.
- **Rewards:** `GiveGatheredItem`, `GrantCraftRewards` and `HandleAetherkinDefeated` hand out items, XP and quest credit.
- **UI:** the HUD only reads state. Components also expose events for a future UMG version.

See [Systems/](Systems/) for the rules and numbers of each system.

## Conventions
- Components over monolithic classes; no ticking unless needed (timers instead).
- Call interface functions as `IAetherkinInterface::Execute_X(Obj, ...)`, never `Obj->X()`.
- Don't name locals or parameters after class members (Unreal treats it as an error).
- Unreal vectors are `double`; cast when mixing with `float` in `FMath` calls.
- New save data: add a field to `UAetherboundSaveGame`, and bump `CurrentVersion` if old saves can't cope.

## Known limitations
- Single-player only, by decision (2026-12-29); nothing is replicated.
- One save slot, and a save only loads on the map it was made on. Resource nodes and wild Aetherkin aren't saved, and companions load as resting.
- Raiders walk to the nearest structure; they have no tactics. A chest destroyed in a raid loses its contents.
- Raids in progress, open gates and weakened wild Aetherkin aren't saved.
- Placeholder shapes load from `/Engine/BasicShapes` by path, which may be missing in packaged builds. Real art replaces them.
- The HUD is functional, not pretty, and menus have no gamepad support.
- Evolution changes size and stats only, not the model.
