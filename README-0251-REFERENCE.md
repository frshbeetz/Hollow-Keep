# The Hollow Keep Native v0.2.5.1 — Memory Optimization

Combined c1/c2 source release based on v0.2.5. No gameplay features or save format changes are intended. The partition CSV and display/controller drivers are unchanged. Host regression evidence is in TEST-RESULTS.txt. ESP32 target compilation and physical memory behavior are not verified here.

## Upgrade
Back up flash and SD saves. Open `HollowKeep_Native_0251/HollowKeep_Native_0251.ino` in Arduino IDE. Use the existing ESP32S3 Dev Module / Bluepad32 4.1.0 / 8 MB flash / OPI PSRAM / 240 MHz / GxEPD2 1.6.9 configuration. Keep the bundled partitions.csv; it is identical to v0.2.5. **Erase All Flash Before Sketch Upload: Disabled.** No repartition or erase is intended when upgrading from v0.2.5 proper. If still using an earlier partition layout, consult README-025-REFERENCE.md before upgrading. Do not follow its erase procedure for a normal v0.2.5 to v0.2.5.1 upgrade.

## Changes
- Engine, Game, UI, Endless world, save/floor/template workspaces and decode workspace explicitly allocated in PSRAM on ESP32, with no fallback into internal RAM. The host build uses malloc instead. These are three long-lived allocations, not a general-purpose dynamic memory pool.
- If required allocations fail, setup stops before filesystem mounting or save writes; the serial log reports the error. A display error screen is not implemented for this startup failure.
- 512-byte stack staging buffers handle bulk filesystem I/O. Hardware drivers and display buffers remain in their previous locations.
- Main Menu > System > Memory status: A refresh, X serial report, B back. Serial M at 115200 also reports during gameplay; startup reports before and after hardware initialization.
- Reports capability-specific heap total/free, low-water mark and largest free block (internal), external heap total/free/largest, requested game allocation bytes/count/failures, and actual running application partition size. Internal heap total is not the compiler's static DRAM budget; do not directly compare these percentages.
- Versioned sketch path and serial/title labels.

## Acceptance
1. Compile, record global variables and program size; upload without erasing. Capture startup serial report.
2. Confirm PSRAM is detected, three game allocation blocks, zero failures. Confirm actual app capacity 7733248 bytes and LittleFS approximately 524288 bytes (D or Storage status).
3. Open System > Memory status, refresh and print serial report. Record internal free/min/largest and PSRAM free/largest.
4. Load existing Flash and SD Campaign/Endless saves, inspect rosters, save/reload, copy and move disposable saves, revisit explored floors.
5. Edit, archive and reload SD dungeon templates; verify missing card handling.
6. Play multiple dungeon floors, combat and town visits, take repeated M reports. Compare free heap/largest block after equivalent operations; check display and controller responsiveness. A low-water mark may decrease as new peak demands occur; that alone is not a leak.
7. Power-cycle and verify persistence. Keep a pre-upgrade backup.

## Limitations
Host memory ownership/accounting tests do not measure real ESP32 placement, heap fragmentation, stack high-water marks, allocator or DMA behavior. No ESP32 toolchain was available here. No measured target RAM reduction is claimed. The three long-lived allocations are intentionally retained throughout gameplay; storage workspaces are grouped but not fully consolidated into overlapping scratch arenas. Runtime allocation counters track these explicit game allocations, not every library allocation. Extended physical stress tests and actual linker measurements remain necessary. Existing save and power-loss limitations still apply. Historical documentation is retained for reference only.
