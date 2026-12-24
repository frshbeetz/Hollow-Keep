# Hollow Keep Native v0.2.8.3 — Treasures & Terrors

This is the complete Arduino source package. Open `HollowKeep_Native_0283/HollowKeep_Native_0283.ino`. The sketch, content, vector artwork, drivers and partition table are in the same folder. No precompiled binary is included. ESP32 compilation, firmware size and physical acceptance remain unverified.

## What's new in 0.2.8.3

- **Empty flasks:** a consumed drink leaves a stackable flask. A bottle thrown in combat shatters. Empty flasks can be bought and sold, but do not spawn as random treasure. At 999 empties, make room before draining another bottle.
- **Fountains:** if carrying an empty flask, interact to bottle the liquid automatically; if none, confirm drinking and choose a living hero. Cancel costs nothing. Each fountain gives exactly one full draught; its liquid is stable across visits/reloads, with the expedition's familiar or unidentified appearance. Bottling does not identify the liquid. The six fountain outcomes map to healing, protection, haste, blessing, acid and poison potions. Direct drinking applies that full potion effect and identifies it; it yields no empty flask. Depleted fountains remain depleted.
- **Weapon coatings:** select an identified Poison, Acid, Paralysis or Alchemist's Fire potion, choose Coat weapon and confirm a specific copy. A coating uses exactly 1/4 bottle. Ranged weapons get six shots, hit or miss; melee and reach weapons get six landed strikes. Poison and paralysis respect immunities and saves; acid adds 1–3 damage, fire adds small elemental damage and can ignite. Existing blessings, names, records and magical abilities are independent. Applying another coating replaces the old one, never stacks it. Outside combat any active party or packed weapon is eligible; in combat only the acting hero's equipped weapon and applying it costs that hero's normal action. Coatings persist on individual weapons until spent.
- **Partial potions:** a potion's remaining quarters appear as separate inventory stacks. Select 4/4 (unmarked), 3/4, 2/4 or 1/4. Drinking or throwing consumes that whole physical bottle; the numeric effect scales to the remaining quarters, rounding up to the nearest whole unit, and binary cures still fully remove their conditions. Status durations scale too; partial potions cannot be sold or used as plate weights (full bottles only). Draining the final quarter as a coating also gives an empty flask. The inventory shows C followed by remaining uses for coated pack weapons; inspect equipped gear to see coating type and count.
- **System Status:** the former Memory status menu and title are renamed, with memory diagnostics, battery information, charging inference and refresh unchanged.
- **Farewell:** a new original black-and-white pen-and-ink illustration, embedded in firmware at native panel scale. Shutdown's existing save verification, unmount, full refresh, hibernate and input lock remain. Wait until the safe-to-power-off message has completely refreshed.

## Retained 0.2.8.2 refinements

- **Shop** lists the one-unit sell payout (half the purchase price, rounded down). Confirm the exact item and named copy separately; Cancel is the default.
- **Shutdown** is the final title menu entry. Confirm it only when ready to switch the device off. Active gameplay must save successfully before shutdown; failed pending draft writes also prevent shutdown. Storage is closed/unmounted, the device shows an illustrated farewell, and the panel is put to sleep. It ignores further input until restart. Wait for the fully refreshed “Safe to power off” screen before using the physical switch.
- **Battery** uses the optional MAX17048's signed state-of-charge rate to infer charging. The lightning bolt appears after two consecutive positive readings above the threshold (about +1.66 percentage points/hour), and clears after two readings at or below +0.42 points/hour. Readings are normally 30 seconds apart when present; an absent/failed gauge does not block play. A full/slow-charging battery may not display a bolt; this is not a USB-connected indicator. See System > System Status for percentage and cell voltage. The gauge is read-only, on the existing I2C bus at 0x36.
- **Endless** new floors have fewer optional fixtures, with roughly one altar per four to five floors, no adjacent features (including diagonals in the tested sample), theme-weighted bookshelves and occasional connected dark patches. Torches and light spells work in darkness. 18 new themed inscriptions can enter the Codex.
- **Map** uses simpler symbols and a smaller white directional arrow within the party's black disk.
- **Magic** describes caster, spell, target and outcomes (healing, conditions, damage, resistance, immunity or no visible effect). Valid target selection consumes resources as before. In ally target grids, every hero is navigable; known mana potions reject a hero with no mana pool or full MP without using an action or item.
- **Depleted fixtures** change their art after successful mushroom harvesting, crystal use, alchemy salvage or bookshelf looting. Existing saved usage flags drive the illustration.
- **Slot machine** briefly displays “Spinning...” before the result, without animation-heavy e-ink updates. Price and odds are unchanged.
- **Shrine** heals and clears poison, paralysis and blindness for living heroes. Curse and equipment binding rules are unchanged.

