# The Hollow Keep Native v0.2.6 — The Living Town

Based on hardware-playtested v0.2.5.1. The Greyhaven list is replaced by a selectable illustrated town map. No new save format, storage partition, hardware driver, combat, or economy rules are intended. The Inn now requires a deliberate confirmation before using the original rest/advancement routine.

## Upgrade
Back up Flash and SD expeditions. Open `HollowKeep_Native_026/HollowKeep_Native_026.ino` in Arduino IDE. Retain ESP32S3 Dev Module / Bluepad32 4.1.0 / 8 MB Flash / OPI PSRAM / 240 MHz / GxEPD2 1.6.9 and the bundled partition CSV. **Erase All Flash Before Sketch Upload: Disabled.** No partition migration is intended. The prior 512 KiB LittleFS and 7.375 MiB application partition remain unchanged.

## Greyhaven
- D-pad selects a location spatially; A visits it. The inverted label indicates selection. All ten original actions are reachable, including the eight physical destinations (Keep, Inn, Temple, Shop, Party, Inventory, Codex, Guild) and the Save Expedition / Main Menu footer selections. START saves using the original shortcut. The map shows the selected location's purpose and a one-line last-event message.
- At the Weary Lantern, Bram asks whether the company wishes to stay. The default selection is Return to Greyhaven. A on Stay the night (5 G) calls the existing inn routine, restores living adventurers' HP/MP and advances eligible adventurers, then returns to town. Entry and cancellation do not spend gold or heal. Stay is disabled without sufficient gold or a living party. A victory-specific greeting is shown after the campaign is won.
- Sister Elspeth greets the company at the Temple, with a different greeting for a fallen member; the existing resurrection, affliction removal and appraisal actions are unchanged.
- Osric greets the company at the Provisioner; Buy and Sell still open their original interfaces.
- Captain Harlan and Archivist Edwin appear beside the Guild roster and town Codex categories. All their existing actions remain available. The dungeon Codex retains the original list.
- Party and Inventory retain their full-width functional screens. Keep still enters the dungeon directly. New dedicated scene art for those three destinations is deferred.
- Artwork uses small C++ line primitives, no bitmap assets or additional framebuffers. Map and illustrated service selection refresh the full display in partial-refresh mode to avoid stale highlights; smaller dirty regions and artistic refinement are future work. No animation or movement simulation.

## Hardware acceptance
1. Compile/upload without erase; verify 0.2.6 title and startup banner.
2. Load a saved Campaign and Endless expedition from Flash and SD. Verify the map, labels, gold and D-pad navigation. Test each destination and return route.
3. Enter Inn with injured characters, cancel with B or Return; verify gold/HP/XP unchanged. Confirm one stay and verify exactly 5 gold deducted, healing and eligible advancement. Verify insufficient gold cannot charge. Check the victory greeting if loading a won campaign.
4. Verify Temple fallen-member greeting, resurrection/affliction removal/appraisal, Shop buy/sell, Guild recruit/rename/swap, Codex, Party, Inventory and dungeon entry.
5. Save using the footer and START, power-cycle, verify state; Main Menu returns to title using existing save protection.
6. Verify SD workshop and Save Manager remain functional. Monitor M serial diagnostics and responsiveness during repeated visits.

## Validation and limitations
See TEST-RESULTS.txt for captured host test results. The host display mock does not reproduce e-ink rendering quality or refresh timing. The vector artwork is intentionally simpler than the earlier generated concepts. Actual ESP32 compilation, physical rendering and extended memory/stability validation are pending. The implementation does not add playable custom adventures, timestamps, or a dialogue engine. Existing storage and power-loss limitations are unchanged. Historical README files describe earlier releases only.
