# Hollow Keep Native 0.2.8.2 — verification

## Provenance and commands

Extracted the complete HollowKeep_Native_0281.zip baseline before changes. Ran its unmodified 34 host test groups; see BASELINE-0281-RESULTS.txt. All 34 passed. The release test runner adds refinements0282 and retains the prior 34 groups. Adjusted previous assertions only where the requested behavior changes (title row count, arrow size, stable inscription ID and four additional art variants). The tests use a C++11 host compiler and Arduino/SD/e-ink mocks.

Run `bash test.sh` and `ASAN_OPTIONS=detect_leaks=0 bash sanitize.sh` from the extracted package root. LeakSanitizer is disabled because it fails under this execution environment's tracing; AddressSanitizer and UndefinedBehaviorSanitizer remain active. See TEST-RESULTS.txt and SANITIZER-RESULTS.txt for actual outputs. Historical results are retained with reference filenames.

## Save and generation compatibility

- The game envelope has a new signature (0x3a474b48); record size and the exploration envelope are unchanged. The previously reserved game word holds a cutoff encoded as legacy highest depth + 1, with 1 for entirely revised expeditions. Old records decode with zero, and the first actual Endless load initializes the cutoff using the old record's furthest depth. The decoder checks the cutoff against the archive depth limit and the metadata's furthest depth. This permits unchanged legacy floor archives to coexist with newly generated floors in the same expedition.
- Legacy generation is unchanged by default (including historic RNG draws, positions and fixture IDs); new floor generation deterministically post-processes the legacy geometry, relocates fixtures with separation and reserves gate levers/guardian fixtures. Optional objects are omitted if no valid position is available. Old floor state bytes are not reindexed or rewritten simply by reading. New story IDs are appended, not reordered.
- Actual baseline-generated synthetic 0.2.8.1 records are shipped under tests/legacy0281 (generator included, compiled against the original 0.2.8.1 sketch). Tests preserve named weapon identity, legacy floor state, chest flags, visited floor positions, revised-floor state after travel/save/reload, and managed flash/SD copies. Existing 0.2.3, 0.2.6.2, 0.2.7 and 0.2.8 migration fixtures remain in regression tests. The user's real saves were not accessed.
- Alternate-slot writes with checksums and read-back verification remain in place. Back up both SD and flash before flashing; never downgrade over the new saves or mix archive generations.

## Revised generation sample

25 seeds × 40 depths (1,000 floors):
- 213 altars (21.3%)
- 280 bookshelves (28.0%)
- 461 dark floors (46.1%)
- All 18 original inscriptions sampled.
- Total generated fixtures 10,290 vs 14,195 old (approximately 27.5% fewer, includes stairs).
- Test checks deterministic repeat generation, separated fixture positions, reachable fixtures and foes, chest correspondence, sentinel gating, and torch clearing of darkness. This is a finite statistical sample, not exhaustive over all seeds/depths. The campaign geometry remains unchanged.

## Hardware

The MAX17048 CRATE register 0x16 reports the trend in state of charge, not USB/charger connection or battery current. Thresholds are initial tuning choices. Source: Analog Devices MAX17048/MAX17049 datasheet (https://www.analog.com/media/en/technical-documentation/data-sheets/max17048-max17049.pdf), CRATE section.
Shutdown is logical/manual: after successful save verification, the synchronous SD/LittleFS unmount APIs return no separate hardware success/error status. The game performs a full farewell refresh, hibernates the panel, and then blocks inputs until restart. It cannot physically switch off the board. Unexpected battery removal may discard progress since the last verified save, as before.

No ESP32 toolchain/real panel available here. No target firmware binary, flash size, real SD unmount, battery-rate sensing, e-ink legibility, or charge threshold timing is claimed verified on device.

### First hardware acceptance pass
1. Back up complete flash and SD; install with erase disabled and bundled partition settings.
2. Boot with the gauge disconnected then connected; check System > Memory status and icon. Plug/unplug charger and observe across multiple 30-second reads. Check low battery without intentionally over-discharging the cell.
3. Load duplicate existing campaign and Endless saves; compare older explored floors, inventory and Basilisk Bow history. Descend beyond the prior deepest level, leave/revisit and reload.
4. Inspect purchase and sale/cancellation, mana potion diagonal targeting, shrine cure, spent fixtures, slot reveal, spell messages and map arrow at 400×300.
5. Return to Main Menu, select Shutdown, wait until the final screen is fully drawn, then power down using the physical switch. Restart, confirm both saves remain readable and the card is undamaged. Repeat on a test copy without SD.
6. Continue longer-term balancing on altar frequency, potion access, darkness, and feature density. Potion expansion is intentionally deferred.

Final results: 35/35 host test groups and 7/7 ASan/UBSan groups passed. Leak checking disabled for the sanitizer run due to the execution environment.