All 0.2.8.1 quality-of-life changes remain, including combat status abbreviations, inventory category paging, quick supplies, mushroom collection, and separate Lore and Dungeon Features Codex categories.



## Encounter key

| Code | Meaning | Code | Meaning | Code | Meaning |
| --- | --- | --- | --- | --- | --- |
| PAR | Paralyzed | CUR | Cursed | WAR | Warded |
| POI | Poisoned | BLD | Blinded | BRN | Burning |
| BLS | Blessed | HST | Haste | VEL | Veiled |
| MIR | Mirror image | SHD | Shield | PRY | Prayer |
| PRO | Protection | ICE | Ice | ACD | Acid |
| WTR | Water | REG | Regeneration | DEF | Parrying |

## Before upgrading

Existing v0.2.8.2 (and previously supported older) expeditions migrate in place. All pre-0.2.8.3 potion bottles migrate as full bottles, and existing weapons start uncoated; names, blessings and history survive. The existing 0.2.8.2 Endless cutoff and floor archives are preserved. No manual conversion or file moves are needed. On the first load of an old Endless expedition, its highest visited depth is recorded as the legacy cutoff. Previously visited floors retain the original generator, fixture IDs, locations and lore. Only new depths beyond that cutoff receive the revised generator. Subsequent saves keep the cutoff; new runs use the revised rules from depth one. Keep a complete backup for rollback.

1. Save in Greyhaven, return to the title, then power down. Back up the complete SD card, including the entire HollowKeep directory. Make and verify an independent backup of internal flash, ideally the complete 8 MB image including NVS and LittleFS. Retain the working v0.2.8.2 firmware and its settings. A Save Manager copy by itself does not preserve the whole device.
2. Use ESP32S3 Dev Module with Bluepad32 4.1.0, GxEPD2 1.6.9, 240 MHz, 8 MB flash, 8 MB OPI PSRAM, upload speed 230400 and serial 115200. Keep the bundled partitions.csv. **Disable Erase All Flash Before Sketch Upload.** Do not initialize flash or upload a filesystem image during upgrade.
3. Compile and check the app fits the 7,733,248-byte app slot. The LittleFS partition remains 524,288 bytes. Check the serial banner and System > System Status. If PSRAM fails or a save is missing, stop, check settings and media, and retain both backup copies.
4. First test on duplicate saves. Compare the roster, inventory, gear, world position and explored depths before saving. A successful save writes the new format to the alternate slot. Once both slots have rotated, older firmware may see no valid record.

**Rollback** — Power down and set aside the new SD contents and flash image. Restore the verified pre-upgrade flash image to the same board and restore its matching SD backup. If restoring individual partitions instead, flash the known working v0.2.8.2 sketch with erase disabled and restore the matching old LittleFS and NVS backups. Never mix new floor archives with an old expedition. Progress made since the backup will remain in the set-aside v0.2.8.3 files.

## Playing

