# Changelog

## 2026-12-29 — Raids, base upkeep and Aetherkin growth

Checked against mock Unreal headers only. **Not yet compiled or played in Unreal.**

### Added
- **Raids:** frenzied Aetherkin attack once the base has 8 structures, about every 12 minutes. Companions defend. Can be turned off in Project Settings > Game > Aetherbound.
- **Base upkeep:** repair (T), storage chest, gate, and a bedroll that sets the respawn point.
- **Growth:** companions level up to 30 and evolve twice (Greater, Elder).
- **Temperaments:** Shadow attacks on sight, Air and Light run when hurt, the rest fight back.
- **Player resonance:** companions near you strengthen you as well as your base.
- Twilight ward, Resonance skill effect, and `AbRaid`, `AbGrow`, `AbBond` commands.

### Changed
- Weakened Aetherkin recover after 45 seconds if they aren't captured.
- Companions told to stay guard their spot and return to it after a fight.
- The nav mesh updates while playing, so Aetherkin path around new structures.

## 2026-12-29 — Core gameplay systems

Checked with a C++ compiler against mock Unreal headers only. **Not yet compiled or played in Unreal.**

### Added
- **Combat:** player melee; affinity advantages between Aetherkin; wild ones fight back; loot and XP.
- **Items:** item definitions, consumables, equippable tools and capture snares (used up per attempt).
- **Gathering:** resource nodes for wood, stone, copper, berries, fiber and water. They run out and regrow.
- **Skills:** 11 skills with levels; matching summoned Aetherkin give bonus XP.
- **Companions:** captured Aetherkin are stored as data and can be summoned, follow, fight, or stay at a spot. Resting ones heal. Bonds level up.
- **Living Resonance:** structures react to nearby summoned Aetherkin, including hybrid effects.
- **Crafting:** hand recipes and station queues; Ember Alloy needs Fire resonance.
- **Base building:** ghost placement, grid snapping, demolish with half refund, farm plots.
- **Quests:** data-driven, four starter quests that teach the core loop.
- **Save/load:** one slot, one map.
- **HUD:** bars, party, quests, messages and menus, drawn in code. Placeholder shapes for everything.
- Player respawn, Aetherkin spawner, optional DataTables, more debug commands.

### Changed
- `PartyComponent` stores `FStoredAetherkin` data instead of hidden actors.
- Any input action left empty now gets a built-in one, instead of all or nothing.
- Taming level and an advantaged companion add capture power.
- `AbListParty` removed (the HUD shows the party).

## 2026-12-29 — Foundation cleanup

Made the repository an actual buildable UE 5.9 project and fixed the code from the original handoff.

### Project
- Added `Aetherbound.uproject`, `Aetherbound.Target.cs`, `AetherboundEditor.Target.cs`, `Aetherbound.Build.cs` and the primary game module (`Aetherbound.h/.cpp`, `LogAetherbound` log category).
- Added `Config/DefaultEngine.ini`, `DefaultGame.ini`, `DefaultInput.ini` (Enhanced Input, default game mode).
- Replaced the `.gitignore` (it was `*`, which silently ignored every new file) with a standard Unreal one.
- Removed 1-byte placeholder files that were sitting where folders should be (`Config`, `Content/*`, `Plugins`, `Scripts`).

### Fixed
- `AetherboundCharacter.h/.cpp` did not compile: properties pasted outside the class, a code block using variables before they were declared, component creation outside any function, missing includes.
- Runtime crash: BlueprintNativeEvent interface functions (`SetState`) were called directly; now called through `IAetherkinInterface::Execute_*`.
- Sprinting never drained stamina (character and survival component had separate flags). Sprint now also stops when stamina runs out, and only drains while actually moving.
- `CaptureDevice` was missing the static mesh include and didn't add captures to the party.
- `InventoryComponent::AddItem` could add part of a stack and then report failure; it's now all-or-nothing.

### Added (described in the handoff but missing from the code)
- `AAetherkinBase::TakeDamage` → Weakened at ≤ 35% health (`WeakenedHealthThreshold`), defeated at 0.
- `AAetherkinBase::ForceWeaken()`.
- `AAetherkinAIController` — wander-around-home patrol that runs only while Wild.

### Added (new)
- Enhanced Input with a built-in default control scheme (no input assets needed), third-person camera.
- `AAetherboundGameMode`, `AAetherboundPlayerController`.
- Survival: health, starvation/dehydration damage, depletion events, percent getters for UI.
- Delegates for UI: Aetherkin state/health/defeated, party changed, inventory changed.
- Capture: aims where the camera faces, needs line of sight, costs stamina **per attempt**, checks party space first, on-screen feedback.
- Debug console commands (`AbDebug`, `AbWeakenNearest`, `AbDamageNearest`, …) and an on-screen debug overlay.
