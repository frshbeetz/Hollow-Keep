# Hollow Keep Native v0.2.3 — Battery and Map

Experimental firmware for Elecrow CrowPanel 4.2-inch ESP32-S3 V1.2. Based on Native v0.2.2 and the successful physical controller Lab 005a.

## Install
Open `HollowKeep_Native_023/HollowKeep_Native_023.ino` in Arduino IDE. Retain the same ESP32S3 Dev Module (Bluepad32 4.1.0), 8 MB flash, OPI PSRAM, existing filesystem partition, 230400 baud upload, 115200 serial monitor and GxEPD2 1.6.9 as before. No SD card required. For the optional physical controller, use the Lab 005a wiring below. Leave the battery disconnected when wiring or uploading until the charging circuit is verified.
The v0.2.0 binary save layout is unchanged. **Do not reset or initialize storage.** Upload without erasing flash and retain the same partition scheme. Main campaign and Workshop remain independent of Endless.
 
## New in 0.2.3
- Optional MAX17048 at 0x36, sharing the existing GPIO17 SDA / GPIO18 SCL I2C bus. Read-only register access using Wire, no extra library. Device version, voltage and SOC are validated before displaying the icon. No gauge or invalid reading means no battery icon. Valid samples at most once every 30 seconds; missing device retries every 5 seconds, on existing whole-scene refreshes only. No independent display refresh or automatic shutdown. Four segments, plus ! at 10% or less. Serial logs report millivolts and estimated SOC. No charging symbol because charging status is not established.
- Full map and minimap use a black disk and white directional arrow. Feature art is skipped on the occupied tile and restored when the party leaves. Map data and gameplay are unchanged.
- First test without gauge: boot on USB with battery disconnected, verify absence of icon and existing controller behavior. After fitting the gauge, confirm voltage and SOC via serial and check icon on title, town and dungeon screens. Compare voltage to a multimeter. Check map on all four facings and on feature tiles. Do not connect/disconnect hardware live.
- For Adafruit #5580, consult https://learn.adafruit.com/adafruit-max17048-lipoly-liion-fuel-gauge-and-battery-monitor/pinouts before wiring. The gauge must sense the actual cell, not regulated 3.3 V; verify the custom battery adapter polarity at every connector. The CrowPanel remains the charger. Charging safety and termination remain separate from fuel gauge functionality.

## Retained from 0.2.2 — physical controller
- Optional MCP23017 at address 0x20 on GPIO17 (SDA) / GPIO18 (SCL), 100 kHz. Connect CrowPanel 3V3 to VIN and GND to GND on the Adafruit breakout. No additional library beyond ESP32 Arduino Wire is required. The expander assumes the default BANK=0 register layout (as in Lab 005a); power-cycle both boards before first use.
- A7 and B7 are configured as unused LOW outputs, exactly as in Lab 005a. **Leave both physically disconnected.** B3–B6 are unused pull-up inputs; all buttons connect their respective inputs to common ground.
- Full neutral release between actions, 25 ms debounce on the ten-button mask, no held auto-repeat. Ambiguous simultaneous button combinations are ignored until released. Single directional presses can enter the existing eight-entry menu-only navigation queue while the display refreshes. Dungeon movement, editor actions, map toggles, confirm/back and other consequential presses during refresh are not replayed. Release and press again after the screen updates.
- Bluetooth and serial remain available with or without the expander. I2C failures suppress physical events and discard only physical queued navigation; retries occur outside display refresh at three-second intervals. Reconnection requires neutral before accepting actions. Bluetooth disconnection no longer clears physical navigation. When sources produce actions during the same idle iteration, existing Bluetooth/serial command priority is retained ahead of physical input.
- Select opens the party roster in dungeon exploration (new shortcut); Start opens the journal in exploration and saves in Greyhaven, matching the previous Bluetooth Start behavior. No additional game mechanics or save-format changes; driver and waveform unchanged.

| Button | MCP23017 pin | Normal action |
|---|---|---|
| Up | A0 | Forward / menu up |
| Down | A1 | Backward / menu down |
| Left | A2 | Turn left / menu left |
| Right | A3 | Turn right / menu right |
| A (red) | A4 | Confirm / interact |
| B (green) | A5 | Back / inventory |
| X (blue) | A6 | Search / context-specific action |
| Y (yellow) | B2 | Map / context-specific action |
| Start (white) | B0 | Journal / town save |
| Select (white) | B1 | Party roster in exploration |

## First physical-controller playtest
1. Confirm A7/B7 disconnected, check wiring with power removed, then use USB only for upload. Serial monitor 115200 should print `Physical controller READY (0x20; A7/B7 unused)`.
2. Without Bluetooth, navigate title and Greyhaven menus. Rapidly tap directions during a menu refresh. Confirm/back while busy should not trigger a later unintended action.
3. Enter dungeon, walk forward/back, turn left/right, test A/B/X/Y, Start and Select. Hold a button through a refresh; verify one action only. Press again after refresh. Try combat menu and Workshop navigation.
4. Save and reset with no flash erase. Confirm old campaign and Endless saves still load. Pair Bluetooth and confirm the old input route works too.
5. With power disconnected, remove the MCP23017, then boot on USB and check Bluetooth/serial fallback. Reconnect only with power disconnected. Battery-only tests and enclosure installation should use insulated, secured components away from the pouch. Charging remains a separate validation task.

