# Study: replacing the ESP32-CAM with an ESP32-C3 SuperMini

Question (8 December 2026): replace the brain U1 (AI-Thinker ESP32-CAM) with an **ESP32-C3 SuperMini**, with
the **fewest possible changes** to the board. Nothing here is decided and no design file has been changed.
See also [enhancements.md](enhancements.md) and [todo.md](../todo.md).

## 1. The decision to make first: the camera

The ESP32-C3 has **no camera interface**. With a C3 SuperMini the robot loses its camera (and with it
video streaming and any vision features). Everything else on the board keeps working, because the board
talks to the brain through only seven signals (section 2).

- If the camera is not needed: the C3 SuperMini is a good, cheap fit. Read on.
- If the camera is needed: the same adapter idea works with a **Seeed XIAO ESP32S3 Sense** (camera, 8 MB
  PSRAM, microSD, native USB) instead; see section 7.

## 2. What U1 does on this board today

U1 sits on two 1 × 8 sockets, 22.86 mm apart (pins 1–8 at x = 143.2, pins 9–16 at x = 120.34). Only these
pins are used:

| U1 pin | ESP32-CAM | Net on the board | Job |
|---|---|---|---|
| 2 | IO2 | /BUZZ | buzzer BZ1 |
| 3 | IO14 | /SDA | I²C data (every chip on the board) |
| 4 | IO15 | /SCL | I²C clock |
| 5 | IO13 | /INT_N | XL9535 interrupt (bumpers, buttons, IMU, power sense) |
| 6 | IO12 | /NEO_IO | NeoPixel data |
| 7, 12 | GND | GND | ground |
| 9 | 3V3 | +3V3 | power in, from U6 (AP2112K-3.3 LDO) |
| 11 | IO0 | /IO0 | BOOT button SW1 |
| 14 | U0R | /ESP_RX | from the CH340C (programming) |
| 15 | U0T | /ESP_TX | to the CH340C |
| 16 | GND_3 | JP1-A | through solder jumper JP1 (open by default) |
| 1, 8, 10, 13 | IO4, 5V, IO16, VCC | not connected | |

Everything else (motors, LEDs, ADC, sensors, displays, power hold) hangs off I²C, so the brain needs very few
pins. That is what makes a swap easy.

## 3. ESP32-C3 SuperMini in short

- ESP32-C3 (single-core RISC-V, 160 MHz, 400 KB SRAM, 4 MB flash, no PSRAM), Wi-Fi 2.4 GHz and Bluetooth 5 LE.
- About 22.5 × 18 mm, ceramic chip antenna, USB-C with **native USB** (serial and JTAG built in: no
  USB-serial chip needed, flashing without buttons), BOOT (GPIO9) and RESET buttons, blue LED on GPIO8, its
  own 3.3 V LDO.
- Two rows of 8 pins, 2.54 mm pitch: 5V, GND, 3V3, GPIO4, 3, 2, 1, 0 on one side; GPIO5, 6, 7, 8, 9, 10,
  20 (RX), 21 (TX) on the other. Check the row spacing on your module before drawing anything (seller drawings
  show about 15.2 mm, so it does **not** fit the ESP32-CAM sockets directly).
- Pins to keep free of anything that pulls them low at power-up: GPIO2, GPIO8, GPIO9 (boot straps).
  GPIO5 is on ADC2, which is fine as a digital pin.
- Several SuperMini batches have weak Wi-Fi range (antenna layout). Buy from a seller with good reviews and
  test range early.

## 4. Option A (recommended for "minimal"): an adapter, no change to the main board

