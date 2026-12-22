# Hollow Keep Native v0.2.8.1 verification

The baseline was HollowKeep_Native_028.zip with SHA-256 `2f3408322a418292895e8a9e213028a13a1820a15c7365f1e8648a702178be0a`. The release contains the complete Arduino source sketch, driver, vector data, partitions, host tests and test fixtures.

## Host checks

| Check | Result | Evidence |
| --- | --- | --- |
| Original v0.2.8 host suites | 33/33 passed | BASELINE-028-RESULTS.txt |
| v0.2.8.1 host suites | 34/34 passed | TEST-RESULTS.txt |
| AddressSanitizer and UndefinedBehaviorSanitizer | 6/6 passed | SANITIZER-RESULTS.txt |
| ESP32-S3 compile, binary size and upload | Unverified | Arduino CLI, board core and target compiler unavailable |
| Physical e-ink, controller, Flash and SD | Unverified | Hardware checklist below |

Run `bash test.sh` from the extracted package root with a C++11 compiler. Sanitizer checks use `ASAN_OPTIONS=detect_leaks=0 bash sanitize.sh`. Leak detection was disabled under process tracing. The tests used GCC 14.2, simulated storage, display and controller interfaces. The scripts compile each suite separately. LAYOUT-RECHECK.txt records nine suites recompiled after the final enemy-card spacing adjustment. Save fixtures are synthetic.

The new suite is tests/test_qol0281019.cpp. Tests that previously selected the second Endless menu route now exercise direct continuation and the X shortcut. The item count includes one additional mushroom, obtainable from a patch and excluded from ordinary loot. The existing loot sampling checks still cover all 180 random items.

- Generated v0.2.8 Campaign and two-depth Endless records using the old sketch and tests/legacy028/generate.cpp. The campaign fixture gives Elara an Ash bow named Basilisk Bow with Binding and 17 kills. Checked its name, identity and blessing after migration and another save/load. Verified separate chest flags and consolidated discovery pages. Checked recovery of the previous floor’s inscription and fountain before revisiting.
- Checked the title with no saves, Flash, SD alone and tied records. Exercised the expedition picker, world seed route, victorious import and interrupted writes.
- Exercised a pack with over 500 rows, button and edge paging, wraparound, cancellation, weapon inspection, torch consumption, appearance sorting and independent wand charges. Checked actor and ally targeting, live codes and all 18 concurrent effect labels.
- Checked failed and successful harvesting, unchanged party and game RNG on pickup, a floor archive round trip, identification routes, cancellation and a chosen recipient. Checked door and elevator interactions.
- Checked all 181 obtainable item plates for bounds, nonempty linework, distinct geometry and the old question-mark shape. Verified illustration lookups for all 31 guides and 25 stories. Reviewed an item contact sheet and representative 400×300 host drawing commands with substitute fonts. A three-enemy layout exposed clipping of The Nameless Warden. A third line now fits above the round label and the test checks the final word.

## Save compatibility

The HKG9 envelope adds 36 bytes to the HKG8 party record. Its base is 17,962 bytes plus 128 per allocated instance slot. Endless retains its 20-byte trailer. The five existing item arrays each gain one word for item 182. Two 64-bit fields track guide and story discoveries separately. All 182 original item definitions are byte-for-byte unchanged. Existing weapon identities, floor layout generation and floor archive formats are retained. The partition table, controller and display drivers match the baseline. All 23 distinct Campaign narrative passages and both Endless stories have entries.

The reader accepts HKG8 records and the earlier combined records supported by v0.2.8. It merges recorded feature discoveries from the current floor and valid prior Endless archives, preferring the latest valid slot for each prior depth. Earlier builds did not record every special interaction. For example, an elevator may need to be used again. An unreadable archive cannot supply discoveries. No individual chest contents or states are merged. The initial migration scan is bounded at 4,096 depths. Extremely deep expeditions were not timed on hardware.

Continue to keep backup copies. The new game writes the alternate slot with checksum verification. Older versions cannot read HKG9. See README.md for rollback. The physical partition layout is unchanged. The per-stack ceiling remains 999 and available Flash or SD space still limits save capacity. Real power-loss recovery remains untested.

## Hardware checklist

- [ ] Back up internal Flash and SD. Use the board settings in README.md and leave erase disabled. Check the app fits, the v0.2.8.1 banner appears and PSRAM initializes.
- [ ] On duplicate saves compare party, named weapon history, reserve roster, campaign position and prior Endless depths. Save, reboot and revisit an archived floor.
- [ ] Check one Endless entry and X options with both media. Confirm a tie opens the picker.
- [ ] Verify CUR and WAR on Aldric and PAR on Theron. Check contrast, HP, MP, the active hero, curing and expiry with three enemies present.
- [ ] Turn pages quickly with the physical D-pad. Check inversion, queued moves, partial refresh and ghosting. Cancel a potion target, then administer to self and ally.
- [ ] Check the nine replacement illustrations, hidden unknowns, mushroom persistence and the Lore and Dungeon Features pages. Confirm a second chest retains its own state.
