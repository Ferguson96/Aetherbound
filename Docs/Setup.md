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

## Character mesh (optional but recommended)
The C++ character works without a mesh, but you'll be invisible.
1. **Content Drawer → Add → Add Feature or Content Pack → Blueprint → Third Person** (gives the Manny mesh + animation).
2. Create a Blueprint child of `AetherboundCharacter` (e.g. `BP_AetherboundCharacter`), set the Mesh to `SKM_Manny`, Anim Class to `ABP_Manny`, and offset the mesh to Z = -96, Yaw = -90.
3. Create a Blueprint child of `AetherboundGameMode`, set **Default Pawn Class** to your Blueprint, and pick that game mode in **World Settings** (or Project Settings → Maps & Modes).

## Test level
1. New Level → Basic. Save as `Content/Maps/L_TestRange`.
2. Add a **NavMeshBoundsVolume** covering the floor (press `P` to see the green nav area). Aetherkin don't wander without it.
3. Create a Blueprint child of `AetherkinBase` (e.g. `BP_Aetherkin_Test`), give it any visible mesh, set **Affinity**, and drop a few into the level.

## Controls (built-in defaults)
| Action | Keyboard / mouse | Gamepad |
|---|---|---|
| Move | WASD | Left stick |
| Look | Mouse | Right stick |
| Jump | Space | A / Cross |
| Sprint | Left Shift (hold) | Left stick click |
| Capture | F | X / Square |

If look up/down feels inverted, tick **Invert Look Y** on the character.

## Testing capture (there's no attack yet)
Open the console with the backtick key ( ` ) in Play-In-Editor:

| Command | Effect |
|---|---|
| `AbDebug` | Toggle overlay: survival stats, party, nearest Aetherkin. Also draws capture traces. |
| `AbDamageNearest 70` | Damage nearest wild Aetherkin (≤ 35% health → Weakened, 0 → defeated) |
| `AbWeakenNearest` | Force the nearest wild Aetherkin to Weakened |
| `AbRestoreSurvival` | Refill health/hunger/thirst/stamina |
| `AbGiveItem Wood 10` | Add items to the inventory |
| `AbListParty` | Print the party |

Expected flow: `AbDebug` → walk up to an Aetherkin → `AbWeakenNearest` (it slows and stops wandering) → face it and press **F** until it's captured (35 power vs 50 resistance ≈ 41% per try, 15 stamina each) → it disappears and the overlay shows it in your party.