A small carrier board, about 27 × 30 mm, with two 1 × 8 male headers 22.86 mm apart underneath (it plugs into
U1's existing sockets) and the SuperMini soldered on top. The main board, its gerbers, BOM and routing
stay exactly as they are.

The adapter project now exists: [kicad/adapters/adapter_c3_supermini](../../kicad/adapters/adapter_c3_supermini/README.md). It
has the full ESP32-CAM outline (27 × 40.5 mm) with the SuperMini mounted crosswise and a 3V3 solder jumper
(JP1). It is placed but not routed.

| ESP32-CAM socket pin | Net | SuperMini pin | Why this pin |
|---|---|---|---|
| 3 (IO14) | /SDA | GPIO6 | any pin can do I²C; not a strap pin |
| 4 (IO15) | /SCL | GPIO7 | |
| 5 (IO13) | /INT_N | GPIO5 | digital input with interrupt |
| 6 (IO12) | /NEO_IO | GPIO10 | RMT output for the NeoPixels |
| 2 (IO2) | /BUZZ | GPIO4 | PWM (LEDC); avoids strap pin GPIO2 |
| 11 (IO0) | /IO0 | GPIO9 | the board's BOOT button SW1 keeps working as BOOT |
| 14 (U0R) | /ESP_RX | GPIO20 (RX) | the CH340C keeps working as a second programming port |
| 15 (U0T) | /ESP_TX | GPIO21 (TX) | |
| 9 (3V3) | +3V3 | 3V3 | the board's U6 LDO powers the module |
| 7, 12 (GND) | GND | GND | |
| 16, 1, 8, 10, 13 | | not connected | leave the SuperMini 5V pin unconnected too |

Free SuperMini pins afterwards: GPIO0–GPIO3 (GPIO0–GPIO4 have the ADC that works with Wi-Fi) and GPIO8 (blue
LED). They could go to a small header on the adapter for later.

**Programming:** plug USB-C into the SuperMini itself. Native USB needs no BOOT/RESET juggling, which also
fixes today's "power-cycle to flash" problem (the ESP32-CAM header has no EN pin). The CH340C path on J3 still
works as a fallback: hold SW1, press the SuperMini's RESET.

**Points to watch:**

- **Two 3.3 V sources.** With USB plugged into the SuperMini, its LDO also drives the board's 3.3 V rail in
  parallel with U6. With the robot switched on this is normally harmless. With the robot switched
  off, the SuperMini's LDO (roughly 500 mA) would try to power all the 3.3 V logic from USB. Test once with a
  current meter. If it is a problem, put a Schottky diode in the 3V3 line on the adapter.
- **Height.** The SuperMini sits on the adapter, on the sockets: roughly 8.5 mm (socket) + 1.6 mm + the
  module. Check that the USB-C plug can reach it (nothing tall right beside the module on the USB side) and
  that the chassis or top deck clears it.
- **Antenna.** Keep the adapter's copper (and the main board's ground pour, as far as possible) away from the
  end of the SuperMini with the chip antenna; let that end overhang the adapter.
- **The camera opening** at the front of the board simply stays unused.

Cost: SuperMini ≈ €2–3 plus a small 2-layer adapter (a few euros at JLCPCB), against ≈ €6–8 for an
ESP32-CAM. No new order of the main board is needed.

## 5. Option B: change the main board, still small

If a new main-board order is planned anyway: replace the U1 footprint with a SuperMini footprint (two 1 × 8
sockets at the module's row spacing) in the same place, connect the same seven signals as in the table above,
and leave every other part as it is (the CH340C, J3, SW1 and U2 can stay fitted, or be marked DNP).

- Changes: one symbol and footprint, about ten short tracks, the 3D model; nothing else moves.
- Gains over option A: about 10 mm lower, no adapter, the antenna can sit right at a board edge with a ground
  keep-out under it.
- Cost: a new main-board order, DRC and production files again.

## 6. Option C (not minimal, listed for completeness)

Same as B, plus removing what native USB makes unnecessary: CH340C (U5), USBLC6 (U2), BOOT button SW1 and
their resistors and capacitors, and turning J3 into a charge-only port. It saves a few parts and a JLCPCB
Extended fee, but it means rerouting the rear of the board. Not recommended under "minimal changes".

## 7. If the camera must stay: XIAO ESP32S3 Sense

Same adapter idea as option A, with a Seeed **XIAO ESP32S3 Sense** instead of the SuperMini: ESP32-S3
(dual core 240 MHz, 8 MB PSRAM), OV2640 or OV3660 camera on its own small board, microSD, native USB.
About 21 × 17.5 mm plus the camera board, around €14. It has 11 GPIOs on its edge pins, enough for the seven
signals. The camera then looks out wherever the adapter points it, so the adapter must hold the camera
facing forward through the existing front opening or above it.

## 8. Firmware changes (whatever the option)

- Pin numbers (I²C on GPIO6/7, interrupt GPIO5, NeoPixels GPIO10, buzzer GPIO4) and the board target in the
  Arduino IDE / PlatformIO (ESP32C3 Dev Module, "USB CDC on boot" enabled for the serial monitor).
- Single core and no PSRAM: drop the camera code; Wi-Fi control, I²C, NeoPixels and the web page fit easily.
- Bonus: Bluetooth LE (for example a phone or gamepad controller), which the ESP32-CAM firmware did not use.

## 9. Recommendation

1. Decide on the camera (section 1).
2. Without the camera: **option A**, an adapter with an ESP32-C3 SuperMini plugged into the existing U1
   sockets. Zero change to the main board, about €5 in total, and native USB fixes the flashing problem.
3. With the camera: the same adapter, with a XIAO ESP32S3 Sense (section 7).
4. Fold the change into the main board (option B) only at the next board order.

Before committing, check on a real module: the SuperMini pin-row spacing and pinout, its Wi-Fi range, and the
3.3 V back-feed with USB plugged in (section 4).
