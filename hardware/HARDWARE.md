# Hollow Keep — handheld hardware guide

> **As-built reference:** Wiring confirmed by the builder. Electrical current margin and mechanical fit are not independently validated.

Reference build for Hollow Keep Native v0.2.9, **The Dungeon Has A Voice**. The console is built around an ESP32-S3 e-paper module, ten independent tactile controls, a battery fuel gauge and a digital mono audio amplifier. The base game runs from internal flash: neither a microSD card nor the audio hardware is required to play.

This is an assembly-level wiring guide, not a PCB schematic or an electrical certification. GPIO and device addresses are verified against the v0.2.9 firmware and earlier hardware labs. Unspecified mechanical and electrical ratings should be verified before replication.

## Bill of materials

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

## Wiring diagram

![Hollow Keep logical wiring diagram](wiring.svg)

Connections below use GPIO names, not physical connector pin numbers. Confirm the silkscreen and board revision with the [Elecrow pinout](https://media-cdn.elecrow.com/wiki/CrowPanel_ESP32_E-paper_4.2-inch_HMI_Display.html), then use a multimeter to verify the actual ribbon breakout. Do not assume wire colors or ribbon stripe orientation.

### Shared I²C controls and battery telemetry

| CrowPanel | MCP23017 | MAX17048 (through STEMMA QT) |
|---|---|---|
| IO17 | SDA | SDA / SDI |
| IO18 | SCL | SCL |
| 3V3 | VIN | VIN (logic/pull-up rail) |
| GND | GND | GND |

Both devices use a shared 3.3 V logic bus at 100 kHz. Addresses must remain 0x20 (expander) and 0x36 (fuel gauge). The builder-provided wiring drawing confirms the LiPo connects to one MAX17048 battery socket, and the existing CrowPanel BAT adapter connects to the other (the two sockets share the cell connection). The MAX17048 therefore senses the actual single-cell battery, not a regulated rail. It measures the cell; it is **not** the charger or a battery protection circuit. Preserve the CrowPanel's charging path and verify the battery harness polarity and connector types independently. The gauge's two battery sockets are electrically parallel. Do not connect two separate batteries to them.

### Physical buttons (MCP23017)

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

### Digital audio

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

### Power and safe shutdown

The CrowPanel includes the USB-C interface and a single-cell charge circuit. The builder confirms a switch in series with BAT+ between the battery and MAX17048. The earlier wiring drawing confirms the battery → MAX17048 battery sockets → CrowPanel BAT adapter arrangement. BAT− stays continuously connected. The amplifier receives VIN from the CrowPanel 3.3 V expansion rail. With this wiring the switch interrupts the only documented battery-to-charger positive path; the CrowPanel cannot charge the cell while the switch is open. Do not add a bypass or alternate charging path without a verified design. Keep the cell protected from screw tips, heat, conductive surfaces and pinching. Disconnect USB and battery before wiring. Verify connector polarity with a meter: JST-PH and JST-SH are different connector families, and the same colors are not proof of polarity.

On the title menu, select **Shutdown** and wait for the fully refreshed **Safe to power off** illustration. This completes pending storage operations and stops the audio worker; then disconnect the relevant power source(s) using the verified physical setup. USB power may keep the board running even if a battery switch is off. E-paper retains its last image after power removal. A lightning bolt in System Status is inferred from the battery's state-of-charge trend, not a direct USB/charger-status signal.

## 3D-printed enclosure

![Exploded reference view of the faceplate and components](enclosure/HollowKeep_Enclosure_Exploded_LineArt.png)

[Hollow-Keep-Case.stl](enclosure/Hollow-Keep-Case.stl) contains the full builder-supplied assembly, renamed without modifying its bytes: 3 mm front faceplate, center housing, rear cover, display-shaped reference block and ten modeled button assemblies. Its bounding dimensions are approximately 115 × 180 × 41.1 mm including buttons, assuming millimetres.

The black-and-white exploded illustration is generated from the actual combined STL, with the components grouped and translated along their assembly axis for clarity. The depicted display and button forms come from the source mesh. Electronics not modeled in the supplied STL (including the battery, breakout boards, speaker and wiring) are not invented in the illustration. The illustration is not a replacement STL and the combined model is an assembly/reference file, not a confirmed print-ready plate. STL does not encode units. Separate the printable enclosure parts in your slicer/CAD tool as appropriate; do not try to print the reference display or buttons as functional electronics. Check fit and full mechanical details against the physical hardware before fabrication.

## Bring-up checklist

1. Confirm the specific CrowPanel revision, connector pinouts, battery compatibility, polarity, insulation, and continuity with everything unpowered.
2. Bring up the board on USB alone; upload the matching `HollowKeep_Native_029/HollowKeep_Native_029.ino` with the documented flash settings. Do not erase all flash if preserving saves.
3. Verify all ten buttons individually. At 115200 baud, serial should report the physical controller ready at 0x20. With no expander, Bluetooth or serial controls remain available.
4. Connect the fuel gauge to a compatible cell via the verified harness while unpowered; check System > System Status and compare reported voltage to a multimeter. The battery icon should appear only when the gauge is valid.
5. Verify the amplifier input supply and speaker rating before connecting. Start low; check the startup theme, navigation cues, effects and audio settings. Stop if any component heats, distorts or resets.
6. Test both with and without optional microSD. Confirm save/reload and safe shutdown before closing the enclosure. Check cable strain relief and ensure the cell cannot touch solder joints.

## References

- [Elecrow CrowPanel 4.2-inch hardware documentation](https://media-cdn.elecrow.com/wiki/CrowPanel_ESP32_E-paper_4.2-inch_HMI_Display.html)
- [Adafruit MCP23017 breakout pinout](https://learn.adafruit.com/adafruit-mcp23017-i2c-gpio-expander/pinouts)
- [Adafruit MAX17048 fuel-gauge pinout](https://learn.adafruit.com/adafruit-max17048-lipoly-liion-fuel-gauge-and-battery-monitor/pinouts)
- [Adafruit battery product 328](https://www.adafruit.com/product/328)
- [Adafruit speaker product 4227](https://www.adafruit.com/product/4227)
- [Adafruit MAX98357A mono amplifier pinout](https://learn.adafruit.com/adafruit-max98357-i2s-class-d-mono-amp/pinouts)
- Firmware pin assignments: `HollowKeep_Native_029/PhysicalController.h`, `BatteryMonitor.h`, `AudioEngine.h`, `AudioRuntime.h`; historical wiring in `README-023-REFERENCE.md` and the Audio Lab 001–006 notes.
