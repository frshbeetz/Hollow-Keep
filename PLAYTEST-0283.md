# Hollow Keep v0.2.8.3 playtest backlog

Scope decision (2026-12-21) — Defer the linked potion gameplay expansions here so v0.2.8.2 can prioritize battery support, safe shutdown and existing refinements. Coating eligibility, use limits and fractional curing rules approved by Eric; remaining edge cases are implementation decisions. The mana potion target-navigation bug remains in v0.2.8.2.

## 01 · Empty flasks and bottling fountains

Pinned · Deferred to v0.2.8.3; details to review before implementation

Drinking the last liquid in a potion produces one stackable empty flask in the inventory. A thrown flask shatters and gives no empty flask (proposed interpretation). Fountain interaction defaults to bottling one potion if an empty flask is available. Use the expedition's existing shuffled appearance and identification knowledge: report the unidentified appearance or known potion name as appropriate. Consume the flask only after the potion enters inventory. With no empty flask, prompt before drinking and let the player choose a living recipient; cancel preserves both fountain and inventory.

Keep fountains finite to avoid unlimited potion farming. Proposed baseline: one successful draw or drink per fountain, using a stable generated liquid linked to that fountain. Confirm how previous fountain effects map to potion types, and whether an optional drink action should remain available when carrying flasks. Preserve harvested state and knowledge across save/load and floor revisits. Test capacity, cancel, drinking known/unknown contents, stacking and potion identification.

## 02 · Potion weapon coatings

Pinned · Core design approved by Eric; implementation and balance testing pending

Allow weapons (including bows/ammunition abstractly) to be coated with suitable potion liquids. Choose harmful potions generally (e.g. poison, paralysis, acid, alchemist’s fire where supported); developer to audit existing potion types and designate compatible effects. Each application consumes exactly one quarter of a bottle. Partially used bottles retain their remaining volume in inventory. Scale numeric potency (damage, HP/MP restoration and other numeric effects as appropriate) by the remaining fraction. **Any nonzero fraction of a curative potion still fully removes the applicable condition(s)**; do not weaken binary cures because the bottle is partially used. Keep quarter-unit quantities visible and prevent rounding exploits, duplication, stacking ambiguity, accidental identification and permanent boosts.

Approved coating duration: six uses per application. For ranged weapons, six shots (hits and misses both spend a use; abstract six coated arrows). For melee weapons, six successful hits (missed swings do not spend a use). Track coating per individual weapon and persist remaining uses across battles, equipment changes and save/load. Expire after the sixth applicable use. Existing magical properties, blessings and named weapons remain independent of the temporary coating. A fully drained, unbroken bottle yields one empty flask. Old potions migrate as full bottles.

Implementation decisions remaining: immunity and saving-throw interactions, coating replacement, whether applying a coating in combat spends a turn, identification rules for unknown potions, fractional hostile status durations and rounding for numeric effects. Test ranged and melee misses/hits, full and quarter-volume cures, fractional healing/damage, coating exhaustion, persistence, named weapons and migration.

## 03 · Rename Memory status to System Status

Pinned · Approved by Eric · v0.2.8.2 physical playtest

Rename System > Memory status to System > System Status, including the screen heading and documentation. Keep the existing memory and battery diagnostics, and the refresh control. No firmware changes requested yet.

Hardware observation: after refreshing the status screen with the console connected to USB, Eric saw the lightning bolt charging indicator and a one-percentage-point increase in reported battery charge. Charging inference works on the physical prototype in this observed case.

## 04 · Signature shutdown illustration

Pinned · Eric's art direction: evoke the craft of 1980s tabletop RPG book illustration; wow the player with the image that remains on the e-ink panel while the handheld is off and welcomes them when they return.

Replace the simple vector farewell scene with a bespoke original, richly composed monochrome pen-and-ink illustration, not a menu-style graphic. Proposed composition: the weary four-person adventuring party rests around a glowing campfire outside the ruined Keep, moonlit towers and an ominous dungeon entrance behind them. Strong silhouettes, expressive character poses, bold blacks, deliberate hatching and negative space. Atmosphere: hard-won relief, mystery, and the promise of the next descent. No copied existing book artwork or characters.

Design specifically for the native 400×300 1-bit e-ink panel. Create and inspect the actual converted bitmap at native size, ensuring detail survives without muddy dithering, clipping or illegible lettering. Integrate the original art as an embedded firmware asset (no runtime SD dependency). Reserve clear space for Hollow Keep, “The dungeon will wait.” and the essential “Safe to power off.” indication. Preserve all existing verified-save, unmount, full-refresh, hibernate and input-lock safeguards; never show safe-to-power-off art/text before successful shutdown preparation. Test host rendering bounds, normal and failed shutdown, and actual on-panel legibility during physical acceptance.
