# VL53L0X riser

A small vertical board that plugs into the main board's **J23** socket (a straight 1×6 female header) and holds the
VL53L0X module **above the OLED eyes**, assumed to be 50 mm high. It stands just behind the eyes, so the two OLEDs
can sit side by side (1.1 mm apart). Redrawn on 11 December 2026, when J23 changed from a right-angle to a straight
socket; it now matches the HC-SR04P riser.

![front](render_top.png)

| | |
|---|---|
| Outline | 20 × 46.5 mm with 2 mm rounded corners, 2 layers, 1.6 mm, stands upright from 9 mm to 55.5 mm |
| J1 | 1×6 male header, **right-angle**, on the B side; its pins point **down** into J23, and its plastic body rests on J23's top (8.5 mm) |
| J2 | 1×6 female socket, straight, on the B side; the module plugs in from the front, facing forward, as it did in the old right-angle J23 |
| Wiring | By position: each J1 pin sits over the J23 pin of the same net, VIN (+3V3) on the right seen from behind (x 138.75), then GND, SCL, SDA, GPIO1, XSHUT (x 126.05). J2 has the module's order, pin 1 VIN. J1 is numbered from the other end (pin 1 XSHUT … pin 6 VIN) because a right-angle header on that side can only point down that way; the schematic mirrors J1 to match |
| C1 | 100 nF 0805 (C314285) across +3V3 / GND on the front, next to the sensor's supply pins |
| D1, R1 | power LED on the front, marked PWR: red 0805 LED (C7496834) with 1 kΩ (C95781) from +3V3, about 1.3 mA. It lights when the sensor has power |
| Logo | WORKSHOP DIY in gold (copper with the mask open), copied from the main board, on the front |
| QR code (G1) | Links to the project page, https://github.com/abourdim/4wd_camera_robot. 11.5 × 11.5 mm on the back silkscreen, reading correctly from below (white background, dark modules show the mask; 0.35 mm modules with a 2-module border). **Parked to the right of the board: place it by hand** |
| State | **Routed** (11 December 2026): ERC 0, DRC 0 errors, 0 unconnected. The 6 pin-to-pin runs are straight tracks on the B side (0.5 mm for VIN/GND, 0.3 mm for the signals), clear of the copper logo; C1, R1 and D1 join them on the F side through 2 vias. The 6 silkscreen warnings at the bottom edge are expected: J1's body sits flush with it |

## Which side faces where

The board is drawn standing up with **x = main-board x**, so each pin sits exactly over its J23 pin (138.75 …
126.05), and **y = minus the height above the main board**, in mm. Drawn that way, the KiCad top view is the board
seen **from behind the robot**: the **F side (logo, C1, R1, D1, PWR LED) faces backward** and the **B side (J1, J2,
pin labels) faces forward**. The User.Comments layer marks 50 mm (OLED top) and 52 mm.

The version committed before 11 December 2026 had J2 on the F side, so the sensor would have faced backward, and a
straight J1 whose pins pointed away from J23's opening. Don't build boards from that version.

| Height above main board | What is there |
|---|---|
| 8.5 mm | top of J23 (straight socket); J1's plastic body rests on it |
| 9 mm | riser bottom edge |
| 12.54 mm | J1 pad row |
| 53.27 mm | J2 pad row |
| **52 mm** | **bottom of the module** (its pins sit 1.27 mm above its lower edge), 2 mm above the 50 mm OLEDs |
| 55.5 mm | riser top edge |

## Fit

- J1's pins run 1.27 mm in front of the B face, so the riser stands **behind J23**: B face at main-board y 36.1, F face
  at 37.7. That is behind the OLED modules and their sockets, and 3.7 mm in front of the ESP32-CAM.
- The riser is 20 mm wide (x 122.4 … 142.4). From 9 mm up it clears the low right-angle OLED sockets J10/J11, and
  by 0.5 mm the 8.5 mm flat-mount sockets J13/J14. With flat-mounted OLEDs, check the modules clear the riser.
- **J23 and J24 (SR04) are either/or** on the main board. Don't fit the SR04 while this riser is used.
- A 55 mm tower held only by J23's pins acts as a lever. If it wobbles, glue or tie it to the chassis.
- It stands over the edge of the ESP32-CAM antenna keep-out: check the Wi-Fi range with it fitted.
