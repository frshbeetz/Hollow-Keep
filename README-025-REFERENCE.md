# The Hollow Keep Native v0.2.5 — The Proper Saves Release

Source release based on v0.2.5c2, which passed all 26 user-reported physical acceptance checks. This release changes the internal partition table and town navigation, and makes custom dungeon persistence SD-only. It retains c2's gameplay and save record formats, dynamic expedition manager, Guild, reserve roster, keyboard, and dungeon previews. The new firmware has not yet been compiled against or tested on the physical ESP32-S3 in this environment.

## IMPORTANT: one-time destructive internal flash upgrade

Unlike the c2 upgrade, this release intentionally changes the internal filesystem layout. **Back up all data first. Internal saves, internal dungeon archives, the old internal working draft, and NVS settings (including Bluetooth pairings) may be lost. Do not proceed until you have verified your SD campaign and Endless copies in c2, and archived any wanted internal-only dungeon to SD.** The user accepted loss of internal saves for this release. The SD filesystem is not formatted by this firmware. Nevertheless, back up the entire SD card to a computer and remove it while the handheld is powered off before reflashing.

1. Extract to a fresh directory. Open `HollowKeep_Native_025/HollowKeep_Native_025.ino` in Arduino IDE. Keep the accompanying `partitions.csv` in the sketch directory; do not substitute an old CSV. Arduino-ESP32 supports a sketch-local partition CSV. Select Custom partition scheme if your installed board exposes it; otherwise keep the working scheme and verify that the sketch-local CSV is used (enable verbose compilation and inspect the build partition CSV or generated partition binary). If the installed board package does not honor the sketch-local CSV, stop and resolve that before erasing or uploading. Reference: https://docs.espressif.com/projects/arduino-esp32/en/latest/tutorials/partition_table.html
2. Retain ESP32S3 Dev Module, Bluepad32 4.1.0, 8 MB physical flash, OPI PSRAM, 240 MHz CPU, 230400 upload speed, 115200 serial monitor, GxEPD2 1.6.9, and existing wiring/controller settings. Verify/compile first. The physical flash size MUST be 8 MB. A board-defined reported maximum program size may still reflect the selected menu scheme rather than the sketch-local CSV; the new actual app partition is 0x760000 bytes. Do not switch to an incorrect physical flash size to change this number.
3. After confirming backups and successful compilation, use **Erase All Flash Before Sketch Upload: Enabled for this one upload only** to eliminate stale filesystem data and apply the new partition table. This erases the ESP32's onboard flash, not the removed SD card. Upload. Restore the erase setting to **Disabled** for subsequent routine uploads with this same partition layout. If the board lacks an erase setting, use its supported full internal flash erase procedure only after the same precautions.
4. On first boot, the blank internal LittleFS may not mount (no automatic format). Open Main Menu > System > Initialize flash, choose the explicit Initialize unmounted flash confirmation. This operation attempts LittleFS.begin(true) only when the filesystem is not already mounted, and never formats the SD card. Retry mount if necessary. Global Reset saves remains locked. If initialization fails, collect serial logs; do not keep erasing blindly.
5. Check System > Storage status or send `D` at 115200. Expect LittleFS total 524288 bytes (512 KiB raw; usable free space is lower). If the old capacity is reported, stop: the intended partition table was not applied. The title should read `v0.2.5`; the serial banner is `Hollow Keep Native 0.2.5 - Guild and Saves`. Pair the Bluetooth controller again if necessary.
6. Power off and reinsert the backed-up SD card. Restart, open Save Manager, and load the existing SD campaign and Endless expeditions. The existing c2 game and archive codecs are unchanged. Confirm victory, reserve roster, depth, and explored floors. Do not choose the legacy Continue entries expecting them to load SD saves automatically; use Save Manager.

Rollback: reverting the partition layout also requires reinitializing or restoring the matching internal flash backup. Do not treat a normal upload of c2 as a data-safe rollback. Preserve SD backups independently. c2 can read the current expedition record formats, but its default working draft path is different (see below). Firmware before c2 cannot read the c2/new 17 KB roster-bearing gameplay records.

## Partition layout (8 MiB physical flash)

| Name | Offset | Size | Purpose |
|---|---:|---:|---|
| Bootloader/table reserved | 0x000000 | 0x009000 | Reserved |
| nvs | 0x009000 | 0x005000 | Settings |
| otadata | 0x00e000 | 0x002000 | Arduino boot_app0 metadata region |
| app0 (ota_0) | 0x010000 | 0x760000 | Single application slot: 7.375 MiB |
| spiffs | 0x770000 | 0x080000 | LittleFS: 512 KiB |
| coredump | 0x7f0000 | 0x010000 | Diagnostics |

