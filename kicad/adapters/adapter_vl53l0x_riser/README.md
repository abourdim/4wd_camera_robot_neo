# VL53L0X riser

A small vertical board that plugs into the main board's **J23** socket (a straight 1×6 female header) and holds the
VL53L0X module **3 mm above the OLED eyes**, whose tops are 26.6 mm high. It stands just behind the eyes, so the two OLEDs
can sit side by side (1.1 mm apart). Redrawn on 11 December 2026, when J23 changed from a right-angle to a straight
socket; it now matches the HC-SR04P riser. Shortened on 12 December 2026 from 46.5 mm to 24.1 mm, when the
OLEDs moved side by side: the old version assumed 50 mm high OLEDs.

![front](render_top.png)

| | |
|---|---|
| Outline | 20 × 24.1 mm with 2 mm rounded corners, 2 layers, 1.6 mm, stands upright from 9 mm to 33.1 mm |
| J1 | 1×6 male header, **right-angle**, on the B side; its pins point **down** into J23, and its plastic body rests on J23's top (8.5 mm) |
| J2 | 1×6 female socket, straight, on the B side; the module plugs in from the front, facing forward, as it did in the old right-angle J23 |
| Wiring | By position: each J1 pin sits over the J23 pin of the same net, VIN (+3V3) on the right seen from behind (x 138.75), then GND, SCL, SDA, GPIO1, XSHUT (x 126.05). J2 has the module's order, pin 1 VIN. J1 is numbered from the other end (pin 1 XSHUT … pin 6 VIN) because a right-angle header on that side can only point down that way; the schematic mirrors J1 to match |
| C1 | 100 nF 0805 (C314285) across +3V3 / GND on the front, next to the sensor's supply pins |
| D1, R1 | power LED on the front, marked PWR: red 0805 LED (C7496834) with 1 kΩ (C95781) from +3V3, about 1.3 mA. It lights when the sensor has power |
| Logo | WORKSHOP DIY in gold (copper with the mask open), copied from the main board, on the front |
| QR code (G1) | Links to the project page, https://github.com/abourdim/4wd_camera_robot. 11.5 × 11.5 mm on the back silkscreen, reading correctly from below (white background, dark modules show the mask; 0.35 mm modules with a 2-module border). **Parked to the right of the board: place it by hand** |
| State | **Routed** (12 December 2026): DRC 0 errors, 0 unconnected, 0 schematic differences. The 6 pin-to-pin runs are straight tracks on the B side (0.5 mm for VIN/GND, 0.3 mm for the signals); C1, R1 and D1 sit in a row above the logo and join them on the F side with 0.2 mm tracks. The 6 silkscreen warnings at the bottom edge are expected: J1's body sits flush with it |

## Which side faces where

The board is drawn standing up with **x = main-board x**, so each pin sits exactly over its J23 pin (138.75 …
126.05), and **y = minus the height above the main board**, in mm. Drawn that way, the KiCad top view is the board
seen **from behind the robot**: the **F side (logo, C1, R1, D1, PWR LED) faces backward** and the **B side (J1, J2,
pin labels) faces forward**. The User.Comments layer marks 26.6 mm (OLED top) and 29.6 mm (sensor bottom).

The version committed before 11 December 2026 had J2 on the F side, so the sensor would have faced backward, and a
straight J1 whose pins pointed away from J23's opening. Don't build boards from that version.

| Height above main board | What is there |
|---|---|
| 8.5 mm | top of J23 (straight socket); J1's plastic body rests on it |
| 9 mm | riser bottom edge |
| 12.54 mm | J1 pad row |
| 26.6 mm | top of the OLED eyes (0.96" modules in right-angle sockets) |
| **29.6 mm** | **bottom of the module** (its pins sit 1.27 mm above its lower edge), 3 mm above the OLEDs |
| 30.87 mm | J2 pad row |
| 33.1 mm | riser top edge |

## Fit

- J1's pins run 1.27 mm in front of the B face, so the riser stands **behind J23**: B face at main-board y 36.1, F face
  at 37.7. That is behind the OLED modules and their sockets, and 3.7 mm in front of the ESP32-CAM.
- The riser is 20 mm wide (x 122.4 … 142.4). From 9 mm up it clears the low right-angle OLED sockets J10/J11, and
  by 0.5 mm the 8.5 mm flat-mount sockets J13/J14. With flat-mounted OLEDs, check the modules clear the riser.
- **J23 and J24 (SR04) are either/or** on the main board. Don't fit the SR04 while this riser is used.
- At 33 mm the riser is a short lever on J23's pins. If it still wobbles, glue or tie it to the chassis.
- It stands over the edge of the ESP32-CAM antenna keep-out: check the Wi-Fi range with it fitted.
