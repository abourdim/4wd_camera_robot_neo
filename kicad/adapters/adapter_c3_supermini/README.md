# ESP32-C3 SuperMini plug-in adapter

A small board that takes the place of the AI-Thinker ESP32-CAM in the main board's U1 sockets and carries an
**ESP32-C3 SuperMini** instead. **Nothing changes on the main board.** The background and trade-offs are in
[docs/design/esp32c3_supermini_study.md](../../../docs/design/esp32c3_supermini_study.md) (option A).

![top](render_top.png)

| | |
|---|---|
| Outline | 27.1 × 30.55 mm (y 57.0–87.55): it starts just in front of the pins and runs 6 mm past the ESP32-CAM outline at the rear, for the antenna, 2 mm round corners, 2 layers. A 4.2 × 3.25 mm notch at the right rear corner (x > 141.1, y > 84.3) clears the main board's J3 screw terminal |
| J1, J3 | 1×8 male headers **on the bottom side**, at the ESP32-CAM pin geometry (rows 22.86 mm apart) |
| Logo (G2) | WORKSHOP DIY in gold (copper with the mask open), copied from the main board, on the **bottom** side in the rear strip, behind the antenna cutout |
| J2, J4 | 1×8 female sockets on top for the SuperMini (rows 15.24 mm apart), mounted **vertically**: the module's long side runs front to back, USB-C toward the front, alongside the ESP32-CAM headers |
| JP1 | solder jumper, bridged: robot 3V3 rail ↔ SuperMini 3V3 |
| State | Routed (10 December 2026): 2 layers, 0.25 mm signals, 0.5 mm power, no copper pours, one keep-out rule area at the antenna. DRC 0 errors, 0 unconnected, schematic parity 0. |

The board uses the main board's coordinates, so J1 pin 1 sits exactly on U1 pin 1 (143.2, 59.08).

## Pin map

| ESP32-CAM pin (main board net) | Adapter | SuperMini |
|---|---|---|
| 2 IO2 (/BUZZ) | J1.2 | GPIO4 |
| 3 IO14 (/SDA) | J1.3 | GPIO6 |
| 4 IO15 (/SCL) | J1.4 | GPIO7 |
| 5 IO13 (/INT_N) | J1.5 | GPIO5 |
| 6 IO12 (/NEO_IO) | J1.6 | GPIO10 |
| 7 GND, 12 GND | J1.7, J3.4 | GND |
| 9 3V3 (+3V3) | J3.1 → JP1 | 3V3 |
| 11 IO0 (/IO0) | J3.3 | GPIO9 (BOOT) |
| 14 U0R (/ESP_RX) | J3.6 | GPIO20 (RX) |
| 15 U0T (/ESP_TX) | J3.7 | GPIO21 (TX) |
| 1 IO4, 8 5V, 10 IO16, 13 VCC, 16 GND_3 | — | not connected |

SuperMini 5V and GPIO0–3, GPIO8 are left free.

## Mounting

- The SuperMini sits **component side up** (chip, buttons and USB-C visible), standing **vertically**: USB-C
  toward the front, sticking out about 0.8 mm past the adapter's front edge, the ceramic antenna toward the rear. The sockets sit
  right beside the ESP32-CAM headers (J4 next to J3, J2 next to J1). Its GPIO5…21 row is J4 (left), its
  5V/GND/3V3/GPIO4…0 row is J2 (right, ESP32-CAM pin 1 side).
- Every pin is labelled on both sides: GPIO number + signal inside each SuperMini socket row, and the
  ESP32-CAM pin number between each header and its socket.
- Fit J1/J3 on the bottom (short pins up through the adapter, soldered on top), J2/J4 on top.
- **JP1** (at the rear, behind the antenna cutout): bridged by default, so the robot's 3.3 V regulator (U6) powers the SuperMini. With the jumper bridged and USB
  plugged in, the SuperMini's LDO also drives the robot's 3V3 rail. Cut JP1 if that matters. The SuperMini
  then runs from USB only, so flash it with the robot switched off, or bridge JP1 again for normal use.

## Wi-Fi antenna

The SuperMini's ceramic chip antenna is at the module's end opposite USB-C, between the two pin rows. With
USB-C at the front, the antenna sits at the rear end of the module (about y 74.7–78.7):

- **Adapter.** The board is 6 mm longer at the rear, and a 5.5 × 6.2 mm cutout with rounded corners
  (x 129.0–134.5, y 74.0–80.2) leaves no FR4 and no copper under the antenna. A keep-out rule area (both
  layers, x 128.5–135.0, y 73.5–80.7) keeps tracks away from its edge. The adapter has no copper pours.
- **Main board.** The antenna is **not over** the main board's `ANTENNA_KEEPOUT` (y 37.3–52.8, the
  copper-free area made for the ESP32-CAM antenna). It sits over the rear of the U1 area, which has copper,
  so expect less Wi-Fi range than the ESP32-CAM had.

Many SuperMini boards also have a weak, badly matched antenna. They fail to connect (`AUTH_EXPIRED`) or
drop out at full transmit power. The usual cure is in firmware: lower the TX power just after
`WiFi.begin()`:

```cpp
WiFi.begin(ssid, pass);
WiFi.setTxPower(WIFI_POWER_8_5dBm);
```

If that is not enough, buy a newer revision or a "SuperMini Plus". Some users also solder a ~31 mm wire
antenna to the antenna feed. Results with the wire mod are mixed.

## Not verified yet

- **Which row is which.** The row assignment follows the ProtoSupplies pinout drawing, a component-side view
  with USB-C up: GPIO5…21 on the left, 5V…GPIO0 on the right. SuperMini clones print their pin labels on the
  back, and a mirrored drawing would put +3V3 and GND on signal pins. Before the first power-up, check the
  module's back labels against the J3/J4 silkscreen.
- The adapter now reaches y 87.55, 6 mm past the ESP32-CAM outline. The notch clears the J3 screw terminal;
  the buzzer BZ1 still sits under the rear strip, so check its height against the gap under the adapter.
- SuperMini dimensions (22.5 × 18 mm, rows 15.24 mm apart, USB/antenna ends) come from public pinout pages,
  not from a measured board. Check them with a real module before ordering.
- Clearance of the USB-C plug next to the VL53L0X / OLED area of the main board, and the total height
  (header + 1.6 mm + 8.5 mm socket + module) under the top deck.
- No DRC was run.

## Files

- `adapter_c3_supermini.kicad_sch` / `.kicad_pcb` / `.kicad_pro`: the KiCad 9 project
- `adapter_c3_supermini.pdf`: schematic
- `erc.rpt`: ERC report (0 errors, 0 warnings)
- `render_top.png`, `render_bottom.png`, `render_iso.png`

The project is generated by [`../scripts/make_c3_adapter.py`](../../scripts/make_c3_adapter.py)
(`sch`, then `pcb`, with KiCad's Python). Running `pcb` again overwrites the board, including any routing
done since, so after the first hand edits, edit in KiCad instead.