## Retained from 0.2.1
- Equipped weapons, armor and jewelry appear as `Itemname(E) - wearer` in sell and pressure-plate menus. Browse them but confirm cannot sell/drop them; loose copies remain actionable.
- Levers use persisted target state to display up/down in the viewport, map and interaction menu. Reusing a switched lever reports that it has already been switched.
- Import a victorious, surfaced campaign through Main Menu > The Endless Descent > Import victorious party. If an Endless expedition already exists, cancel or explicitly replace it. The new slot is validated before success; campaign and Workshop remain intact. A fresh seed is chosen if the requested seed clashes with the prior world or an archived first floor.
- Fixed a save-validation rejection when standing on a momentary gate. Town saves restore at the surface entrance rather than a stale dungeon coordinate. Save checkpoints on surfacing and successful temple treatment, with serial logging of rejected records and temple coordinates. The specific reported flash/teleport has not been reproduced on hardware.
- No waveform changes in 0.2.1.


## Changes
- Party terminology throughout player-facing screens. Fresh characters begin with no weapons or armor (unarmed d2 attacks; no armor bonus). Starting gold is still 60; healing supplies and lockpicks are unchanged. Shop purchases need to be equipped through Party > Inventory.
- Dark viewport with white torch prompt. One-way passage entry side uses an upward arrow; wrong side uses X. HP bars and caster MP/max MP in dungeon sidebar. Mana potion target menu shows MP and skips dead/noncasters/full mana.
- Pressure plates open their linked gate only while occupied by party or item. A > Plate lets you place or retrieve one carried inventory item. Magical weights retain identification and charges. Leaving a plate without weight releases the gate. Ordinary items and individual magical items are save-persistent.
- Vending machines: four randomly stocked offers, cost regular price +2 G per offer; sold offers stay sold. Slot machines: 5 G per spin, fictional in-game payouts 0/5/10/15/100 gold with odds 55/25/12/7/1 percent. They use carried gold, not unbanked expedition treasure. Machine illustrations and map symbols; campaign machines on floors 1 and 2, endless vending on even floors and slots on every third floor. Endless floor archives preserve vendor stock.
- Loot messages list obtained gold, torches and items, without exposing unknown magical identities. Healing potion naming. Spellbook labels AL/DL and level; learning feedback distinguishes class from level and already-known spells.
- Codex item mechanics and flavor text, plus illustrated, pageable discovered feature entries. Existing left/right paging retained.
- Workshop adds Vending (V) and Slot (S) placement brushes, persistence and visual sandbox preview. Sandbox does not transact with campaign funds or simulate machine stock, nor support custom linked plate placement.
- Existing campaign, endless geomorphs, spell system, jewelry, item copy identity, fast partial-refresh waveform and menu-only asynchronous input remain. Driver unchanged.

## Retained 0.2.1 hardware checks
1. Preserve Mel’s 0.2.0 save; import the victorious party, cancel replacement first if offered, then confirm only if desired. Verify the original campaign remains available.
2. Return to Greyhaven, cure a real affliction, check gold and position, reset and continue. Capture serial output if there is an unexpected screen change.
3. Equip a weapon and keep a second copy; check the sell and plate lists, try confirming the worn row and verify the spare works.
4. Use a lever twice, view it from both the map and viewport, save and reset. Check a save made while crossing a momentary gate.

## Earlier hardware tests
1. New main campaign: inspect naked gear slots, buy/equip weapons and armor, test combat and save/resume.
2. Go to a dark area, verify black viewport and torch recovery; approach one-way door from permitted and prohibited sides.
3. Stand on a plate, leave it, place a bandage or magical item, leave and return, save/reset, retrieve. Verify linked gate closes on departure without weight. Check no item duplication.
4. Discover a vending machine, purchase one offer, verify it remains sold after save/reset. Spin slot machine, check gold and result. In endless mode revisit a previously explored floor to check vending stock.
5. Loot a chest, alcove and rack, try wrong class/level spell learning, page through Codex. Use mana potion on a caster with depleted mana.
6. Workshop: place both machine types, validate, save/reopen, and preview walk.

## Validation
`bash test.sh` runs thirteen C++11 desktop host suites using simulated Arduino / Bluepad32 / GxEPD2 / LittleFS / Wire APIs. See TEST-RESULTS.txt. The 1,000-floor generated connectivity tests are included. The controller suite tests all 65,536 raw command masks, debounce and timer wraparound, startup-held button suppression, MCP23017 register readback, no-Bluetooth menu queue, busy-action suppression, fault recovery and queue source isolation. Lab 005a succeeded on the physical ten-button assembly, but this new integrated firmware has not been compiled for ESP32 or tested on the device. Actual ESP32 compilation, hardware display layout, long-duration balance and a full campaign completion have not been verified in this environment. Exact Python parity and playable custom adventures remain incomplete.
