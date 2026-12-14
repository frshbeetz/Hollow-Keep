# The Hollow Keep Native v0.2.5 — Checkpoint 1

Development source checkpoint based on the hardware-accepted v0.2.4p3 ZIP. This is not the complete v0.2.5 specification. It is a host-tested source package; the ESP32 toolchain is not installed in the build environment. Hardware compilation, display layout and FAT directory discovery need confirmation on the device.

## Implemented

- Main Menu has direct Save Manager and System entries. System contains the existing storage status, retry/restore, locked initialize/reset, display refresh and SD retry actions. The redundant SD Expeditions route is no longer exposed in the menus.
- Shared QWERTY keyboard for existing companion recruitment and expedition renaming. D-pad selects a key, A appends, X backspaces, Y inserts space, Start confirms, B cancels. The keyboard also includes Aa, hyphen, Space, Del and Done keys. Character names remain 15 characters; expedition names now support 32. Existing p3 name records are readable. New names are written in the extended name record format; the gameplay save codec is unchanged. A downgrade to p3 may not recognize newly written 32-character names.
- Expedition browser displays six tiles per page. Name precedes storage location; no dates. X/Y browse previous/next page. Selecting a valid tile opens the p3 detail actions. Empty legacy tiles and invalid/unpublished managed entries are disabled. B returns to Main Menu.
- Managed expedition allocation no longer stops at four copies per medium. Directory discovery streams numeric existing routes, including sparse ones, into a bounded six-tile page. Existing legacy, internal flat-prefix and SD directory paths and stored IDs remain intact. Allocation finds the first unused numeric route. In practice filesystem space, directory performance and the positive 32-bit route range are the bounds. No migration to ID-named directories in this checkpoint.
- Selection stays tied to the original expedition when a copy inserts a new tile earlier in the browse order.

## Not implemented / limitations

- Adventurers' Guild, active/reserve character renaming, random 3d6 attributes, 16 persistent reserve characters and party swapping.
- Dynamic named Dungeon Editor templates, author fields, level-one preview tiles and unlimited dungeon archive count. Existing workshop storage is unchanged.
- New independent campaign/Endless creation directly into an arbitrary managed destination; the existing title creation flow remains, and managed Save As copies have no four-slot cap.
- Legacy save deletion/movement remains locked, as do formatting and reset. Managed copies retain p3 move/delete confirmations. Automatic interruption cleanup and real power-loss tests remain outstanding.
- World seed retains its existing numeric editor; the shared keyboard is not yet integrated into future Guild and Workshop fields.
- Save timestamps intentionally omitted per design. Target compilation and physical hardware tests not performed for this checkpoint.

## Compile / flash

Extract into a fresh directory, open `HollowKeep_Native_024/HollowKeep_Native_024.ino` (folder name retained for Arduino compatibility), and use exactly the validated v0.2.4p3 board, library and partition settings. Back up flash and SD before testing. Keep **Erase All Flash Before Sketch Upload disabled**. No SPI wiring or hardware configuration changes. Serial banner: `Hollow Keep Native 0.2.5 checkpoint 1 - Interface`.

## Reproduce host tests

Run `bash test.sh` using a C++11 compiler. The final captured output is in TEST-RESULTS.txt. All 20 suites passed with the host stubs, including legacy fixtures, campaign/Endless copies, move/delete cancellation, keyboard actions, old name records, and enumeration of 18 valid expeditions (including SD route 100). These tests are not a substitute for target compilation or physical hardware validation.

## Suggested hardware checks

1. Compile, upload without erase, boot with and without SD. Verify original campaign and Endless load and save.
2. Main Menu: direct Save Manager; System: status, display refresh, retry SD, Main Menu last. Verify no exposed SD Expeditions menu.
3. Confirm keyboard cursor, append, delete, case, space, cancellation, and both Done and Start confirm. Rename expendable copies and reload after power-cycle.
4. Create more than four managed copies on each available medium if space permits. Browse pages with X/Y. Verify names, locations, selection and correct copy source.
5. Verify managed copies and confirmed move/delete on expendable saves. Verify originals unchanged.
6. Verify Workshop still behaves as p3.