`spiffs` is the partition label/subtype used by Arduino LittleFS. The single application slot is deliberate: maximize content capacity with USB flashing; no second OTA update slot. The boot metadata region is preserved because the standard Arduino upload writes boot_app0.bin at 0xe000. All offsets and lengths are aligned and fit in the 8 MiB device; host tests check this CSV statically, not the actual flashed partition table. This frees 1 MiB previously allocated to filesystem data, plus space previously reserved for a second app slot if the old scheme used one. The actual firmware binary size and board-specific upload behavior must be verified on hardware.

## Changes since c2

- Greyhaven: Enter the Keep, Inn, Temple, Shop, Party, Inventory, Codex, Adventurers' Guild, Save Expedition, Main Menu. Party goes directly to party inspection; Inventory opens directly; B returns to Greyhaven from either. Guild is above Save Expedition. The dungeon Journal's existing Party submenu is unchanged.
- Workshop named archives now go directly to title/author entry for SD. No Flash destination option. The write APIs reject flash archive/draft destinations even if invoked directly. The editor remains usable for temporary editing without an SD card, but cannot persist new or changed dungeons without one. A failure to save shows an SD-specific message; exiting the editor does not guarantee RAM changes will survive a later expedition load or reboot.
- The separate working draft now persists at `/HollowKeep/Adventures/Working.hkdraft` on SD, not `/hk-workshop.bin` in internal flash. Existing SD `Dungeon1–4.hkdraft` and `TemplateN.hkt` archives are still discovered and loadable. Old c2 Flash archives remain readable if somehow retained, so they can be rearchived to SD; no new Flash archive writes are permitted. No automatic migration of old flash archives/draft is attempted because a full internal erase is intended. The legacy game-record draft field remains in the unchanged game codec for compatibility; custom Workshop persistence is SD-only.
- Flash initialization is explicitly available only when unmounted and after confirmation. Normal boot does not auto-format. Global Reset saves remains locked, and individual confirmed deletion in Save Manager remains available.
- Archive, sketch folder, `.ino`, title and serial version labels now consistently identify 025 / v0.2.5.

## Existing functionality and limits

The hardware-validated c2 features remain: independent Campaign and Endless expeditions on flash/SD, verified copying and moves, persistent IDs, 32-character names, dynamic paginated tiles, Guild recruitment with 3d6 in order, four active plus 16 reserve characters, and archive tiles showing title/author/floor count and first-floor geometry. Save records remain 17,002 bytes for Campaign and 17,022 for Endless, with backward-compatible reads of older records. A/B writes continue. 512 KiB raw is roughly 15 campaign expeditions at two 17 KB records per save before filesystem overhead/metadata; actual capacity is lower and Endless archives consume additional space. Prefer SD for large or long-running expeditions. No arbitrary fixed save/archive allocation count; four floors per dungeon and 16 reserves per expedition are intentional limits. Archive snapshots remain immutable; load and archive a revised copy rather than overwrite in place. Real power-loss transaction recovery is not established. Save timestamps and playable custom expeditions remain deferred. See historical c2 README for details of unchanged game functionality; do not follow its obsolete flashing instructions for this release.

## Host tests / hardware acceptance

Run `bash test.sh` from the extracted ZIP root with a C++11 compiler. `TEST-RESULTS.txt` is the captured run. 23 prior suites (updated where navigation/storage policy deliberately changed) plus release025 exercise the new partition CSV, direct town menus, SD-only writes, absent card, and simulated loss of internal flash with both SD save types still loadable. The mocks do not emulate LittleFS capacity, actual flash erase, FAT power-loss behavior, or target compile/link. The physical partition, memory usage, and hardware behavior are not confirmed until the handheld test.

Suggested tests:
- Verify/compile and apply the partition upgrade using the instructions above, with SD card removed during erase. Confirm 512 KiB LittleFS after explicit initialization and restore erase-disabled setting.
- Reinsert SD with power off. Verify both existing SD expeditions load, preserve rosters, victory and Endless floor state, save and reload. Create and reload a disposable internal expedition to verify new flash saves work.
- Verify Party and Inventory are direct Greyhaven entries and B returns to town; Guild precedes Save Expedition.
- Enter Workshop without SD (power off before removal): new named archive and working draft saves should fail clearly, without internal fallback. With SD inserted, archive a dungeon and verify title/author/preview and load; verify working draft survives reboot. Old SD archives should still be present.
