# Setup & Testing

## Requirements
- Unreal Engine **5.9** (the `.uproject` is associated with 5.9).
- Windows: Visual Studio 2022 with the "Game development with C++" workload (or Rider).

## First build
1. Clone the repo.
2. Right-click `Aetherbound.uproject` → **Generate Visual Studio project files**.
3. Open `Aetherbound.sln`, set configuration to **Development Editor**, build the `Aetherbound` project.
4. Open `Aetherbound.uproject`.

If the build fails, copy the **first** errors from the Output window (not the Error List) and send them over.

> Recommended: set up [Git LFS](https://git-lfs.com/) for `*.uasset` and `*.umap` before committing editor content.

## Fastest way to try everything
No assets are needed: everything shows up as coloured shapes and the HUD is drawn in code.

1. **File > New Level > Basic**, save it as `Content/Maps/L_TestRange`. The Basic floor is small, so select it and set its scale to about 10 x 10.
2. Check **World Settings > GameMode Override** is empty or `AetherboundGameMode`.
3. Press **Play**, open the console with the backtick key ( ` ) and run:
   - `AbTestArea` - resource nodes, a forge, workbench, campfire, farm plot, and one wild Aetherkin of each affinity
   - `AbStarterKit` - materials, tools and snares
4. Optional: add a **NavMeshBoundsVolume** over the floor for proper pathfinding. Without one, Aetherkin walk in straight lines.

## Controls
| Key | Action |
|---|---|
| WASD / mouse / Space / Left Shift | Move / look / jump / sprint |
| Left mouse | Attack (or place, in build mode) |
| E | Interact: gather, use a station, farm, tell a companion to stay or follow |
| F | Capture a Weakened Aetherkin |
| 1-6 | Summon or recall a party member (when no menu is open) |
| Tab / C / B | Inventory / hand crafting / build menu |
| 1-9, mouse wheel | Pick a menu entry, change page |
| R / X / right mouse | Rotate piece / demolish (while building) / cancel |
| T | Repair the structure you aim at |
| F6 / F7 | Save / load |

Gamepad: sticks, A jump, X capture, Y interact, B cancel, right trigger attack. Menus are keyboard only for now.
If looking up and down is inverted, tick **Invert Look Y** on the character.

## Test checklist
1. **Gather:** walk to a node and press E. The "First Steps" quest should progress.
2. **Fight and capture:** press Tab and equip the blade and the snares. Hit the red (Fire) Aetherkin until its bar turns orange, then press F.
3. **Summon:** press 1. The companion should follow you and join your fights.
4. **Resonance (the core idea):** use the forge (E) and note the speed. Bring the Fire companion next to it: speed should rise to x1.50 and Ember Alloy should unlock (it also needs Smithing 2).
5. **Stay:** press E on the companion to station it at the forge, then walk away. The forge keeps its bonus.
6. **Build:** press B, pick a piece, place it, rotate it, demolish it.
7. **Farm:** plant a seed, with and without a Water companion nearby.
8. **Save and load:** press F6, change something, press F7.
9. **Raid:** run `AbRaid`. Raiders should attack your structures, and companions should defend them.
10. **Evolve:** summon a companion, run `AbBond 300`, then `AbGrow 3000`. It should become Greater and grow in size.

## Debug commands
| Command | Effect |
|---|---|
| `AbTestArea`, `AbStarterKit` | See above |
| `AbDebug` | Skill overlay, plus attack and capture traces |
| `AbDamageNearest 70`, `AbWeakenNearest` | Damage or weaken the nearest wild Aetherkin |
| `AbRestoreSurvival` | Refill all stats (also revives) |
| `AbRaid` | Start a raid now |
| `AbGrow 500`, `AbBond 100` | Give summoned companions experience / one bond level |
| `AbGiveItem Wood 10` | Add an item by ID |
| `AbXP Smithing 500` | Add skill XP |

## Building a real level
- Place `ResourceNode` actors and choose a **Node Type**; place `AetherkinSpawner` actors and choose an **Affinity** and level range.
- Player mesh: add the Third Person content pack, make a Blueprint child of `AetherboundCharacter`, set the mesh and anim class (mesh offset Z = -96, yaw = -90), then make a Blueprint child of `AetherboundGameMode` with it as **Default Pawn Class**.
- Creature species: make Blueprint children of `AetherkinBase` with their own mesh and stats, and set them on a spawner. If you use a static mesh, turn off **Use Placeholder Mesh**.
- Your own items, recipes, buildables and quests: make DataTables with the row types `ItemRow`, `RecipeRow`, `BuildableRow`, `QuestRow` and assign them in **Project Settings > Game > Aetherbound**. They add to the built-in content; the same row name replaces it.
