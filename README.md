# Hollow Keep Native v0.2.9 — The Dungeon Has A Voice

Complete Arduino source release based on v0.2.8.3 and the hardware-tested Audio Lab 005/006 architecture. Open `HollowKeep_Native_029/HollowKeep_Native_029.ino`. The matching sketch folder, filename, title and serial banner identify v0.2.9. No precompiled device binary is included. All gameplay, art, campaign, Endless, Workshop, party, item and save functionality from v0.2.8.3 remains; see README-0283-REFERENCE.md for prior features. Audio is a presentation subsystem, not a gameplay rule or save-schema change.

[Firmware installation](#upgrade-and-hardware) · [Hardware build](#build-your-own-hollow-keep-handheld) · [Wiring diagram](#wiring-diagram) · [3D-printed enclosure](#3d-printed-enclosure)

## Build your own Hollow Keep handheld

The complete hardware guide is reproduced here. For a standalone reference, see [the hardware guide](hardware/HARDWARE.md).

<!-- BEGIN HARDWARE GUIDE: source hardware/HARDWARE.md -->

> **As-built reference:** Wiring confirmed by the builder. Electrical current margin and mechanical fit are not independently validated.

Reference build for Hollow Keep Native v0.2.9, **The Dungeon Has A Voice**. The console is built around an ESP32-S3 e-paper module, ten independent tactile controls, a battery fuel gauge and a digital mono audio amplifier. The base game runs from internal flash: neither a microSD card nor the audio hardware is required to play.

This is an assembly-level wiring guide, not a PCB schematic or an electrical certification. GPIO and device addresses are verified against the v0.2.9 firmware and earlier hardware labs. Unspecified mechanical and electrical ratings should be verified before replication.

### Bill of materials

| Qty | Part | Purpose / notes |
|---:|---|---|
| 1 | Elecrow CrowPanel ESP32 E-Paper HMI 4.2-inch, V1.2 | 400 × 300 monochrome e-paper, ESP32-S3-WROOM-1-N8R8, 8 MB flash and 8 MB PSRAM; integrated USB-C and single-cell battery charging circuit. |
| 1 | Adafruit MCP23017 I²C GPIO expander breakout (STEMMA QT) | Ten independent active-low button inputs. Default address 0x20. |
| 10 | Normally open momentary pushbuttons | Four directional buttons, four action buttons, Start and Select. |
| 1 | Adafruit MAX17048 LiPoly/LiIon fuel gauge, product 5580 | Reports remaining battery charge/voltage; address 0x36. |
| 1 | Adafruit MAX98357A I²S mono class-D amplifier, product 3006 | Digital audio from the ESP32-S3; screw-terminal speaker output. |
| 1 | [Adafruit Mini Oval Speaker with Short Wires, product 4227](https://www.adafruit.com/product/4227) | 8 Ω, 1 W, 30 × 20 × 5 mm; 2-pin Molex PicoBlade lead. |
| 1 | [Adafruit Li-ion Polymer Battery, product 328](https://www.adafruit.com/product/328) | Single cell, 3.7 V nominal, 2500 mAh, integrated protection, JST-PH 2-pin connector. Confirm charger compatibility and current. |
| 1 | Inline power switch | Installed in the positive battery lead. Between the battery and MAX17048, on BAT+. Switch model/current rating not specified. |
| 1 | 20-conductor ribbon cable and matching breakout/header | Routes accessible CrowPanel GPIO pins to the prototyping board. Check actual header orientation before connecting. |
| As needed | Solderable prototyping boards, pin headers, jumper/pigtail leads and JST-SH STEMMA QT/Qwiic cable | Distribution, button wiring, gauge connection and amplifier wiring. Use insulated connections and common ground. |
| 1 | Handheld enclosure, fasteners, spacers and electrical insulation | 3D-printed custom enclosure; combined STL includes front faceplate, center housing, rear cover and simplified display/button geometry. Overall CAD bounds about 115 × 180 × 41.1 mm including buttons (assuming mm units). Filament and fastener specifications not supplied. |
| 0–1 | microSD card | Optional extra save capacity and dungeon sharing; gameplay works without it. |
| 1 | USB-C cable with data connection | Firmware flashing and board power/charging through the CrowPanel. |

### Wiring diagram

![Hollow Keep logical wiring diagram](hardware/wiring.svg)

Connections below use GPIO names, not physical connector pin numbers. Confirm the silkscreen and board revision with the [Elecrow pinout](https://media-cdn.elecrow.com/wiki/CrowPanel_ESP32_E-paper_4.2-inch_HMI_Display.html), then use a multimeter to verify the actual ribbon breakout. Do not assume wire colors or ribbon stripe orientation.

#### Shared I²C controls and battery telemetry

| CrowPanel | MCP23017 | MAX17048 (through STEMMA QT) |
|---|---|---|
| IO17 | SDA | SDA / SDI |
| IO18 | SCL | SCL |
| 3V3 | VIN | VIN (logic/pull-up rail) |
| GND | GND | GND |

Both devices use a shared 3.3 V logic bus at 100 kHz. Addresses must remain 0x20 (expander) and 0x36 (fuel gauge). The builder-provided wiring drawing confirms the LiPo connects to one MAX17048 battery socket, and the existing CrowPanel BAT adapter connects to the other (the two sockets share the cell connection). The MAX17048 therefore senses the actual single-cell battery, not a regulated rail. It measures the cell; it is **not** the charger or a battery protection circuit. Preserve the CrowPanel's charging path and verify the battery harness polarity and connector types independently. The gauge's two battery sockets are electrically parallel. Do not connect two separate batteries to them.

#### Physical buttons (MCP23017)

Connect each normally open pushbutton between the designated GPIO-expander pin and common GND. The firmware enables its internal pull-ups; pressed = LOW. Use no applied voltage on the button input.

| Button | Input | Color on reference build |
|---|---|---|
| Up | GPA0 / A0 | White |
| Down | GPA1 / A1 | White |
| Left | GPA2 / A2 | White |
| Right | GPA3 / A3 | White |
| A / confirm | GPA4 / A4 | Red |
| B / back | GPA5 / A5 | Green |
| X / search | GPA6 / A6 | Blue |
| Start | GPB0 / B0 | White |
| Select | GPB1 / B1 | White |
| Y / map | GPB2 / B2 | Yellow |

**Leave A7 and B7 physically disconnected:** the firmware drives these unused pins LOW. B3–B6 are unused pull-up inputs. No interrupt line is used; the software polls the expander.

#### Digital audio

| CrowPanel | MAX98357A |
|---|---|
| IO15 | BCLK |
| IO16 | LRC / WS |
| IO21 | DIN |
| GND | GND |
| 3V3 (CrowPanel expansion rail, as built) | VIN |
| Not connected | GAIN |
| Not connected | SD (shutdown/channel selection, not microSD) |

The amplifier uses I²S, not I²C, so it does not connect to the STEMMA QT data lines. The firmware sends mono audio as dual-mono I²S data. The speaker connects across the two output terminals marked + and −; neither terminal connects to system GND. The Adafruit amplifier accepts 2.5–5.5 V at VIN; check current budget and voltage under load before increasing volume. The installed 8 Ω, 1 W speaker must not be driven above its rating. At 5 V the amplifier can exceed that speaker rating; a digital volume percentage is not a power measurement. The reference unit uses a CrowPanel 3.3 V expansion rail for VIN. This is an as-built description, not a regulator-capacity guarantee. Verify available current and supply stability under display refresh, charging and audio load before replicating it. If insufficient, use a suitably rated separate supply with shared ground and do not tie regulated outputs together. Start at low volume.

#### Power and safe shutdown

The CrowPanel includes the USB-C interface and a single-cell charge circuit. The builder confirms a switch in series with BAT+ between the battery and MAX17048. The earlier wiring drawing confirms the battery → MAX17048 battery sockets → CrowPanel BAT adapter arrangement. BAT− stays continuously connected. The amplifier receives VIN from the CrowPanel 3.3 V expansion rail. With this wiring the switch interrupts the only documented battery-to-charger positive path; the CrowPanel cannot charge the cell while the switch is open. Do not add a bypass or alternate charging path without a verified design. Keep the cell protected from screw tips, heat, conductive surfaces and pinching. Disconnect USB and battery before wiring. Verify connector polarity with a meter: JST-PH and JST-SH are different connector families, and the same colors are not proof of polarity.

On the title menu, select **Shutdown** and wait for the fully refreshed **Safe to power off** illustration. This completes pending storage operations and stops the audio worker; then disconnect the relevant power source(s) using the verified physical setup. USB power may keep the board running even if a battery switch is off. E-paper retains its last image after power removal. A lightning bolt in System Status is inferred from the battery's state-of-charge trend, not a direct USB/charger-status signal.

### 3D-printed enclosure

![Exploded reference view of the faceplate and components](hardware/enclosure/HollowKeep_Enclosure_Exploded_LineArt.png)

[Hollow-Keep-Case.stl](hardware/enclosure/Hollow-Keep-Case.stl) contains the full builder-supplied assembly, renamed without modifying its bytes: 3 mm front faceplate, center housing, rear cover, display-shaped reference block and ten modeled button assemblies. Its bounding dimensions are approximately 115 × 180 × 41.1 mm including buttons, assuming millimetres.

The black-and-white exploded illustration is generated from the actual combined STL, with the components grouped and translated along their assembly axis for clarity. The depicted display and button forms come from the source mesh. Electronics not modeled in the supplied STL (including the battery, breakout boards, speaker and wiring) are not invented in the illustration. The illustration is not a replacement STL and the combined model is an assembly/reference file, not a confirmed print-ready plate. STL does not encode units. Separate the printable enclosure parts in your slicer/CAD tool as appropriate; do not try to print the reference display or buttons as functional electronics. Check fit and full mechanical details against the physical hardware before fabrication.

### Bring-up checklist

1. Confirm the specific CrowPanel revision, connector pinouts, battery compatibility, polarity, insulation, and continuity with everything unpowered.
2. Bring up the board on USB alone; upload the matching `HollowKeep_Native_029/HollowKeep_Native_029.ino` with the documented flash settings. Do not erase all flash if preserving saves.
3. Verify all ten buttons individually. At 115200 baud, serial should report the physical controller ready at 0x20. With no expander, Bluetooth or serial controls remain available.
4. Connect the fuel gauge to a compatible cell via the verified harness while unpowered; check System > System Status and compare reported voltage to a multimeter. The battery icon should appear only when the gauge is valid.
5. Verify the amplifier input supply and speaker rating before connecting. Start low; check the startup theme, navigation cues, effects and audio settings. Stop if any component heats, distorts or resets.
6. Test both with and without optional microSD. Confirm save/reload and safe shutdown before closing the enclosure. Check cable strain relief and ensure the cell cannot touch solder joints.

### References

- [Elecrow CrowPanel 4.2-inch hardware documentation](https://media-cdn.elecrow.com/wiki/CrowPanel_ESP32_E-paper_4.2-inch_HMI_Display.html)
- [Adafruit MCP23017 breakout pinout](https://learn.adafruit.com/adafruit-mcp23017-i2c-gpio-expander/pinouts)
- [Adafruit MAX17048 fuel-gauge pinout](https://learn.adafruit.com/adafruit-max17048-lipoly-liion-fuel-gauge-and-battery-monitor/pinouts)
- [Adafruit battery product 328](https://www.adafruit.com/product/328)
- [Adafruit speaker product 4227](https://www.adafruit.com/product/4227)
- [Adafruit MAX98357A mono amplifier pinout](https://learn.adafruit.com/adafruit-max98357-i2s-class-d-mono-amp/pinouts)
- Firmware pin assignments: `HollowKeep_Native_029/PhysicalController.h`, `BatteryMonitor.h`, `AudioEngine.h`, `AudioRuntime.h`; historical wiring in `README-023-REFERENCE.md` and the Audio Lab 001–006 notes.

<!-- END HARDWARE GUIDE -->

## Upgrade and hardware
1. Save the expedition and power down. Back up the full SD card and internal 8 MiB flash (including NVS and LittleFS). Keep the working v0.2.8.3 source and settings. **No initialization, formatting, filesystem image upload, partition migration or full flash erase is intended.**
2. Extract into a new directory. Open the matching sketch named above. Keep ESP32S3 Dev Module / Bluepad32 4.1.0, GxEPD2 1.6.9, 240 MHz, 8 MB Flash, 8 MB OPI PSRAM, normal upload speed 230400, serial 115200, bundled partitions.csv and existing controller settings. **Erase All Flash Before Sketch Upload: Disabled.** The partition table is byte-identical to 0.2.8.3: physical flash 8,388,608 bytes, application 7,733,248 bytes, LittleFS 524,288 bytes. Arduino may report the old board-profile limit of 3,342,336 bytes; System > System Status reports the actual running partition.
3. This expects the verified Audio Lab wiring: CrowPanel IO15 → MAX98357A BCLK, IO16 → LRC, IO21 → DIN, common GND, suitable verified VIN. Leave GAIN/SD as in the lab. Speaker across the two amp output terminals only: neither lead goes to ground. Power down before wiring; verify speaker impedance/power and regulator current margin. Software master 100% is not a calibrated safe amplifier power setting. An unpopulated amplifier/speaker is fine; the core game requires neither audio hardware nor SD.
4. Default master is deliberately conservative at 25%, music 60%, effects 90%, ambience 40%, interface sounds enabled. Adjust gradually. On first startup, the original 12-second Greyhaven theme plays once if music/master enabled. If it is too loud, hot, distorted or unstable, lower master immediately or mute. No new hardware pin changes other than the already tested I2S pin trio.
5. Open the existing save normally. The 0283 save codec is byte-identical; tests load actual 0283-generated records without rewriting them and also cover older fixtures. Audio settings are independent device-local NVS, not included in character, expedition or dungeon files.
6. On physical device, verify both save media and existing expedition data before continuing a valued run. Do not initialize a missing save. If PSRAM, audio or game behavior is unexpected, check settings and retain backups. Rollback to the matching 0283 sketch with the same layout and erase disabled; retain backup images and reconcile any gameplay since that backup.

## Audio controls
- Title > System > Audio Settings, or START / Expedition Journal > Audio Settings (including combat).
- D-pad up/down selects a row; left/right adjusts Master, Music, Effects, Ambience in 5-point steps. A also increments volume or toggles interface sounds. Restore defaults and Done are separate rows; B exits. Settings apply immediately and are persisted once on leaving the settings screen in a versioned six-byte NVS value under hk-audio, separate from existing recency/Bluetooth namespaces. If write fails the current setting remains active but is not guaranteed on restart; retry by leaving settings again. Master 0 silences everything; independent music/ambience zero disables the respective background bus.
- The System Status screen X / serial M report includes audio readiness, compressed asset bytes, active render block count, average/max render microseconds, >8ms rendering blocks, I2S write errors, queue/voice drops and limiter blocks. These are rendering measurements, not full CPU utilization or a DMA underrun measure. Current/minimum heap and actual app partition are existing diagnostics.
- A successful safe shutdown saves first and requests audio worker stop/clear DMA/uninstall before filesystem unmount and resident farewell graphic. Failure to initialize the audio driver/task is nonfatal and leaves gameplay silent. No core game or audio features require SD.

## Sound direction

| Context | Audio behavior |
|---|---|
| Menu navigation / confirmation | Lab 006 sharp mechanical and wooden clicks; gated by interface toggle, short cooldown. No click for each dungeon square. |
| Shop / Inn / Temple / Guild / Lodgings | Distinct entrance cues (bell, glass/tankards, reverent resonance, parchment, hearth). One per actual town entry, never per redraw. |
| Gate / Keep | Stone mechanism / existing door sound. |
| Town music | Original 42-second instrumental, starts after a short delay in town, then 35–90 seconds of silence between repeats. No forced loops; no music during combat. |
| Dungeon ambience | 23-second original sparse atmosphere or familiar 7-second lab ambience, selected by independent audio RNG, with a 14–50-second quiet interval after each. Initial quiet 9–24 sec. Background releases on scene changes. |
| Encounter | Threat growl; guardian/depth sentinel gets stronger roar plus ominous texture. Important cues attenuate background, no music during fight. |
| Combat | Sword, miss swish, bow release, impact, curse, death, victory, reward, five magical variants. Divine/arcane/elemental casts use corresponding sampled + quiet procedural texture; curse and consecration have their own hybrid cues. No cue on rejected cast. |
| Dungeon fixtures | Door, secret/rubble, lever, stairs, lift arrival, chest, trap, fountain, crystal, mushroom, shrine, offering, consecration, digging and potion use cues. Sound only after the appropriate validated action; lift/stair cue after archive checks, not on rejected travel. |
| Slot machine | Spin sound, separate profitable result cue or muted wooden loss/break-even click. The outgoing spin is faded for the result. |
| Recoveries and rewards | Rest/hearth, temple healing, shrine, advancement and guardian victory cues. |

Some sounds are intentionally reused for related events (e.g. stone grind for hidden passage, gate, digging; chest for treasure; hearth for rest). Elemental prototype uses an organic fire-based cue for the various elemental spells; further individual spell-specific and per-monster sound design is deferred to playtesting. No added dialogue and no sound per routine step, navigation redraw or invalid interaction. Synthesized cues are nonmusical effects only.

## Implementation
- Flash-resident original Sound-generated ADPCM sample library: 32 total clips (6 Lab 005/006 originals, 5 magic cues, 21 game cues/music/ambience), approximately 150.3 seconds. 1,241,196 bytes (1.184 MiB), 78.9% of 1.5 MiB budget. Raw PCM is not linked in firmware. The reusable WAV originals for the **new** 21 game clips are included under tools/audio_sources, outside the sketch; Lab 006 sources remain in that lab package. No continuation data required for build. `python3 tools/encode_game_audio.py` recreates GameAudioBank.h from these originals with FFmpeg and the included IMA encoder. The 11 prior clips retain byte-identical ADPCM arrays. AUDIO-MEASUREMENTS.txt contains peak/RMS/end RMS/SNR for new samples. One nearly silent sword-miss take was replaced with a single clearly audible candidate as verified by peak/RMS; perceptual quality is unverified.
- AudioDirector uses the tested 16 kHz, 128-frame fixed-point hybrid mixer (4 sample + 4 synth voices), a block peak limiter and pitch variation for suitable physical effects. Importance priority preempts lower-priority effect voices when saturated, high-priority cues duck background and return its gain smoothly. Background starts are scheduled in rendered time, not in game turns/RNG. No save data accessed by audio code. There is **no literal repeating loop** in this release; quiet gaps and randomized ambience selection avoid obvious repetitions. Music and ambience are one-shot tracks with finite decay/fades.
- Dedicated FreeRTOS audio owner on core 0 (6144-byte stack, priority 3), bounded event queue and latest-settings mailbox. I2S init and uninstall occur on that same worker; task posts are nonblocking. Timing/hardware coexistence is yet to be measured with Bluepad32, e-ink, and flash/SD writes. Silence is currently continuously fed to the I2S DMA when idle (same proven Lab behavior); idle power optimization and measured battery impact are future hardware validation. Rendering deadline 8 ms per block, four DMA buffers. Missing amp doesn't prevent game access. If queue fills, events are dropped and counted so gameplay is never blocked on audio.
- Audio routing is not save state, no changes to item IDs, dungeon generation, existing save protocol, or partition layout. Save validation and existing shutdown save guard preserved.

## Verification and physical acceptance
See TEST-RESULTS.txt, SANITIZER-RESULTS.txt, AUDIO-HARDWARE-MOCK-RESULTS.txt, VERIFICATION.md, and PLAYTEST-029.md. `bash test.sh` reproduces C++11 host suites; `bash sanitize.sh` exercises focused ASan/UBSan suites (leak detection disabled due to sandbox ptrace restriction). No actual target compiler or physical console was available. Actual ESP32 image size, on-device throughput, sound aesthetic/levels, Bluetooth/e-paper/save-write coexistence, battery impact and physical save restore cannot be claimed yet. Sound clips were decoded and inspected numerically; tool could not supply audible playback. The user previously verified Lab 005 performance and Lab 006 artistic selections, not this integrated build.

## References
Unchanged hardware setup is documented in Audio Labs 001–006 and README-0283-REFERENCE.md. References: https://learn.adafruit.com/adafruit-max98357-i2s-class-d-mono-amp/pinouts and https://docs.espressif.com/projects/esp-idf/en/v4.4.4/esp32s3/api-reference/peripherals/i2s.html.
