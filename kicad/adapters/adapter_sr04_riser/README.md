# HC-SR04P riser

A small vertical board that plugs into the main board's **J24** socket and holds the 3.3 V HC-SR04P **3 mm above the
OLEDs**, whose tops are 26.6 mm high. **Nothing changes on the main board.** Shortened on 12 December 2026 from
43 mm to 20.6 mm, when the OLEDs moved side by side: the old version assumed 50 mm high OLEDs.

![front](render_top.png)

| | |
|---|---|
| Outline | 20 × 20.6 mm with 2 mm rounded corners, 2 layers, 1.6 mm, stands upright from 9 mm to 29.6 mm |
| J1 | 1×4 male header, **right-angle**, on the back; its pins point **down** into J24 |
| J2 | 1×4 female socket, **right-angle**, on the back; its opening points **up** at the top edge, and the SR04 plugs in there |
| Wiring | 1:1. Pin 1 VCC (+3V3), 2 TRIG, 3 ECHO, 4 GND, the same pin order as J24 |
| C1 | 100 nF 0805 (C314285) across +3V3 / GND on the front, next to the sensor's supply pins |
| D1, R1 | power LED on the front, marked PWR: red 0805 LED (C7496834) with 1 kΩ (C95781) from +3V3, about 1.3 mA. It lights when the sensor has power |
| Logo | WORKSHOP DIY in gold (copper with the mask open), copied from the main board, on the front |
| QR code (G1) | Links to the project page, https://github.com/abourdim/4wd_camera_robot. 11.5 × 11.5 mm on the back silkscreen, reading correctly from below (white background, dark modules show the mask; 0.35 mm modules with a 2-module border). **Parked to the right of the board: place it by hand** |
| State | **Routed** (12 December 2026): DRC 0 errors, 0 unconnected, 0 schematic differences. The 4 pin-to-pin runs are straight tracks on the back (0.5 mm for 3V3/GND, 0.3 mm for TRIG/ECHO); C1, R1 and D1 sit in a row under the logo and join them on the front through 2 vias. |

## Coordinates and heights

The board is drawn standing up. **x = main-board x**, so each pin sits exactly over its J24 pin (128.63 … 136.25).
**y = minus the height above the main board**, in mm. The User.Comments layer marks 26.6 mm (OLED top) and 29.6 mm (sensor bottom).

| Height above main board | What is there |
|---|---|
| 8.5 mm | top of J24 (vertical socket); J1's plastic body rests on it |
| 9 mm | riser bottom edge |
| 12.54 mm | J1 pad row |
| 19.55 mm | J2 pad row |
| 26.6 mm | top of the OLED eyes |
| **29.6 mm** | riser top edge = J2 opening = **bottom of the SR04**, 3 mm above the OLEDs |

The SR04 is 20 mm tall, so its top is at about 50 mm. To change the height, move J2 and the top edge; the gap is
10.05 mm from J2's pads to its opening.

## Fit

- The riser is 20 mm wide (x 122.4 … 142.4) and fits in the gap between the two OLED modules (x 118.8 … 145.0).
  The 45 mm wide SR04 starts above the OLEDs, so it can overhang them.
- Both connectors sit on the **back** face, so the front shows the logo and the labels. The SR04 plugs in from above
  with its transducers facing forward, exactly as it does in J24.
- **J23 (VL53L0X) and J24 are either/or** on the main board. Don't fit the VL53L0X while this riser is used.
- At 30 mm the riser is a short lever on one 1×4 socket. If it still wobbles, glue or tie it to the chassis.

Silkscreen warnings at the top and bottom edges are expected: both connector bodies sit flush with the edge.
