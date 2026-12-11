# HC-SR04P riser

A small vertical board that plugs into the main board's **J24** socket and holds the 3.3 V HC-SR04P **above the
OLEDs**, assumed to be 50 mm high. **Nothing changes on the main board.**

![front](render_top.png)

| | |
|---|---|
| Outline | 20 × 43 mm with 2 mm rounded corners, 2 layers, 1.6 mm, stands upright |
| J1 | 1×4 male header, **right-angle**, on the back; its pins point **down** into J24 |
| J2 | 1×4 female socket, **right-angle**, on the back; its opening points **up** at the top edge, and the SR04 plugs in there |
| Wiring | 1:1. Pin 1 VCC (+3V3), 2 TRIG, 3 ECHO, 4 GND, the same pin order as J24 |
| C1 | 100 nF 0805 (C314285) across +3V3 / GND on the front, next to the sensor's supply pins |
| D1, R1 | power LED on the front, marked PWR: red 0805 LED (C7496834) with 1 kΩ (C95781) from +3V3, about 1.3 mA. It lights when the sensor has power |
| Logo | WORKSHOP DIY in gold (copper with the mask open), copied from the main board, on the front |
| QR code (G1) | Links to the project page, https://github.com/abourdim/4wd_camera_robot. 11.5 × 11.5 mm on the back silkscreen, reading correctly from below (white background, dark modules show the mask; 0.35 mm modules with a 2-module border). **Parked to the right of the board: place it by hand** |
| State | **Routed** (10 December 2026): ERC 0, DRC 0 errors, 0 unconnected. The 4 pin-to-pin runs are straight tracks on the back (0.5 mm for 3V3/GND, 0.3 mm for TRIG/ECHO), clear of the front copper logo; C1, R1 and D1 join them on the front through 4 vias. |

## Coordinates and heights

The board is drawn standing up. **x = main-board x**, so each pin sits exactly over its J24 pin (128.63 … 136.25).
**y = minus the height above the main board**, in mm. The User.Comments layer marks 50 mm (OLED top) and 52 mm.

| Height above main board | What is there |
|---|---|
| 8.5 mm | top of J24 (vertical socket); J1's plastic body rests on it |
| 9 mm | riser bottom edge |
| 12.54 mm | J1 pad row |
| 41.97 mm | J2 pad row |
| **52 mm** | riser top edge = J2 opening = **bottom of the SR04**, 2 mm above the 50 mm OLEDs |

The SR04 is 20 mm tall, so its top is at about 72 mm. To change the height, move J2 and the top edge; the gap is
10.03 mm from J2's pads to its opening.

## Fit

- The riser is 20 mm wide (x 122.4 … 142.4). J1's pins run 1.27 mm in front of its B face, so it stands just behind
  J24 (B face at main-board y 31.4), behind the OLED eyes, which sit 1.1 mm apart since 11 December 2026. From 9 mm
  up it clears the OLED sockets. The 45 mm wide SR04 starts above the OLEDs, so it can overhang them.
- Both connectors sit on the **B** side. With x = main-board x, the KiCad top view is the board seen from behind the
  robot, so the B side (connectors, B labels) faces **forward** and the F side (logo) faces backward. The SR04 plugs in from above
  with its transducers facing forward, exactly as it does in J24.
- **J23 (VL53L0X) and J24 are either/or** on the main board. Don't fit the VL53L0X while this riser is used.
- A 52 mm tower held by one 1×4 socket acts as a lever. If it wobbles, glue or tie it to the chassis.

Silkscreen warnings at the top and bottom edges are expected: both connector bodies sit flush with the edge.
