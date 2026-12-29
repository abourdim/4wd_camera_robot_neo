# 4WD camera robot, NeoPixel version (4wd_camera_robot_neo)

This is the NeoPixel version of [4wd_camera_robot](https://github.com/abourdim/4wd_camera_robot), split off on
11 December 2026: the wheel rings are 24 NeoPixels instead of 3 mm LEDs, and the robot runs on plain wheels
instead of mecanum wheels. The original repository keeps the 3 mm LED and mecanum version.

A four-wheel-drive robot built around an ESP32-CAM: one 2-layer board (the chassis outline, about
135 × 158 mm with its corner ears) carries the battery, charger, power switch, four motor drivers, four LED
rings with NeoPixels, two OLED eyes, a time-of-flight or ultrasonic distance sensor, an IMU, bumpers and
buttons. Designed in KiCad 9, parts chosen for hand
soldering.

## Workshop kit

A robot club of 8 two-hour sessions for teens aged 14 and up, in French, English and Arabic: teasers, a mission
book (also as an interactive page with animated labs), a facilitator guide and 20 s vertical videos.
Online: [abourdim.github.io/workshop-diy-kits/neo-robot](https://abourdim.github.io/workshop-diy-kits/neo-robot/)
(sources in [abourdim/workshop-diy-kits](https://github.com/abourdim/workshop-diy-kits/tree/main/neo-robot)).

## Status: v1 (checked 11 December 2026)

- Schematic done: **ERC 0** (one intended error excluded: U1 pin 16 goes to GND through solder jumper JP1,
  open by default).
- Board placed and **fully routed** (re-routed 7 December 2026 after the placement rework; chassis outline
  from [`chassis/iterations/chassis10.svg`](chassis/iterations/chassis10.svg)): DRC shows **0 unconnected items and 0 schematic
  parity issues**. Its 4 errors are intended courtyard overlaps between either/or footprints (fit one of
  each pair); the warnings are silkscreen, four shared holes of the either/or capacitors, and one library note.
- Added 9 December 2026: an **HC-SR04P ultrasonic header J24** (either/or with the VL53L0X J23), **bulk
  capacitors on VSYS** (4700 µF C13/C14 or 10000 µF C15/C16, one per rear corner), board labels renamed to
  the current references, and JLCPCB files in `kicad/production/`.
- Changed 11 December 2026: the 3.3 V supply is now an **AP2112K-3.3 LDO** (U6, SOT-23-5, LCSC C51118) instead of
  the TPS63001 buck-boost and its inductor L1, so every chip can be hand-soldered with an iron. ERC and DRC results
  are unchanged; the 3.3 V rail now follows the cell below about 3.5 V.
- Changed 11 December 2026: the **LED rings are NeoPixels only**: 4 × XL-5050RGBC-2812B around each wheel's centre
  pair (24 on one chain), replacing the 32 × 3 mm LEDs, their 32 resistors and the 4 × PCF8574AM. The robot uses
  **plain 43 mm wheels** instead of mecanum wheels.
- Changed 11 December 2026: the **OLED eyes sit 1.1 mm apart**. The VL53L0X socket J23 is now a straight 1x6
  socket, so both sensor risers stand behind the eyes; the VL53L0X riser was redrawn to match (right-angle J1,
  both connectors on the face that points forward).
- **Add-on boards** in `kicad/adapters/`: an ESP32-C3 SuperMini adapter for the U1 sockets, and two risers that lift
  the HC-SR04P or the VL53L0X above the OLED eyes (all three are routed).
- v1 changes from the spec draft 0.26: the front sensor bar is gone (no floor IR sensors, one VL53L0X instead
  of three, no Qwiic socket), the I/O expander is an XL9535, the OLED
  I²C switch moved to 0x71, and the auto-boot transistor was removed.
- Still open: more mounting holes, `kicad/outputs/` BOM refresh (`kicad/production/bom.csv` is current),
  IMU orientation. See
  [kicad/README.md](kicad/README.md#open-items).
- To make the design ready to sell (firmware, testing, guides, license, buyer package, a cheaper Lite version):
  see [docs/todo.md](docs/todo.md) and [docs/design/enhancements.md](docs/design/enhancements.md).

## Layout

| Folder | What |
|---|---|
| `kicad/` | The KiCad project: `4wd_camera_robot_neo.kicad_pro / .kicad_sch / .kicad_pcb` and library tables. Open the `.kicad_pro`. Details in [kicad/README.md](kicad/README.md) |
| `kicad/kicad_parts/` | Project symbol library, footprint library and 3D models (`4wd_camera_robot`) |
| `kicad/outputs/` | Generated files: BOM, schematic PDF, netlist, ERC/DRC reports, renders |
| `kicad/scripts/` | Python scripts that generated the first schematic and board, plus helpers such as `md2html.py` |
| `kicad/production/` | Fabrication Toolkit output for JLCPCB (gerber zip, BOM, positions) |
| `kicad/svg/` | SVG exports of board layers and LightBurn parts |
| `kicad/adapters/` | Add-on boards: `adapter_c3_supermini/` (ESP32-C3 SuperMini plug-in adapter), `adapter_sr04_riser/` and `adapter_vl53l0x_riser/` (risers that lift the HC-SR04P and the VL53L0X above the OLEDs) |
| `docs/` | [To do before selling](docs/todo.md) |
| `docs/troubleshooting/` | [I²C bus does not work](docs/troubleshooting/i2c_bus.md): design review, debug info, step-by-step checks |
| `docs/design/` | [Spec](docs/design/4wd_camera_robot_spec.html), [enhancements](docs/design/enhancements.md), [two-cell battery study](docs/design/battery_2cell_study.md), [ESP32-C3 SuperMini study](docs/design/esp32c3_supermini_study.md), hardware explainers, LED ring channel map |
| `docs/ordering/` | [Order and cost](docs/ordering/order_and_cost.html), [LCSC cart for 5 robots](docs/ordering/lcsc_cart_5_robots.html), [LCSC order after the last order](docs/ordering/lcsc_order_after_last_order.html) |
| `docs/videos/` | Video scripts (promo, kit, makers, Facebook) in French, English and Arabic |
| `docs/workshops/` | School workshop guides in French, English and Arabic |
| `docs/sessions/` | Design-session exports (5 and 7 December 2026) |
| `chassis/` | Laser-cut chassis: LightBurn file `chassis.lbrn2` and the latest outline `chassis27.svg` |
| `chassis/iterations/` | Earlier outline iterations `chassis*.svg` (`chassis10.svg` is the one imported into the board) |
| `chassis/holes/` | Hole and cut-out templates (3.6 mm, 7 mm, 25 × 50 mm, M3 pairs) |
| `media/` | The NEO teaser (43.5 s, music only) in French, English and Arabic, in 4:5 and 9:16, and its music. Made with `tools/neo_teaser/`. The videos of the 3 mm LED and mecanum version are in [4wd_camera_robot_leds](https://github.com/abourdim/4wd_camera_robot_leds); the NEO workshop videos (French, English, Arabic, 9:16, with voice) are on [the workshop kit](https://abourdim.github.io/workshop-diy-kits/neo-robot/) |
| `archive/` | Old snapshots and leftovers: zip snapshots, the 6 Dec `v1/` copy, KiCad 5 `.pro` (not tracked by git) |

## Docs

Every Markdown doc has an HTML twin next to it (`README.md` → `README.html`). After editing a `.md` file, run:

```bash
python3 kicad/scripts/md2html.py
```
