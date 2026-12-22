# Hollow Keep Native 0.2.8.3 — verification

## Provenance

Extracted the complete unmodified HollowKeep_Native_0282.zip baseline before implementation. All 35 baseline host test groups passed (BASELINE-0282-RESULTS.txt). The release runner retains those groups and adds potions0283. All 36 release host groups and all 8 ASan/UBSan groups passed (both exit status 0). Content assertions were updated only for the intentionally appended Empty flask item and its Codex illustration, and the flask is excluded from the random-loot coverage assertion because it is not in a loot tier.

Run `bash test.sh` and `ASAN_OPTIONS=detect_leaks=0 bash sanitize.sh` from the extracted root. These are C++11 host builds using mock Arduino, SD, flash, controller and e-ink APIs. LeakSanitizer is disabled because it is unreliable in the traced execution environment, while ASan and UBSan remain enabled. Actual outputs are in TEST-RESULTS.txt and SANITIZER-RESULTS.txt.

## Save compatibility

- New game envelope signature 0x3b474b48. Appends one item to the existing stable item IDs, five per-item words, and 48 quarter-bottle count words (212 additional fixed bytes). Packs coating ID and remaining uses into high bits of each copy's existing type word; no additional serialized per-copy words. Existing signatures 0x39474b48, 0x3a474b48, 0x38474b48 and supported older records retain their original interpretation. CRC, sequence order, alternate-slot write/readback, partition size, archive format and Endless legacy cutoff remain unchanged.
- Old records initialize quarter bins and coatings to zero, so all existing bottles are full. Decoder rejects impossible partial counts and invalid coating values/uses on even a checksummed record.
- The new tests use actual records generated against the unmodified 0.2.8.2 baseline (tests/legacy0282, generator source included), with a blessed named bow, kill history, floor archive and revised depth boundary. Older migration fixtures and managed Flash/SD copy tests continue to run.
- Actual user saves were not accessed. Back up full SD and flash before flashing. Never downgrade over migrated saves without restoring the matching backup.

## Design decisions and limitations

The six fountain outcomes preserve the broad effect categories of the old fountains, not their precise numeric effects. Fountain liquid is a deterministic hash of expedition origin, floor and feature ID. A draw uses normal potion identification semantics. Bottling is automatic if a flask is present, and direct drinking is offered if none is present. No optional direct drink with a flask, partial potion sale, or partial plate weight in this release. A final drain is refused if the empty-flask stack is at capacity (999). Harmful coatings require prior identification, use normal immunities/saves, cannot stack on a weapon, and replace any existing coating only after confirmation. Coating duration and damage tuning require real campaign balance testing; numerical potion scaling rounds up to a whole unit, with full binary cures. Healing/cure fractions are supported by the codec and effect system even though this release only allows hostile potions to be partially drained by coating.

Original generated artwork is converted to a 400x224 native monochrome bitmap with thresholded ink and clean margins, embedded in FarewellArt.h. farewell-native.png is the exact bitmap for reference; no SD dependency. Host rendering validates bitmap bounds and text presence. Earlier shutdown tests exercise cancellation, save failure, successful farewell, input lock and SD unmount. Physical legibility and power-off timing are not verified here.

Arduino CLI/ESP32 toolchain is unavailable in this environment. No ESP32 compile, upload, flash-size measurement, electrical validation or physical acceptance was performed. Host mocks do not model real FAT power loss or the physical panel's refresh/ghosting. Verify on duplicate saves first.
