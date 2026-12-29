# Roadmap

✅ = done · 🔜 = next

## Foundation
- ✅ Buildable UE 5.9 project, Enhanced Input, camera, game mode
- ✅ Survival (health, hunger, thirst, stamina)
- ✅ Aetherkin base: damage → Weakened → capture → party
- ✅ Wild patrol AI
- ✅ Debug commands + overlay

## High priority
1. 🔜 **Player attack** — melee trace (and later ranged), stamina cost, damages Aetherkin via `ApplyDamage`
2. **Item system** — Item DataAssets, equippable Capture Device as an inventory item
3. **Basic UI** — health / hunger / thirst / stamina bars, party slots, inventory grid (UMG, driven by the existing delegates)

## Medium priority
4. **Resonance system** — Resonance component on stations; detects nearby bonded Aetherkin; applies affinity modifiers
5. **Base building** — placeable structures, snapping, validation, Resonance hooks
6. **Skilling** — skill component, XP curves, Aetherkin multipliers
7. **Stored Aetherkin data** — capture into data, summon/recall party members (needed before saving)

## Later
8. Quest framework (data-driven)
9. Aetherkin evolution / growth
10. Smarter AI: fight back, flee when Weakened, affinity behaviour
11. Save / load (party, inventory, base)
12. Multiplayer — not in the first version (decided 2026-12-29: single-player first). Adding it later means reworking most systems.
