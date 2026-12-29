# Changelog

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
