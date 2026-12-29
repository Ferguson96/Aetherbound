# Aetherbound — Technical Handoff

_Last updated: 2026-12-29. Keep this file and [CHANGELOG.md](../CHANGELOG.md) current whenever a system is added._

**Status:** Foundation phase. The project builds against UE 5.9 (unverified until first local compile), with movement, survival, capture, party, inventory, a basic creature AI and debug tools.

## Source layout
```
Source/Aetherbound/
  Aetherbound.h/.cpp          Module + LogAetherbound
  AetherkinTypes.h            EAetherAffinity, EAetherkinState, FAetherkinStats
  AetherboundCharacter.h/.cpp Player: camera, Enhanced Input, sprint, capture
  AI/          AetherkinAIController      Wild patrol
  Components/  SurvivalComponent          Health, hunger, thirst, stamina
               InventoryComponent         FName-keyed stacks
               PartyComponent             Up to 6 bonded Aetherkin
  Core/        AetherboundGameMode, AetherboundPlayerController
  Creatures/   AetherkinBase              Creature base: damage, weaken, capture
  Debug/       AetherboundCheatManager    Ab* console commands
  Interfaces/  AetherkinInterface         Capture/affinity contract
  Items/       CaptureDevice              World actor, +25 capture power
  Systems/     (future large systems: Resonance, Skills, Quests, Save)
```

## Systems

### Aetherkin (`AAetherkinBase`, `IAetherkinInterface`)
- State machine: `Wild → Weakened → Captured → Bonded` (`Active` reserved for summoned companions).
- Damage via the engine path (`UGameplayStatics::ApplyDamage` → `TakeDamage`). Only Wild/Weakened creatures take damage.
- At or below `WeakenedHealthThreshold` (0.35) → Weakened, moves at `WeakenedSpeedMultiplier` (0.4). At 0 HP → defeated, removed after `DefeatedLifeSpan`.
- Capture: only when Weakened. Chance = `Clamp(Power / (Resistance + Power), 0.05, 0.95)`.
- Events: `OnStateChanged`, `OnHealthChanged`, `OnDefeated`.
- **Rule:** call interface functions from C++ with `IAetherkinInterface::Execute_X(Obj, ...)`, never `Obj->X()`.

### Capture (`AAetherboundCharacter::TryCaptureInFront`)
Checks in order: alive → party not full → stamina ≥ cost → sphere trace (pawns) in camera yaw direction → first interface implementer → line of sight → target is Weakened. Then it charges stamina, rolls the capture, adds to party, and hides/disables the world actor. `ACaptureDevice::UseDevice` uses the same path with bonus power.

### AI (`AAetherkinAIController`)
Records home on possess, wanders to random reachable points within `PatrolRadius` and waits 2–5 s between moves. Listens to `OnStateChanged`: patrols only while Wild. Needs a NavMeshBoundsVolume.

### Survival (`USurvivalComponent`)
Hunger/thirst drain over time. Health drains when either is empty. Stamina drains while sprinting and moving, and regenerates when not sprinting. `OnStaminaDepleted` stops sprint; `OnHealthDepleted` disables the player (no respawn yet). Percent getters are ready for UI.

### Inventory (`UInventoryComponent`)
30 slots, stacks of 99, keyed by `FName`. Add/remove are all-or-nothing. `OnInventoryChanged` for UI.

### Party (`UPartyComponent`)
Max 6 `AAetherkinBase` pointers. Adding sets them Bonded. `OnPartyChanged` for UI.

### Input
Enhanced Input. If the character's `DefaultMappingContext` is empty, actions + mapping are built in C++ at runtime (see [Setup.md](Setup.md)). To use assets instead, assign the mapping context **and** all five actions in a Blueprint child.

## Conventions
- Components over monolithic classes; interfaces for creature interactions.
- Data-driven for content (DataTables / DataAssets) — skills, quests, recipes, items.
- `UPROPERTY`/`UFUNCTION` with categories everywhere; `TObjectPtr` for object members.
- No ticking unless needed (character ticks only while the debug overlay is on).
- `FMath::Clamp` all resource values. Broadcast a delegate when state that UI shows changes.
- Large new systems go under `Source/Aetherbound/Systems/`.

## Known limitations / tech debt
- No player attack yet — use `AbDamageNearest` / `AbWeakenNearest` to test capture.
- Captured Aetherkin are hidden world actors, not stored data, so they can't be re-summoned and won't survive level changes or saving.
- No affinity damage advantages, no damage types.
- Inventory is `FName`-only, no item data. CaptureDevice is a world actor, not an inventory item.
- No UI beyond the debug overlay. No save system. No respawn.
- Single-player only, by decision (2026-12-29); nothing is replicated.
