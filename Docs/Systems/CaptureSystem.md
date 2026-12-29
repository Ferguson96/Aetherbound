# Capture System

## Flow (implemented)
1. **Weaken** — damage a Wild Aetherkin to ≤ 35% health (`WeakenedHealthThreshold`). It slows to 40% speed and stops wandering. Reaching 0 HP defeats it instead — overkill loses the capture.
2. **Attempt** — press Capture facing it (range 600, needs line of sight). Costs 15 stamina per attempt.
3. **Roll** — `Chance = Clamp(Power / (Resistance + Power), 5%, 95%)`. Base power 35; a Capture Device adds 25.
4. **Bond** — success adds it to the party (max 6) as Bonded.

## Planned
- **Affinity match:** bonus or requirement when the capture device / bonded lead matches or counters the target's affinity.
- **Skill check:** Taming skill level adds power, or gates high-level Aetherkin.
- **Capture devices as items:** tiers with different power, consumed per throw.
- **Stored form:** captured Aetherkin become data (species, stats, level, bond) and can be summoned/recalled.
- **Feedback:** capture animation/VFX, struggle shakes, failure "break free" reaction.
