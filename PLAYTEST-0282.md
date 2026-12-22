> Pre-implementation scope snapshot. All eleven items addressed in this release; see README.md and VERIFICATION.md for actual behavior and limitations.

# Hollow Keep v0.2.8.2 playtest backlog

## 01 · Shop sale prices and confirmation

Pinned · Open · Reported during v0.2.8.1 playtesting

Show the exact gold payout for one unit of each sellable item in the Sell list. Selecting an item opens a confirmation showing the item name, copy number where applicable and the same gold amount. Only an explicit confirmation completes the sale.

Suggested controls — Default to Cancel. B returns to the same selection.

Verify that canceling leaves gold, inventory and buyback stock unchanged. Confirming should sell exactly one selected copy and credit the displayed amount once. Check stacks, named weapons and odd prices. Preserve existing sale restrictions and the current half-price payout rounded down.

## 02 · Shutdown and farewell screen

Pinned · Proposed for v0.2.8.2

Add Shutdown as the last main menu option. Finish pending writes, close files and unmount the SD card and internal filesystem when present. Block further input and storage activity until restart. If storage reports a failure, explain the problem and withhold the safe-to-power-off message.

After successful shutdown, complete a full e-ink refresh and put the display controller to sleep. The player then switches off the CrowPanel manually. Verify with and without an SD card, including a failed write and a restart with existing saves.

Art direction — The party rests by a campfire beneath a crescent moon, with the Keep silhouetted in the distance.

> HOLLOW KEEP
>
> The dungeon will wait.
>
> Safe to power off.

Future idea — Rotating or unlockable farewell illustrations.

## 03 · Battery charging indication and diagnostics

Pinned · Approved for v0.2.8.2 · MAX17048 successfully detected on physical prototype

Display a small lightning bolt near the existing battery icon when the MAX17048 reports a sustained positive state-of-charge rate. Treat this as inferred charging, since the gauge cannot directly confirm USB power or charger state. Use a stable threshold and hysteresis to avoid flickering on noisy readings. A full battery or near-zero rate must not be misrepresented as proof that the charger is disconnected.

Add battery percentage and cell voltage to System diagnostics. Preserve the existing four-segment icon and warning at 10% or below. Make the low-battery warning readable without obstructing play or initiating an unexpected shutdown.

Keep the optional gauge on I2C address 0x36 alongside the MCP23017 (0x20). No gauge or invalid readings must leave gameplay and controls functional. Retain existing display refresh policy; avoid unnecessary e-ink flashes. Verify charging, discharging, near-full, low-battery, absent-gauge and noisy-rate cases with host tests and actual hardware where available.

## 04 · Endless feature placement, rarity and darkness

Pinned · Open · Design and balance tuning subject to further playtesting

- Make altars uncommon. Consecration should feel like an exceptional opportunity, and repeated blessings must not become routine. No guaranteed altar per floor. Suggested initial tuning for evaluation: roughly 20–25% of newly generated floors, with no forced appearance or pity timer. Adjust after playtesting.
- Reduce optional feature density slightly and vary the mix on each floor. No floor needs every type. More empty stretches make discoveries memorable; avoid inadvertently starving parties of supplies.
- Ensure ordinary dungeon features occupy unique walkable tiles with at least one intervening tile from one another. Reject neighboring placements (including diagonals as a conservative starting point). Skip optional fixtures if no legal position exists; never fall back to stacking on the entrance. Preserve required exits, gate/lever accessibility and sentinel/lift progression.
- Generate occasional contiguous dark areas, including rooms and connected passage sections. Require torches or Light to see normally; light must work consistently with mapping, search and exploration. Darkness should be threatening but navigable.
- Include bookshelves in Endless generation, with sensible theme-weighted rarity and appropriate loot (e.g. increased chance in the Obsidian Archive). Do not guarantee a bookshelf every floor.

Source findings — EndlessNative currently guarantees one altar, an inscription, fountain, alcove, shrine, three chests and two special fixtures on every floor. Its placement checks only exact occupancy and can fall back to the entrance. Bookshelves have no generated placement path. Engine::dark explicitly bypasses generated floors.

Save compatibility — Generation is deterministic and existing archives store state by generated fixture/encounter indices, so changing the generation sequence in place would corrupt existing expeditions. Introduce a generation revision or equivalent per-floor compatibility mechanism; preserve all previously generated/visited floors and their contents, lock states, coordinates, explored tiles and discoveries. New rules may apply to unvisited depths or new expeditions. Test migration on old multi-depth saves, revisits and multiple seeds; verify density, altar frequency, bookshelf reachability and darkness coverage statistically.

## 05 · Minimap legibility

Pinned · Open

Simplify dungeon feature icons into readily distinguishable abstract monochrome symbols at minimap scale. Preserve detailed first-person and Codex illustrations. Shrink the white facing arrow inside the party's bold black dot so the dot is the dominant shape. Keep orientation unambiguous. Test all four facing directions and marker visibility on occupied tiles, small minimaps and full maps.

## 06 · Spellcasting feedback

Pinned · Open

