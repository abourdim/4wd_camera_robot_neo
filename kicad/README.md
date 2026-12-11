# 4WD camera robot, NeoPixel version (4wd_camera_robot_neo): KiCad project, v1

One 2-layer board in the chassis outline (about 135 × 158 mm with the corner ears), routed. Design intent and background are in the spec,
[../docs/design/4wd_camera_robot_spec.html](../docs/design/4wd_camera_robot_spec.html) (draft 0.27). The top-level
overview is [../README.md](../README.md).

## Files

| Path | What |
|---|---|
| `4wd_camera_robot_neo.kicad_pro / .kicad_sch / .kicad_pcb` | KiCad 9 project. Open the `.kicad_pro` |
| `fp-lib-table`, `sym-lib-table` | Project library tables (`4wd_camera_robot` symbol and footprint libraries) |
| `kicad_parts/` | Project symbols, footprints (copies from v5.2/v8 plus hand-solder variants) and 3D models |
| `outputs/4wd_camera_robot_neo_schematic.pdf` | Schematic, one A0 sheet: a framed section per function, a dashed box per circuit group |
| `outputs/4wd_camera_robot_neo_bom.csv` | BOM grouped by value, with `LCSC`, `LCSC status` (ok = checked, check = proposed) and `MPN / note`. Last refreshed 8 December 2026: it misses J24 and the bulk capacitors C13–C16 (the LED, 100 nF, PCF8574 and 330 Ω lines were updated for the NeoPixel rings on 11 December 2026) |
| `production/` | JLCPCB files from the Fabrication Toolkit plugin (11 December 2026): Gerber zip, `bom.csv`, `positions.csv`, `designators.csv`, `netlist.ipc`; `bom_cms.csv` / `bom_tht.csv` split SMD and through-hole. Settings in `fabrication-toolkit-options.json` |
| `svg/` | SVG exports of board layers (Edge.Cuts, courtyards, F.Cu) and LightBurn parts (caster, N20 bracket) |
| `adapters/adapter_c3_supermini/` | ESP32-C3 SuperMini plug-in adapter for the U1 sockets. See its [README](adapters/adapter_c3_supermini/README.md) |
| `adapters/adapter_sr04_riser/`, `adapters/adapter_vl53l0x_riser/` | Risers that lift the HC-SR04P or the VL53L0X above the OLED eyes. Both stand just behind the eyes (since 11 December 2026). The 3D view shows the VL53L0X riser on J23; the SR04 riser and sensor models are on J24 but hidden. See their READMEs ([SR04](adapters/adapter_sr04_riser/README.md), [VL53L0X](adapters/adapter_vl53l0x_riser/README.md)) |
| `outputs/4wd_camera_robot_neo.net` | Netlist |
| `outputs/erc.rpt`, `outputs/drc.rpt` | Check reports |
| `outputs/renders/` | 3D renders (refreshed 10 December 2026): `routed_top.png`, `routed_bottom.png`, `render_top.png`, `render_bottom.png`, `render_iso.png`; `front_modules.png` and `j18_charge_port.png` are older views |
| `scripts/` | Python scripts that generated the first schematic and board, plus helpers (see below) |

## What is on the board (v1)

