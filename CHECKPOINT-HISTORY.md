# Hollow Keep v0.2.4 — storage checkpoint 1 (HOST TEST ONLY)

Not a stable release or a recommended flash for valuable saves. The recovered checkpoint is the base. The sketch folder remains HollowKeep_Native_024. The inherited 0.2.3 README is retained for hardware reference only.

Changes: protect active SD routing during mode switches and internal scans; suppress internal mode marker writes from SD; restrict export to inactive sessions and slots 1–4; bound copied file sizes; validate imported draft connectivity before publishing; preserve working draft on failed load; verify draft writes by byte readback. New host regression exercises campaign victory export, independent SD mutation, removal and failed title return. Existing codecs unchanged.

Run `bash test.sh` from this directory. See TEST-RESULTS.txt for actual results. The host mock does not model FAT power loss or full media.

Remaining: complete named save manager, persistent IDs, reverse copy, move, rename, delete, Save As, recovery, transactional Endless archives and validation, multiple named workshop templates and playable custom adventures. Existing SD export can leave incomplete directories; floor archive completeness is not guaranteed. Draft write verification does not make overwrites atomic. Existing reset/initialize controls remain dangerous. No real legacy fixture from Mel or ESP32 build/hardware test. Do not flash on Mel’s device yet. Before eventual hardware tests back up full current flash, preserve partition layout, disable erase-all-flash, never initialize/reset as an upgrade step. Roll back using original 0.2.3 source and preserved flash backup if needed.

## Checkpoint 2 — Endless archive integrity

Exports preflight the newest valid Endless party record and require a valid archive for each other depth through furthest. Current-depth state is in the party record; if current-depth archive files exist, at least one must validate. This is conservative legacy handling, with a 4096-depth safety limit. Each floor is checked for seed, depth, CRC and payload bounds. Only valid A/B files are copied. Destination record and archives are decoded again before publishing the existing ready marker. Loading SD Endless records uses the same preflight. Travel refuses missing or corrupt previously visited destination archives. Partial exports are not published but may occupy a slot; no automatic cleanup is performed. This is not a multi-file atomic transaction or proof against FAT power loss. Legacy internal load behavior remains unchanged. Full Save Manager, playable custom adventures and firmware/hardware validation remain outstanding. Do not flash onto valuable saves without a full flash backup. No actual Mel save fixture was supplied.

Host runner now uses -O0 for practical runtime. All 16 suites passed; see TEST-RESULTS.txt. The new test simulates a short write, missing and corrupted archives, successful export, independent SD play and persisted chest state. Arduino CLI is unavailable; no firmware binary is included.

## Playtest 2 physical acceptance and Playtest 3
Eric reported all 12 p2 hardware acceptance checks passed, including compile/upload, HSPI mount/retry, campaign/Endless SD copy, independent progress, power-cycle persistence, and Workshop archive/load. Mel's actual originals remained intact. P3 preserves hardware settings, adds signed route slots, manager menus, name and ID sidecars, verified copies, confirmed managed move/delete and regression suite. Legacy move/delete intentionally locked for p3. See current README for remaining limitations.

## v0.2.5 Checkpoint 1
Host-tested interface and dynamic expedition storage increment from p3. Shared QWERTY keyboard, main/system menu split, six-tile streamed directory browser, no four-slot managed copy allocation cap, 32-character expedition names with p3 metadata reader. 20/20 host suites passed. Guild, unrestricted legacy deletion, dynamic dungeon templates and target validation remain outstanding.

## v0.2.5c2 — Guild and Saves

Based on hardware-accepted c1. Versioned sketch/folder, legacy move/delete, independent new managed expeditions, versioned roster codec with previous records readable, Guild, named dungeon snapshots with level-one preview tiles and legacy archive discovery. Twenty-three host suites pass. Hardware acceptance pending; format/reset still locked, no in-place named dungeon archive overwrite, no timestamps or custom playable adventures. See current README and TEST-RESULTS.

## v0.2.5 proper
Based on c2 (26/26 user-reported physical acceptance checks). 512 KiB LittleFS in an 8 MiB single-app layout; explicit one-time destructive upgrade procedure. SD-only named archives and working draft, flat Greyhaven Party/Inventory navigation, Guild before Save Expedition. Host regression release025 added. Target compilation and physical acceptance pending.

## v0.2.5.1
Combined PSRAM relocation and diagnostics; 25 host suites passed. Target validation pending.

## v0.2.6 — The Living Town
Hardware-playtested 0.2.5.1 baseline. Selectable vector Greyhaven, free Inn entry and explicit rest confirmation, named service NPCs and contextual greetings, illustrated Temple/Shop/Guild/Codex. No save codec or partition changes. Target compilation and physical display acceptance pending.

## v0.2.6.2 — Life in Greyhaven
Open eight-location map, Lodgings and Town Gate submenus, outline-only map art and selection, distinctive building/portrait details, contextual greetings and twelve free rumors. Smaller map selection refresh region. No save/partition changes; 26 host suites and focused ASan/UBSan test passed. ESP32/hardware validation pending.

## v0.2.7 — Adventurers & Expeditions
Restored inverted town label; neutral NPC eyes; 32 selectable vector portraits, persistent character portrait IDs, default Elara, Party ledger tabs with continuous bars/values; device-local NVS recency clock, named cross-media Continue with ambiguity picker, independent victorious-party import from Flash/SD. Expanded gameplay codec by 96 bytes while retaining previous formats. All 28 host suites passed, including actual 0262-generated synthetic roster and Endless fixtures. Target and physical tests pending. No partition or hardware changes.

0.2.9 - The Dungeon Has A Voice: audio engine integration, NVS audio preferences, event-driven cues and intermittent music/ambience; 38 host suites and 10 ASan/UBSan suites passed. No save schema or partition changes. Physical compile and acceptance pending.