- **Start** opens or closes the Expedition Journal. **Select** opens or closes Party inspection. Either shortcut can abandon a pending target or ritual without paying. B backs out a level. In the character and save keyboards Start still finishes text entry. In the ritual keyboard select Done to proceed. The Town Gate retains Save and Main Menu.
- **Party** uses up/down for heroes and left/right for Attributes, Equipment and Abilities. A opens actions, Y shows the equipped weapon's history, X changes the portrait in town or opens spells in the dungeon. The last hero and tab are remembered for the session. Use Lodgings > Party for the roster and fallen companion replacement.
- **Inventory** uses X to toggle unknown items and Y to inspect a known weapon. Bracketed numbers distinguish copies. The history screen shows the stable ID, origin, first bearer, deepest floor, kills, boss final blows and levels. A purchased replacement from regular stock has its own identity. Pick the bracketed buyback row to recover a sold weapon.
- **Spells** shows casters and MP, then all learned spells. Dimmed entries explain why they cannot be cast. Targetless spells resolve on confirmation. During combat only the acting character can cast.
- **Potions** have a shuffled set of monochrome appearances. Identification applies to the whole type for the expedition. Drink or administer to a living party member, including the acting hero. In combat, throwing rolls against AC using DEX. A miss consumes the action and bottle without revealing the type. Poison, Acid, Paralysis and Alchemist's Fire have hostile effects. A throw with no visible effect leaves the type unknown. Identify, Temple appraisal and purchase of a known shop potion also establish knowledge.
- **Altars** offer one successful ritual each. Lift a binding to remove cursed gear safely. Re-equipping binds it again. A curse stays intrinsic and the Temple's existing treatment of still-bound equipment is destructive. Alternatively choose a mundane or previously blessed weapon in the pack or active party, select one of three persistent blessings, keep or edit the name, then confirm. No change occurs until confirmation. Shrines still heal and purify.
- **Endless** new depths use a varying selection of fixtures; old visited depths retain their historic layout. Harvested mushrooms become inventory items that may heal or poison when eaten, alchemy tables yield supplies or potions, crystals yield mana or valuables, mirrors reveal paths and conceal the party, and bowls consume one chosen valuable for mana and a ward. Workshop brushes place these five features for sandbox previews. The authored campaign map is unchanged.
- **Greyhaven** keeps inverted labels. Normal and queued moves share the same partial refresh calculation using the last rendered town label and the next one. Controller confirmation uses the displayed selection.

## Release contents and balance

There are 181 obtainable items plus two historical unmarked placeholders, 30 species, 36 feature types, 38 spells, six environments and 96 geomorphs. The 59 items introduced in v0.2.8 include ten weapons, eight armors, fourteen potions, six supplies, six rings, five necklaces and ten valuables. Vector plates are in CodexPlates.h, Content.h and Plates028.h. The historical JSON and export scripts are reference material only. The C++ tables are authoritative. Do not regenerate them with the old exporters.

The party still starts bare as in v0.2.7. Every weapon receives an identity on acquisition. Front-rank melee and reach use STR for accuracy except the rapier. Ranged weapons use DEX. Reach and ranged work from either rank. Penetration reduces effective target AC. The weapon detail line lists damage, rank, accuracy, penetration, defense and eligible classes F/C/M/T. Arrows and bolts are unlimited. Blunt weapons favor bone and constructs. Slashing and fire favor plants. Creature defenses, saves, poison, regeneration, drain, multiattacks and casting make each environment's expanded roster distinct.

Each blessing keeps an independent 32-bit rank. Passive strength rises at ranks 1, 2, 4, 8 and so on. Trigger chances rise with effective rank to 85% before applicable saves. Swiftness grants at most one extra strike per attack. Fire, frost and lightning coexist. Weapon kills count the final blow, including delayed weapon venom. Spells and thrown bottles do not credit the equipped weapon. The Hollow Knight, Nameless Warden and Depth Sentinel count as bosses.

| Random source | Common | Uncommon | Rare | Legendary |
| --- | ---: | ---: | ---: | ---: |
| Ordinary | 50% | 30% | 15% | 5% |
| Locked chest | 40% | 35% | 20% | 5% |
| Trapped chest | 35% | 35% | 23% | 7% |
| Concealed alcove item | 25% | 35% | 30% | 10% |
| Boss | 0% | 25% | 50% | 25% |

Each item roll chooses one tier, then a nonempty category, then a depth and environment weighted item. Scrolls and books share one category. There is no pity counter. Boss and alcove rolls are independent of chest rolls. Originally trapped takes precedence over originally locked even after disarming. Campaign chests keep their fixed contents and have a 30% bonus roll. Unmarked gear resolves to magical gear of its type. Endless chests keep a Healing potion and roll one tiered item on opening. Boss encounters roll once, other fixed encounters have a 12% chance and wandering encounters 6%. Gold and XP formulas are retained. Osric and vending machines have mundane stock, supplies and basic Healing and Mana only. Old disallowed machine slots display as retired. Pawned items can still be bought back.

## Save engineering and verification

See [VERIFICATION.md](VERIFICATION.md) for format details, test evidence, limitations and the hardware checklist. Historical README files describe earlier versions only.
