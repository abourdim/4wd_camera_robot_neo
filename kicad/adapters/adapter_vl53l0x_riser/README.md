# VL53L0X riser

A small vertical board that plugs into the main board's **J23** right-angle socket and holds the VL53L0X module
**above the OLEDs**, assumed to be 50 mm high. **Nothing changes on the main board.**

![front](render_top.png)

| | |
|---|---|
| Outline | 20 × 55.5 mm with 2 mm rounded corners, 2 layers, 1.6 mm, stands upright |
| J1 | 1×6 male header, straight, body on the **back**; its pins point backward into J23's opening |
| J2 | 1×6 female socket, straight, on the **front**; the module plugs in from the front, as it does in J23 |
| Wiring | 1:1. Pin 1 VIN (+3V3), 2 GND, 3 SCL, 4 SDA, 5 GPIO1, 6 XSHUT, the same pin order as J23 |
| C1 | 100 nF 0805 (C314285) across +3V3 / GND on the front, next to the sensor's supply pins |
| D1, R1 | power LED on the front, marked PWR: red 0805 LED (C7496834) with 1 kΩ (C95781) from +3V3, about 1.3 mA. It lights when the sensor has power |
| Logo | WORKSHOP DIY in gold (copper with the mask open), copied from the main board, on the front |
| QR code (G1) | Links to the project page, https://github.com/abourdim/4wd_camera_robot. 11.5 × 11.5 mm on the back silkscreen, reading correctly from below (white background, dark modules show the mask; 0.35 mm modules with a 2-module border). **Parked to the right of the board: place it by hand** |
| State | **Routed** (10 December 2026): ERC 0, DRC 0 errors, 0 unconnected. The 6 pin-to-pin runs are straight tracks on the back (0.5 mm for VIN/GND, 0.3 mm for the signals), clear of the front copper logo; C1, R1 and D1 join them on the front through 2 vias. |

## Coordinates and heights

The board is drawn standing up. **x = main-board x**, so each pin sits exactly in front of its J23 pin (138.75 …
126.05; pin 1 is on the right when you look at the front). **y = minus the height above the main board**, in mm.
The User.Comments layer marks 50 mm (OLED top) and 52 mm.

| Height above main board | What is there |
|---|---|
| 0 mm | riser bottom edge, resting on the main board |
| 1.27 mm | J1 pad row, the same height as J23's contacts |
| 53.27 mm | J2 pad row |
| **52 mm** | **bottom of the module** (its pins sit 1.27 mm above its lower edge), 2 mm above the 50 mm OLEDs |
| 55.5 mm | riser top edge |

J1's pads are 1.4 mm tall (instead of 1.7 mm) to keep 0.5 mm of copper clearance from the bottom edge. That is why DRC
reports a footprint mismatch on J1.

## Fit

- The riser is 20 mm wide (x 122.4 … 142.4) and fits in the gap between the two OLED modules (x 118.8 … 145.0).
- **J23 and J24 (SR04) are either/or** on the main board. Don't fit the SR04 while this riser is used.
- A 55 mm tower held only by J23's pins acts as a lever. If it wobbles, glue or tie it to the chassis.