| Function | Parts |
|---|---|
| Brain | ESP32-CAM (U1) on two 1 × 8 sockets, camera at the front |
| USB and programming | USB-C data port J4 (rear) → USBLC6-2SC6 (U2) → CH340C (U5); BOOT button SW1 on IO0. No EN pin on the ESP32-CAM header, so no reset or auto-boot: flashing needs a power cycle |
| Charging | Second USB-C J2 (charge only); each port feeds the TP4056 (U3) through its own B5819W; red CHG / green FULL LEDs |
| Battery | 1 × 18650 holder BT1, LiPo on J1 (JST-PH) or wires on the 2-pin screw terminal J3 (Phoenix MPT 2.54 mm, added 10 December 2026); DW01A (U4) + 2 × AO3400A protection |
| Bulk capacitors | On VSYS, one per rear corner, fit one of each pair: C13/C14 4700 µF 16 V (D16 × 20 mm, LCSC C47896) or C15/C16 10000 µF 16 V (D16 × 35 mm, C240406), 7.5 mm pitch. The pairs share holes. C12 470 µF stays |
| Power switching | Soft power button SW2 or slide switch SW3 (fit one); AO3401A P-FETs for reverse block, load sharing and the main switch; power hold from the XL9535 |
| 3.3 V | AP2112K-3.3 LDO (U6, SOT-23-5, LCSC C51118): 600 mA, about 0.2 V dropout at 0.5 A. It replaced the TPS63001 buck-boost and its 1.5 µH L1 on 11 December 2026 (leadless VSON-10, hard to hand-solder). +3V3 holds 3.3 V down to a cell of about 3.5 V, then follows the cell |
| Motors | 4 × N20 on brackets M3–M6; 4 × L9110S drivers (U14, U15, U17, U18); motor pads J6, J8, J15, J17 next to the drivers, each with a parallel 2-pin pad near its motor (J7, J9, J16, J18).* Plain 43 mm wheels (since 11 December 2026; the 3D view shows them too). `scripts/set_mecanum.py mecanum` brings back the mecanum models (`scripts/make_mecanum_wrl.py` rebuilds them; old renders `outputs/renders/render_mecanum_*.png`) |
| PWM | PCA9685 (U8, 0x40): channels 0–7 drive the motors, 8–15 go to the PWM header J5 |
| I/O expander | XL9535 (U13, 0x20): bumpers, user buttons, IMU interrupt, power sense and hold, ToF XSHUT; interrupt to IO13 |
| ADC | ADS7830 (U7, 0x48): CH5 light sensor, CH6 battery voltage, CH7 system voltage, CH0–CH4 free |
| Light sensor | GL5528 LDR (R78) from 3V3 to CH5 with a 10k pull-down (R79) and 100 nF filter (C47). The ADS7830 uses its internal 2.5 V reference, so readings clip in bright light. R78 sits at (151.5, 56.5), with R79 and C47 just below it; the AIN5 track runs to U7 pin 6 |
| LED rings | NeoPixels only (since 11 December 2026): at each wheel, 4 × XL-5050RGBC-2812B on top 7.6 mm from the centre (front, right, rear, left; D8–D23) with a 100 nF on each diagonal, around the centre pair below |
| NeoPixels | 24 × XL-5050RGBC-2812B on one chain from IO12 (33 Ω, 10k pull-down): per ring the centre top, the 4 ring LEDs and the centre bottom (D24–D27, D44–D47) in a row; order in [../docs/design/ring_channels.csv](../docs/design/ring_channels.csv). About 60 mA each at full white (1.4 A for all 24 on VSYS): cap the brightness in firmware |
| Displays | 2 × 0.96" OLED (J10 left, J11 right, both 0x3C) behind a PCA9546A I²C switch (U16, 0x71). J13 and J14 are vertical 1x4 sockets wired in parallel with J10 and J11, for mounting an OLED flat; fit one socket per side (their courtyards overlap on purpose). Since 11 December 2026 the two upright OLEDs sit 1.1 mm apart, centred on the board (pin centres x 118.23 and 146.63); the sensor riser stands behind them |
| Sensors | Front distance sensor, fit one: VL53L0X time-of-flight on a straight 1x6 socket (J23, 0x29, XSHUT on XL9535 P11; right-angle until 11 December 2026) or HC-SR04P 3.3 V ultrasonic on a 1x4 socket (J24: TRIG from XL9535 P05, ECHO to ESP32-CAM IO4). Each plugs in on its riser, behind the OLED eyes and 2 mm above them (see Files). GY-521 / MPU-6050 IMU (J12, 0x68); 4 × bumper micro switches (SW6–SW9) |
| User I/O | USER1/USER2 buttons (SW4, SW5), buzzer BZ1 on IO2 |
| Servos | 2 × SG90 in through-board cut-outs M1, M2; headers J20 (M1, PCA9685 ch 14) and J19 (M2, ch 15), spare headers J21 (ch 12) and J22 (ch 13); all also on J5; servo + is VSYS |
| Mounting | One M3 hole H1 near the centre; ball caster CST1 on two M3 standoffs at the front |
| Logo and QR code | WORKSHOP DIY logo on the front (gold: copper with the mask open). QR code G1 on the bottom silkscreen, about (114–126, 99–111) mm, reading from below: it opens https://github.com/abourdim/4wd_camera_robot_neo (redrawn 11 December 2026 for this repository). A second copy, G2, goes on the top silkscreen (parked to the right of the board until placed). Every add-on board carries a QR code on its back that still opens the original repository, https://github.com/abourdim/4wd_camera_robot |

