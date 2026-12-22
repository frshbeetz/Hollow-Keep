# The Hollow Keep Native v0.2.6.2 — Life in Greyhaven

Built from the v0.2.6 source. This visual and interaction refinement retains the existing save codec, game rules, partition layout, memory allocation infrastructure and hardware configuration.

## Upgrade
Back up Flash and SD expeditions. Open `HollowKeep_Native_0262/HollowKeep_Native_0262.ino`. Retain ESP32S3 Dev Module, Bluepad32 4.1.0, 8 MB Flash, OPI PSRAM, 240 MHz, GxEPD2 1.6.9, and bundled partitions.csv. **Erase All Flash Before Sketch Upload: Disabled.** No migration is intended.

## Greyhaven
- Eight selectable locations: Keep, Inn, Temple, Shop, Lodgings, Codex, Guild, Town Gate. The central fountain is decorative. No surrounding wall or visible grid dividers. More differentiated outlines, paths, and trees; labels occupy deliberately clear areas.
- D-pad selects a location spatially. A visits. The selected label has a double outline rather than a filled highlight. START retains the existing save shortcut on the town map.
- Lodgings contains Party, Inventory and Return; B from Party/Inventory returns to Lodgings. Town Gate contains Save Expedition, Main Menu and Return. Saving does not leave the gate; Main Menu retains existing save-on-return behavior.
- The Inn retains free entry, default cancellation, a deliberate 5 G stay, and insufficient-gold protection. Hear rumor cycles through twelve lines of lore, gossip, and gameplay hints without modifying game state or charging gold. The rumor sequence starts again on re-entry; rumors are not persisted. No new lore flags or quest mechanics.
- Contextual greetings respond to fallen/injured party members, gold, loot, victory and Endless depth, as appropriate to each NPC. Revised outlined portraits use distinct props and clothing. Lodgings and Gate show building art rather than NPC portraits.
- Map selection refreshes a full-width vertical region covering both old/new labels and the description; no framebuffer addition. Ordinary service menu highlights retain existing UI rendering. No filled vector artwork, day/night cycle, ambient event system, or new gameplay mechanics.

## Hardware acceptance
1. Compile/upload without erase, verify v0.2.6.2 title/banner. Load existing Flash and SD expeditions.
2. Inspect all eight building silhouettes and labels, verify no background lines cross labels and no surrounding wall. Check D-pad navigation and double-outline selection; look for stale marks or ghosting during selection movement.
3. Visit Lodgings, open Party and Inventory, verify B returns to Lodgings then Greyhaven.
4. Visit Town Gate; Save Expedition should stay at the gate. Main Menu should return to title; reload and verify state. Test START save on the map.
5. Visit Inn, hear multiple rumors and check gold/HP unchanged. Cancel and confirm 5 G rest, including insufficient gold and level advancement.
6. Visit Temple, Shop, Guild and Codex. Check artwork, context dialogue, text fit, and existing actions. Enter and return from the Keep.
7. Verify SD saves, Guild roster, Workshop archives, memory diagnostics (M), and e-ink responsiveness.

## Validation and limitations
See TEST-RESULTS.txt. All 26 host suites passed, with town test also passing ASan/UBSan. Host tests use display/storage mocks; physical visual quality, refresh timing and ESP32 target compilation remain unverified. Map navigation is not character walking. No changes to save format or partition table. Historical README files are retained as reference only. Run `bash test.sh` to reproduce host tests.