Replace generic caster-casts-spell messages with concise, atmospheric descriptions that name the caster, spell, relevant target and actual outcome. Example: "Theron casts Restore on Aldric. Wounds close and a curse lifts." Only describe healing or conditions actually affected, and distinguish partial effects, resistance, immunity and no-effect results. Provide equivalent feedback for spells cast from scrolls and implements. Ensure results remain readable before foe actions or turn progression overwrite the message. Keep text within the handheld combat log budget.

## 07 · Mana potion target navigation

Pinned · Confirmed code-level cause consistent with report

Morwen cannot navigate to herself from Theron in the combat target grid when the other two heroes have no MP pool. UI::build disables those two heroes and gridMove searches only along the currently selected row or column, so diagonal eligible targets can be stranded.

Allow the player to highlight any party member in ally targeting, including unavailable targets. Clearly indicate ineligibility and explain it on confirmation (e.g. "Aldric has no MP pool." or "Morwen's mana is already full."). An invalid confirmation must not consume a potion, MP, action or turn. Verify all four slot positions, diagonal movement, self-use, full MP, zero max MP, dead allies, cancel and known versus unidentified potions. Keep other combat action validation intact.

## 08 · Harvested and looted feature artwork

Pinned · Open · Mel's playtest feedback

Draw state-specific first-person variants for the mushroom patch (picked caps, only remnants), crystal formation (broken/stubbier crystals or drained appearance), alchemy table (bottles removed), and bookshelf (empty/mostly empty shelves). Keep the feature recognizable while clearly communicating that there is nothing left to acquire. Audit other one-use features for comparable misleading visuals where practical. Retain full illustrations in the Codex.

Source finding — Game::fixture and extraAction already maintain per-feature used flags; Engine::featureArt currently only changes lever art. Connect rendering to the saved used state rather than creating a second independent loot state. Account for both custom and Endless fixtures, wall and floor art, and generated map markers where applicable. Keep intact art when loot acquisition fails (e.g. full pack). Test all four features before and after interaction, after save/load and floor revisit, and in the physical e-ink viewport.

## 09 · Slot machine feedback

Pinned · Open · Mel's playtest feedback

Every valid spin should visibly acknowledge the action before showing the payout, including repeated identical outcomes. Suggested presentation: show “Spinning...” for roughly one second of actual visible display time, then the existing result, with at most two refreshes per spin; avoid frame-by-frame reel animations on e-ink. Lock out or discard repeated spin inputs during the reveal. Insufficient funds should show the existing error immediately without spinning. Preserve the 5-gold price, existing odds and payouts. Resolve/account for each accepted wager exactly once and avoid replay or double charge on interruption. Test consecutive equal payouts, rapid taps, insufficient gold, jackpot and refresh behavior on hardware.

## 10 · Shrine blindness purification

Pinned · Confirmed current behavior · proposed correction

Mel used a shrine but her party member remained blind. Game::fixture currently heals 4 HP and clears only poison and paralysis for living party members; the Codex currently explicitly lists those two conditions. Blindness is therefore not removed by the shipped implementation, despite the broad “heals and purifies” message.

Recommended correction for this patch: also clear blindness on living party members, retain current HP restoration and one-use behavior, and update Codex and result feedback to match. Keep curse/equipment bindings and other status rules unchanged for now so shrines do not accidentally displace Restore, temple services or altar rituals. Verify blinded living and dead members, multiple conditions, healthy members, spent shrine behavior and save/load. Review expanded purification separately if desired.

## 11 · Endless inscription variety

Pinned · Open · Mel's playtest feedback

EndlessWorld::prepare currently assigns the exact same “The deep stone remembers the vanished party.” inscription on every depth. Add a modest pool of original, atmospheric inscriptions, with theme-appropriate entries for the six dungeon environments. Suggestions: approximately 3 per theme plus a few shared writings; include traces of previous expeditions, warnings, unsettling mysteries and fragments of history. Avoid implying mechanics that do not exist or guaranteeing useful hints every time.

Choose deterministically from seed, depth and theme without advancing the historic layout RNG stream. Integrate with the generation compatibility plan from item 04 so previously visited/discovered floors retain their original lore. Append stable Codex story IDs within the available 64-bit discovery budget; never reorder existing entries, and consolidate identical text. Test diversity across many seeds/depths, consistent text on revisit, old save migration, discovery persistence and text fit on the handheld.

## Deferred to v0.2.8.3

Empty flasks and fountain bottling, and quarter-bottle potion weapon coatings, are deferred by agreement. See HollowKeep_v0.2.8.3_Playtest.md for the complete design notes and test requirements. The mana potion targeting fix stays in this release.

## Playtest observation · Depth sentinel

Eric defeated his first Depth Sentinel. The initial encounter was intimidating, with approximately twice his fighter's health. This is positive feedback on the intended tension of guardian encounters. No balance change requested. Preserve the feeling of danger and accomplishment, and continue collecting feedback.

## Scope note

Agreed scope (2026-12-21): prioritize battery charging indication, diagnostics and safe shutdown. Retain items 01–11, including shop safeguards, Endless generation refinements, minimap legibility, spellcasting feedback the mana potion navigation bug, and Mel’s feature-state, slot-machine, shrine and inscription refinements. Defer the linked potion gameplay systems to v0.2.8.3 to keep this patch manageable. No firmware implementation has been requested by this scope decision alone.
