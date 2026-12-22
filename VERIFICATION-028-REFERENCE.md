# Hollow Keep v0.2.8 verification

The source baseline was HollowKeep_Native_027.zip, SHA-256 `77f984fe62e8959fe454996ce1dc9a12bee354c17d50a5ef1af00b09282acc73`. The baseline was run separately before development. All results below use Linux host builds with Debian GCC 14.2.0 and simulated hardware.

| Check | Outcome | Evidence |
| --- | --- | --- |
| Untouched v0.2.7, bash test.sh | 28/28 passed | BASELINE-027-RESULTS.txt |
| Final v0.2.8, bash test.sh | 33/33 passed | TEST-RESULTS.txt |
| Five new suites, ASan and UBSan | 5/5 passed | SANITIZER-RESULTS.txt |
| LeakSanitizer | Unavailable under process tracing | Initial run stopped at leak detection. Reran with leak detection disabled. |
| ESP32-S3 build, binary size and upload | Not performed | No Arduino CLI, board core or Xtensa toolchain installed |
| Physical device acceptance | Pending | Checklist below |

Run `bash test.sh` from the extracted archive root. For the additional checks run `ASAN_OPTIONS=detect_leaks=0 bash sanitize.sh`. On a host that supports leak detection, omit that environment setting. The inherited tests now use the matching sketch path, dynamic record lengths, genuine ownership operations, revised menu positions, potion action selection and new tab directions. The obsolete exploration-only record rejection remains covered.

## Coverage

- **migration028** loads campaign and two-depth Endless fixtures made by the actual v0.2.7 host sketch. It exercises Flash and SD, 16 reserves, portrait IDs, charges, pawn, plate recovery, recency, old and new archive reads, interrupted writes, independent import, duplicate IDs and truncation. Earlier fixtures cover v0.2.3 and v0.2.6.2. No player's real save was used. To regenerate the 027 fixtures, place the original extracted baseline in a sibling folder named `base` beside this extracted release named `rel`. From base run `c++ -std=c++11 -I. -Itests/stubs016 ../rel/tests/legacy027/generate.cpp HollowKeep_Native_027/HKRefreshPanel.cpp -o /tmp/hkgen` and run `/tmp/hkgen` on a disposable copy.
- **ritual028** exercises 404 distinct instances, repeated rites, all 14 effects, armor penetration, two identical weapons, binding release, Shrine healing, pressure plates, merchant and roster transfers, save/reload, independent assignment and simulated allocation failure.
- **content028** checks all 76 new illustrations for distinct segment data and coordinate bounds, the roster counts, class masks, rank rules, monster pools, feature use, vendors and loot distribution. The ordinary shallow roll produced 1,004 legendary results in 20,000 rolls. Across 200,000 rolls at depths 1 and 40, all 180 real items appeared. The wandering simulation produced 305 drops in 5,000 victories. Source numbers 0–4 in the log follow the table in README.md. The inherited Endless suite also checks 1,000 generated floors.
- **alchemy028** covers appearance permutations, knowledge, identification and purchase, all drink effects, burning after reload, four hostile throws, hit and miss costs and immunity.
- **interface028** tests 128 queued Greyhaven paths, including 88 selection changes, refresh bounds and destination actions. It covers the journal, ledger memory, unavailable spells, targetless casting, cancellation, altar naming, combat self and companion targeting, unknown filtering and five workshop brushes. The stub checks requested windows and selected screens. Physical ink, latency, clipping and ghosting need device testing.
- The partitions, HKRefreshPanel driver, physical controller, battery monitor and recency implementation were compared byte for byte to v0.2.7. Display FSPI and SD HSPI remain separate. SD uses CS10, SCK39, MISO13, MOSI40, power42 and 4/1 MHz fallback.

## Save format and limits

The reader retains the three combined record sizes supported by the supplied baseline, 14,026, 17,002 and 17,098 bytes, plus the 20-byte Endless trailer where applicable. Historical offsets use 123 items, 18 monsters and 128 packed records. The older unversioned exploration-only data that v0.2.7 already rejected remains unsupported.

The new HKG8 envelope has a 17,926-byte base plus 128 bytes per allocated instance slot, including reusable holes. Endless adds 20 bytes. New floor archives use HKF3 with 16-bit vendor slots. HKF2 is validated before widening. The exploration payload is unchanged. Save writes rotate slots with CRC verification. Save Manager still validates the managed destination before publication. Recency uses the existing device-local NVS clock. A failed or unavailable clock may require manual selection. Copies preserve the original history and can diverge. No live trading is supported.

Type IDs 0–122 keep their prior positions. New IDs start at 123. Migration materializes mundane weapons from inventory, equipment, pawn and plates with zero historical kills. Existing potion discoveries and possession carry forward. The first recorded wielder may be the wearer at migration. An old snapshot has no earlier weapon history to recover. New weapon IDs use random 64-bit values on ESP32. Validation rejects duplicates within a record. Altar choices derive from the persisted expedition key, depth and fixture index. Import creates a new expedition key, retains old gear origins and potion knowledge, and recovers campaign plate weights to the imported pack.

Instance and long-list storage grow in PSRAM. A record-size safety budget tied to the flash volume permits 3,939 instance slots. The original per-type stack ceiling remains 999. Internal flash space for two slots, other saves and floor archives can run out earlier. Prefer SD for long expeditions. Check save confirmation before switching off. The existing multi-file archive process cannot guarantee recovery from every power failure.

The memory suite reported 681,820 bytes of host workspace allocations at startup. A separate host `-Os -fstack-usage` compile of interface028 reported 2,288 bytes for the largest individual frame (generateDraft) and 1,056 for decodeGame. These are individual host frames, not target stack high-water measurements. Target PSRAM, internal heap, stack margin, firmware fit, real media behavior and gameplay balance remain unverified.

## Hardware acceptance checklist

- [ ] Back up Flash and SD. Confirm board, flash, PSRAM, serial and upload settings in README.md. Disable erase, compile, record binary size, upload and check the v0.2.8 banner.
- [ ] Check System > Memory status before and after a large load, repeated floor travel and save copies. Confirm controller, battery indicator and both storage buses.
- [ ] On duplicate legacy Campaign and Endless saves, compare gold, roster, classes, spells, portraits, active and reserve gear, charges, plates, pawn, explored floors and used features. Save, power cycle and revisit.
- [ ] Alternate fast corner moves with taps during partial refresh using both physical and Bluetooth controls. Verify one inverted label, no stale labels, correct hint, and A opening the pictured location.
- [ ] Exercise both shortcuts in nested menus. Check B, free cancellation, hero/tab memory, bars and values, disabled spell reasons and all text at 400×300.
- [ ] Try potion identification, self and companion use, combat hit and miss, unknown filter and known stock. Do a Shrine visit and test both ritual options on separate altars. Name, stack, swap, pawn, buy back, place, recover and reload a weapon.
- [ ] Check enemy art, behavior, treasure, Codex, each new feature and workshop marker. Confirm archive use persists after leaving and returning.
- [ ] Verify SD-only Continue, equal-recency picker, copy and move on disposable saves, and independent Campaign-to-Endless import. Keep the original backups until all checks pass.