\* The board values of the far motor pads J7, J9, J16 and J18 all read "Motor FR"; go by the reference.

ESP32-CAM pins: IO14 SDA, IO15 SCL, IO13 XL9535 interrupt, IO12 NeoPixel data, IO2 buzzer, IO0 boot,
IO4 HC-SR04P ECHO (shared with the module's flash LED, which glows with each echo pulse), U0R/U0T to the
CH340C. IO16 (PSRAM) is left alone.

## Check results (11 December 2026)

- **ERC: 0 violations.** One error is excluded on purpose: U1 pin 16 (`GND_3`) reaches GND only through
  solder jumper **JP1**, which is open by default, so ERC sees an undriven power pin. The exclusion and its
  comment are stored in `4wd_camera_robot_neo.kicad_pro`.
- **DRC: 4 errors, 0 unconnected items, 0 schematic parity issues** (rechecked after the eyes moved together). The 4 errors are courtyard overlaps
  between either/or footprints, accepted: J10/J13 and J11/J14 (OLED upright or flat), C13/C16 and C14/C15 (4700 µF
  or 10000 µF). J23 and J24 no longer overlap since J23 became a straight socket.
- **Warnings, all accepted:** silkscreen past the board edge (the 16 mm capacitor outlines and the edge-mounted
  parts) and silkscreen overlaps (KiCad caps each list at 199), 34 silkscreen over copper, 4 co-located holes
  (the either/or capacitors share holes) and one footprint-library note (H1).
- **Re-annotation (8, 9 and 10 December 2026):** the schematic was re-annotated and the board follows it.
  On 10 December the new screw terminal took J3, so every connector from the USB-C port up moved one number
  (USB-C J3 → J4, … VL53L0X J22 → J23, HC-SR04P J23 → J24). Board text labels were renamed to match (J10 OLED,
  J11 OLED, J12 IMU, J23 TOF, J19 M2, J20 M1, …), and so were the riser labels (J23 / J24 -> 52 mm). The N20
  motor footprints are board-only, M3–M6 (FL, FR, RL, RR).

## Routing

- **Net classes:** Power (BAT±, VIN, VBUS, VSYS, motor outputs) 0.8 mm, VSYS 0.6 mm, 3V3 0.4 mm, USB pair 0.3 mm,
  default 0.25 mm; clearance 0.2 mm; vias 0.6 mm / 0.3 mm drill. Board minimums 0.15 mm, copper to edge 0.5 mm.
- **How (re-routed 7 December 2026 after the placement rework):** Freerouting 2.6 from the command line
  (20 passes, optimizer off), then a second Freerouting pass that routed GND as tracks instead of relying on the
  pours, then a clearance-checked grid router for the last connections. Later additions (J24, the bulk
capacitors, VSYS at 0.6 mm to C15/C16) were routed on top. The screw terminal J3 (10 December 2026): its
  BAT- pad runs 0.8 mm on F.Cu to the BAT- via near U4; its BAT_RAW pad reaches BT1 pin 1 at 0.8 mm through
  6 vias, because it has to cross the busy middle of the board. BUMP_RL was moved off J3's pad, round its right side.
- **Wire slot above J3 (10 December 2026):** the B.Cu SDA, +3V3 and BUMP_FL runs that crossed the new Edge.Cuts
  slot at (142.5–147.7, 81.8–84.5) were re-routed round it, keeping 0.5 mm from the edge.
- **Longer rear and bulk capacitors moved (10 December 2026):** the outline was stretched about 6 mm at the
  rear; the rear bumpers SW8/SW9 and the corner holes moved with it, and the bulk capacitors C13–C16 moved from
  the front corners to the rear corners. The old VSYS runs to the front corners were removed; VSYS now runs
  0.6 mm on F.Cu to C15/C16 and BUMP_RL/RR were extended to the new switch pads. The front-left GND pour round
  SW6 had relied on the capacitors' through-hole pads to join the bottom pour, so 2 GND vias at (104.0, 23.75)
  and (105.0, 23.75) now stitch it.
- **Chassis outline (7 December 2026):** Edge.Cuts imported from `chassis/iterations/chassis10.svg` (repo root). The bumper switches SW6–SW9
  sit on the four corner ears; SW6–SW9, C20/C21 and J2 were moved by hand to fit. BUMP_FL/FR/RL/RR run down the
  middle of each ear's 4 mm arm; USB_DM's bottom run was lifted above the rear-right notch. Ball caster CST1
  (W420 rhomboid on 2 × M3 × 6.5 mm standoffs) sits on the two chassis holes 40 mm apart at the front.
- **3.3 V regulator swap (11 December 2026):** U6 is now an AP2112K-3.3 (SOT-23-5 `_HandSoldering`) at the old
  TPS63001 spot, and L1 with its switch-node tracks is gone (R25/R26 keep the place they took to clear L1).
  VIN (pin 1) and EN (pin 3) are joined at 0.5 mm round the left of the GND pad and reach C8 through EN's old
  VSYS track; GND (pin 2) drops to the bottom pour through a via under the body; VOUT (pin 5) feeds the old
  +3V3 run to C10/C11. The C9 → VSYS-via diagonal moved 0.3 mm away from the NC pad (pin 4).
- **NeoPixel rings (11 December 2026):** the 3 mm LEDs, 330 Ω resistors and PCF8574AM U9–U12 were deleted with their
  tracks, and each ring got 4 × 5050 NeoPixels at 7.6 mm from the centre LED (top/bottom at 0°, left/right at 90°) with
  a 100 nF cap on each diagonal (5.66 mm, 45°/135°), the layout of the 2WD neo board. F.Cu tracks and all vias within
  11 mm of each ring centre were removed and the rings re-routed with Freerouting 2.6 (fanout and optimizer off,
  net classes on, neck-down limited to 0.3 mm, 0.55 mm from the edge); everything else kept its old copper. New
  segments were then widened to their class width where clearance allowed. Result: 366 new segments and 62 new vias;
  VSYS in the rings is mostly 0.3 mm (255 mm of it; at most 4 NeoPixels, about 240 mA, per ring), the FR motor pad
  J6 and RR pad J15 have 0.3 mm stretches (8–12 mm), and FL pad J8 pin 1 has a 14.7 mm run at 0.25 mm next to the
  board edge. The inner GND pours of the FL and FR rings were cut off by the ring tracks, so each got a stitching
  via to the bottom pour (at 96.66, 48.80 and 177.41, 40.78).
- **Net-class fix (11 December 2026):** the Power class patterns still named the motor pads by their pre-10 December
  numbers (J5, J7, J14, J16). They now name J6, J8, J15 and J17, so the motor nets are 0.8 mm class again.
- **Eyes closer (11 December 2026):** the sensor riser now stands behind the OLEDs instead of between them, so
  J10/J13 moved 13.08 mm right and J11/J14 12.02 mm left: the OLED modules are 1.1 mm apart, symmetric about the
  board centre (x 132.43), their courtyards just clear of J23. The two 7.2 mm holes at (117, 28) and (146, 28) were
  deleted to make room. J23 became a straight PinSocket_1x06 on the same pads, so its nets did not move. All copper
  in x 99–125 and 139.5–166, y 23.5–39 was cut and re-routed with Freerouting 2.6 (same settings as the rings),
  new power segments were widened where clearance allowed, and the OLED labels moved with their sockets.
- **USB-C VBUS (Net-(D1-A), J4 A4/B9 and A9/B4):** 0.4 mm, necking to 0.3 mm at the J4 pads, the widest that fits
  between the connector pins. Vias stay outside the pads and clear of J4's plastic pegs. Fine for charging
  current up to about 1.5 A.
- **BAT+:** the Q2/R7 end reaches the rest of BAT+ the long way round L1: 24.8 mm at 0.8 mm with 6 vias.
- **Board edge:** no copper within 0.5 mm of Edge.Cuts. Tracks Freerouting put closer were removed and re-routed
  inside a temporary keep-out.
- **GND:** pours on F.Cu and B.Cu plus GND tracks. GND pads where the pour could not fit 2 thermal spokes
  are set to a solid connection: J5 pin 10, J15 pin 2, R26 pin 2, SW6 pin 3, SW9 pin 3, U8 pin 14, and in the rings
  (11 December 2026) C36, C47, C48, C52, C53, C54, C57 pin 2 and D8, D10, D15, D17 pin 3; J11 pin 4 since the eyes moved.
- **Antenna:** copper keep-out on both layers under the ESP32-CAM antenna, plus a board cut-out there.
- **Check by eye:** a few short necks remain where Freerouting narrowed a track to reach a fine-pitch pad
  (six default-class segments at 0.15–0.19 mm, short 3V3/VSYS stubs at 0.24 mm). Look at BAT+ around L1 and at
  the J4 VBUS necks before ordering.

### NeoPixel chain (index → LED)

One chain from IO12, ring by ring, so the data line only goes top ↔ bottom through a via inside each ring and
crosses the board three times (NEO_D2, NEO_D4, NEO_D6). Ring LEDs go clockwise seen from above.

| Ring | Indices | Order |
|---|---|---|
| FL | 0–5 | D24 centre top, D8 left, D9 front, D10 right, D11 rear, D25 centre bottom |
| FR | 6–11 | D26 centre bottom, D12 right, D13 rear, D14 left, D15 front, D27 centre top |
| RR | 12–17 | D44 centre top, D16 left, D17 front, D18 right, D19 rear, D45 centre bottom |
| RL | 18–23 | D46 centre bottom, D20 right, D21 rear, D22 left, D23 front, D47 centre top |

The bottom pixels light the floor under each wheel. Suggested use: front pixels white (headlights), rear red,
side pixels amber for turn signals, centre top for status.

## Silkscreen labels

Every reference on the main board and on the add-on boards is 0.6 mm (0.1 mm line), placed centred beside its
part, clear of pads and other silkscreen (10 December 2026). Four have no clean spot and keep their place: C2,
SW7, and C13/C14 (which sit on top of C16/C15). Pin labels on the add-on boards are 0.6 mm too, lined up
0.25 mm from their connector outline; the boards' minimum text height is set to 0.6 mm.

## Hand-solder footprints

- **Passives and LEDs:** 0805 `_HandSolder`.
- **Small transistors and chips:** SOT-23 / SOT-23-5 / SOT-23-6 `_Handsoldering`.
- **Driver, charger, USB-serial:** so-8, ESOP-8 and SOIC-16 `_HandSolder`.
- **Made for this board** (pads 0.7–0.9 mm longer outward): TSSOP-16/24/28 (ADS7830, PCA9546A, XL9535,
  PCA9685); USB-C 16P; JST-SH.
- **Through-hole:** everything else.

## Design notes

1. **No EN pin on the ESP32-CAM header.** No reset button, no auto-reset, and (since v1) no auto-boot
   transistor either: CH340C DTR/RTS are left unconnected. To flash, hold BOOT (or let the tool wait) and power-cycle.
2. **I²C switch at 0x71.** U16's A0 is tied to 3.3 V so the PCA9546A does not answer at 0x70, the PCA9685
   all-call address. The firmware writes 0x01 (left OLED) or 0x02 (right OLED) to 0x71 before drawing.
3. **One VL53L0X** (range about 2 m, was 4 m with the VL53L1X). It keeps the default address 0x29; its XSHUT is on XL9535 P11, so the firmware can still
   reset it.
4. **18650 holder crosswise on the bottom,** between the front and rear motors; it does not fit lengthwise
   (an N20 with gearbox is 29 mm long).
5. **3.3 V comes from an LDO, not a buck-boost** (since 11 December 2026), so every chip can be soldered with an
   iron. It cannot boost: below a cell of about 3.5 V the 3.3 V rail follows the battery. The ESP32-CAM keeps
   working to about 3.0 V (cell about 3.2 V), so the firmware should stop at about 3.3 V on `VSYS_SENSE`. The
   AP2112K gives 600 mA: keep the module's flash LED off (short glows from the HC-SR04P echo on IO4 are fine).
6. **Battery protection uses 2 × AO3400A** instead of an FS8205A, as on v5.2 (easier to hand-solder);
   FS8205A (SOT-23-6) is a drop-in alternative.
7. **Ring LEDs are SMD NeoPixels** (since 11 December 2026), so nothing pokes through above the motors any more.
   The 3 mm LEDs, their 32 resistors and the four PCF8574AM ring drivers (0x38–0x3B) are gone; those I²C
   addresses are free.
8. **Bottom NeoPixels sit over the gearboxes.** Their 1.6 mm height is close to the gearbox top; check the gap
   on the prototype.
9. **Decoupling:** 14 capacitors sit about 2 mm from their supply pins; C2 at the TP4056 stays at 5 mm (no room).
   The TP4056 exposed pad has 6 GND vias for heat.
10. **Two USB-C ports at the rear:** J4 for data and programming, J2 for charging only. Each feeds the charger
    through its own Schottky, so two sources never back-feed.

## Open items

- **Mounting holes:** only H1 (centre) so far; the chassis holes are in the LightBurn file
  (`../chassis/chassis.lbrn2`).
- **BOM:** `outputs/4wd_camera_robot_neo_bom.csv` misses J24 and C13–C16; `production/bom.csv` is current.
  The schematic PDF was regenerated on 10 December 2026.
- **Motor pad values:** J7, J9, J16, J18 all read "Motor FR" on the board.
- **IMU orientation:** the socket is the v8 footprint (module standing up); the spec had it lying flat.
- **Ring NeoPixels near the OLED sockets:** check the OLED modules clear the front ring NeoPixels when fitted.
- **LCSC numbers** still marked `check` in the BOM, including J23: a straight 1×6 2.54 mm female header, 8.5 mm tall
  (the right-angle C54876735 no longer fits; it was taken out of the LCSC carts).
- **Risers near the antenna:** the VL53L0X riser stands about 1 mm behind J23 (y 36.1–37.7), 3.7 mm in front of the
  ESP32-CAM and just over the antenna keep-out. Check the Wi-Fi range with it fitted.

## Scripts (`scripts/`)

The `gen_*.py` scripts built the first schematic and board from `circuit.py`. **Do not rerun `run_all.sh`
on the v1 files:** the board and schematic have been edited by hand and by routing since, and a rebuild would
overwrite that work. The scripts also still contain the Windows paths they were written with.

| Script | Purpose |
|---|---|
| `circuit.py` | The circuit as Python data (parts, nets, LCSC numbers) |
| `gen_sch.py`, `gen_fp.py`, `gen_pcb.py` | Generate the schematic, project footprints and board |
| `place_opt.py`, `pinswap.json` | Placement optimiser and the pin swaps it chose |
| `route.py`, `textfit.py`, `silk.py`, `silkclip.py` | Schematic wiring, text placement, silkscreen placement and clipping |
| `fill_zones.py` | Refill the GND pours |
| `review.py`, `analyze.py` | Placement and board checks |
| `lcsc_cart.py` | Build an LCSC cart for N hand-assembled robots: `docs/ordering/lcsc_cart_<N>_robots.csv` (what earlier LCSC orders in `00_inventory/csvs` don't cover), `_full.csv` (everything) and a formatted [HTML page](../docs/ordering/lcsc_cart_5_robots.html). Run `python kicad/scripts/lcsc_cart.py 5` from the repo root |
| `order_cost.py` | Fetch live JLCPCB/LCSC prices and write [`docs/ordering/order_and_cost.html`](../docs/ordering/order_and_cost.html) (costs for 5 to 100 boards). Reads `production/bom.csv` and the board; either/or alternatives are listed in `ALTERNATIVES` at the top. Run from the repo root after regenerating the production files |
| `md2html.py` | Make the `.html` version of every Markdown doc. Run it after editing any `.md` file |
