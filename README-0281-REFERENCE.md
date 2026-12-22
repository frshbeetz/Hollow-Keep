# Hollow Keep Native v0.2.8.1 — Treasures & Terrors

This is the complete Arduino source package. Open `HollowKeep_Native_0281/HollowKeep_Native_0281.ino`. The sketch, content, vector artwork, drivers and partition table are in the same folder. No precompiled binary is included. ESP32 compilation, firmware size and physical acceptance remain unverified.

## What changed

- **Combat** shows each hero’s conditions under their name and vitals. The active name stays inverted. Item use, potion choices and targeting keep the encounter visible.
- **The Endless Descent** becomes **Continue Endless Descent** in the same position when a save exists. If the latest expedition is ambiguous, choose one. Press **X** at the title for Endless options, seed editing and victorious party import. Use Save Manager to start another expedition alongside an existing run.
- **Item illustrations** now include Dawn sword, Sun mace, Star staff, Night bow, Grief mace, Adamant mail, Shadow leather, Astral robes and Shroud mail. Distinct symbols also differentiate older jewelry, wands and staves that shared pictures.
- **Inventory** opens on supplies. Move across a column edge to turn pages, or move above or below the grid to reach Previous and Next. Choose a button with left or right and press A. Pages wrap and skip empty categories. Wands and staves follow supplies, then equipment, spellbooks and finally treasure. The torch row uses the existing torch count.
- **Combat items** use four slots per page. Known Healing and Mana potions come first, followed by Greater variants. Unknown potions sort by appearance. Backing out of a target preserves your place without spending the item or action.
- **Mushroom patches** put a cap into supplies. Until identified, it appears as Unidentified mushroom. Choose a living hero to eat it. A successful Constitution save restores 6 HP and failure causes poison. Eating, Temple appraisal or Identify teaches the party about this type for the expedition. Every cap still requires its own roll when eaten.
- **Codex** separates Lore from Dungeon Features. Each story or clue has a title. Each type of interactive object gets one guide. The same object can teach both. The Chest guide covers locks and traps without revealing any particular chest.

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

Existing v0.2.8 expeditions load in place. No manual conversion or file moves are needed. The first load of a long Endless expedition may take extra time while the game reads older floor discoveries. Saving writes the new version, so keep a complete backup for rollback.

1. Save in Greyhaven, return to the title, then power down. Back up the complete SD card, including the entire HollowKeep directory. Make and verify an independent backup of internal flash, ideally the complete 8 MB image including NVS and LittleFS. Retain the working v0.2.8 firmware and its settings. A Save Manager copy by itself does not preserve the whole device.
2. Use ESP32S3 Dev Module with Bluepad32 4.1.0, GxEPD2 1.6.9, 240 MHz, 8 MB flash, 8 MB OPI PSRAM, upload speed 230400 and serial 115200. Keep the bundled partitions.csv. **Disable Erase All Flash Before Sketch Upload.** Do not initialize flash or upload a filesystem image during upgrade.
3. Compile and check the app fits the 7,733,248-byte app slot. The LittleFS partition remains 524,288 bytes. Check the serial banner and System > Memory status. If PSRAM fails or a save is missing, stop, check settings and media, and retain both backup copies.
4. First test on duplicate saves. Compare the roster, inventory, gear, world position and explored depths before saving. A successful save writes the new format to the alternate slot. Once both slots have rotated, older firmware may see no valid record.

**Rollback** — Power down and set aside the new SD contents and flash image. Restore the verified pre-upgrade flash image to the same board and restore its matching SD backup. If restoring individual partitions instead, flash the known working v0.2.8 sketch with erase disabled and restore the matching old LittleFS and NVS backups. Never mix new floor archives with an old expedition. Progress made since the backup will remain in the set-aside v0.2.8.1 files.

## Playing

- **Start** opens or closes the Expedition Journal. **Select** opens or closes Party inspection. Either shortcut can abandon a pending target or ritual without paying. B backs out a level. In the character and save keyboards Start still finishes text entry. In the ritual keyboard select Done to proceed. The Town Gate retains Save and Main Menu.
- **Party** uses up/down for heroes and left/right for Attributes, Equipment and Abilities. A opens actions, Y shows the equipped weapon's history, X changes the portrait in town or opens spells in the dungeon. The last hero and tab are remembered for the session. Use Lodgings > Party for the roster and fallen companion replacement.
- **Inventory** uses X to toggle unknown items and Y to inspect a known weapon. Bracketed numbers distinguish copies. The history screen shows the stable ID, origin, first bearer, deepest floor, kills, boss final blows and levels. A purchased replacement from regular stock has its own identity. Pick the bracketed buyback row to recover a sold weapon.
- **Spells** shows casters and MP, then all learned spells. Dimmed entries explain why they cannot be cast. Targetless spells resolve on confirmation. During combat only the acting character can cast.
- **Potions** have a shuffled set of monochrome appearances. Identification applies to the whole type for the expedition. Drink or administer to a living party member, including the acting hero. In combat, throwing rolls against AC using DEX. A miss consumes the action and bottle without revealing the type. Poison, Acid, Paralysis and Alchemist's Fire have hostile effects. A throw with no visible effect leaves the type unknown. Identify, Temple appraisal and purchase of a known shop potion also establish knowledge.
- **Altars** offer one successful ritual each. Lift a binding to remove cursed gear safely. Re-equipping binds it again. A curse stays intrinsic and the Temple's existing treatment of still-bound equipment is destructive. Alternatively choose a mundane or previously blessed weapon in the pack or active party, select one of three persistent blessings, keep or edit the name, then confirm. No change occurs until confirmation. Shrines still heal and purify.
- **Endless** adds an altar and two different special features per floor after historic layout generation. Mushrooms may heal or poison, alchemy tables yield supplies or potions, crystals yield mana or valuables, mirrors reveal paths and conceal the party, and bowls consume one chosen valuable for mana and a ward. Workshop brushes place these five features for sandbox previews. The authored campaign map is unchanged.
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
