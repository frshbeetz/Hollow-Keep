# Hollow Keep v0.2.8.3 playtest backlog

Scope decision (2026-12-21) — Defer the linked potion gameplay expansions here so v0.2.8.2 can prioritize battery support, safe shutdown and existing refinements. Detailed mechanics remain proposals for review. The mana potion target-navigation bug remains in v0.2.8.2.

## 01 · Empty flasks and bottling fountains

Pinned · Deferred to v0.2.8.3; details to review before implementation

Drinking the last liquid in a potion produces one stackable empty flask in the inventory. A thrown flask shatters and gives no empty flask (proposed interpretation). Fountain interaction defaults to bottling one potion if an empty flask is available. Use the expedition's existing shuffled appearance and identification knowledge: report the unidentified appearance or known potion name as appropriate. Consume the flask only after the potion enters inventory. With no empty flask, prompt before drinking and let the player choose a living recipient; cancel preserves both fountain and inventory.

Keep fountains finite to avoid unlimited potion farming. Proposed baseline: one successful draw or drink per fountain, using a stable generated liquid linked to that fountain. Confirm how previous fountain effects map to potion types, and whether an optional drink action should remain available when carrying flasks. Preserve harvested state and knowledge across save/load and floor revisits. Test capacity, cancel, drinking known/unknown contents, stacking and potion identification.

## 02 · Potion weapon coatings

Pinned · Deferred to v0.2.8.3; requires design review and balance testing

Allow weapons (including bows/ammunition abstractly) to be coated with suitable potion liquids. Each application consumes exactly one quarter of a bottle. Partially used bottles retain their remaining volume in the inventory and have proportionally reduced effects when later drunk or thrown. Keep quarter-unit quantities visible and prevent rounding exploits, duplication, stacking ambiguity, accidental identification and accidental permanent boosts.

Proposed constraints for review: a temporary coating attached to the individual weapon identity, poison/paralysis/acid/fire and other intentionally compatible effects, and limited successful-hit uses (not a permanent altar blessing). Define interactions with immunity, saving throws, existing enchantments and coating replacement. Decide exact scaling for nonnumeric effects, behavior on a miss, whether re-coating consumes a combat turn, and rules for unknown potions. A fully drained, unbroken bottle yields one empty flask. Persist volumes and coatings without altering historical blessings or named weapons. Old potions migrate as full bottles.
