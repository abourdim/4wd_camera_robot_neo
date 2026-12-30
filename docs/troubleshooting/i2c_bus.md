# I²C bus does not work: review and troubleshooting

Opened 29 December 2026. **Symptom:** on the robot's web page, 🧰 Test → **Missing parts** lists every
I²C chip (XL9535, PCA9685, ADS7830, PCA9546A, GY-521, distance sensor, OLEDs). When every chip is missing,
the fault is on the shared SDA/SCL lines, not in one chip.

**Status, 30 December 2026: open.** The boot log says **SCL (IO15) is held low**. What holds it is not found yet.
Next: section 4, *SCL held low*.

See also [../../kicad/README.md](../../kicad/README.md) (board) and
[../../firmware/README.md](../../firmware/README.md) (firmware).

## 1. Design review: no error found

The schematic was checked from a fresh netlist (`kicad-cli sch export netlist`, not the saved copy in
`kicad/outputs/`), then the PCB and the firmware. Nothing in the design explains a dead bus.

| Item | Result |
|---|---|
| ESP32-CAM pins | IO14 = SDA (U1 pin 3), IO15 = SCL (U1 pin 4). Same as the firmware (`sda: GPIO14`, `scl: GPIO15`) |
| ESP32-CAM footprint | Header order matches the AI-Thinker module. A module plugged in or footprinted the wrong way round would put its power pins on the wrong nets and would not start, so a module that boots is oriented right |
| U7 ADS7830 | SCL pin 14, SDA pin 15, VDD pin 16. A0 = A1 = GND → **0x48** |
| U8 PCA9685 | SCL pin 26, SDA pin 27, VDD pin 28. A0–A5 = GND → **0x40**. /OE and EXTCLK to GND (correct). Also answers at **0x70** (All Call) at power-up: normal |
| U9 XL9535 | SCL pin 22, SDA pin 23, VCC pin 24. A0–A2 = GND → **0x20**. /INT to IO13 with R5 10k pull-up |
| U12 PCA9546A | SCL pin 14, SDA pin 15, VDD pin 16. A0 = 3V3, A1 = A2 = GND → **0x71** (clear of the PCA9685 All Call 0x70). /RESET pulled up by R45 10k |
| Pull-ups | Main bus R3 (SDA) and R4 (SCL), 4.7k to 3V3. OLED channels R41–R44, 4.7k |
| J12 GY-521 | VCC, GND, SCL, SDA, XDA, XCL, AD0 (= GND → **0x68**), INT. Matches the module |
| J23 VL53L0X | VIN, GND, SCL, SDA, GPIO1, XSHUT (XL9535 P11). Matches the module. **0x29** |
| J10/J11 OLEDs | SDA, SCL, VCC, GND from pin 1. Right for modules marked **GND-VCC-SCL-SDA**, standing upside down (firmware `rotation: 180`) |
| Address clashes | None |
| Decoupling | A 100 nF within 5 mm of each VDD pin: U7 C18 (3.2 mm), U8 C19 (3.7 mm), U9 C17 (4.7 mm), U12 C25 (2.9 mm) |
| ERC | Clean (only the planned JP1 exclusion) |
| DRC with schematic parity | 0 unconnected pads, no shorts, no parity errors (29 December 2026) |
| Firmware | The camera has its own bus (`cam_i2c`, IO26/IO27), separate from `bus_main` |

## 2. Likely causes on the built board

1. **Solder bridge on a TSSOP chip (most likely).** On all four chips SDA sits next to the supply pin and SCL
   next to a ground pin, 0.65 mm apart. One bridge stops the whole bus:

   | Chip | SDA next to VDD | SCL next to GND |
   |---|---|---|
   | U7 ADS7830 | pins 15 and 16 | pins 14 and 13 (A1) |
   | U8 PCA9685 | pins 27 and 28 | pins 26 and 25 (EXTCLK) |
   | U9 XL9535 | pins 23 and 24 | pins 22 and 21 (A0) |
   | U12 PCA9546A | pins 15 and 16 | pins 14 and 13 (A2) |

2. **A plug-in module reversed, or with another pin order.** A module with no power, or power the wrong way,
   pulls SDA and SCL down through its protection diodes.
   - The GY-521 (J12) and VL53L0X (J23) sit in single-row sockets and can go in backwards.
   - Some 0.96" OLEDs are marked VCC-GND-SCL-SDA. In J10/J11 they get reverse power. They sit behind the
     PCA9546A, so the bus can work for a moment and fail when the firmware opens their channel.
3. **A microSD card in the ESP32-CAM.** IO14 and IO15 are also wired to the card slot. Keep it empty.
4. **A bad contact between the ESP32-CAM and its sockets,** or a dry joint on the IO14/IO15 socket pins.
5. **R3 or R4 missing or badly soldered.**

## 3. Getting debug information

### Without a cable: the web page

Open http://neo-robot.local, group 🧰 Test, line **Missing parts**:

- every chip listed: the whole bus is down (section 2)
- only some listed: the bus works; look at those chips (soldering, address pins)
- a line that starts with "I2C bus": the firmware tested the two wires itself (when no chip answers) and names the
  fault:

  | Message | Look at |
  |---|---|
  | SDA / SCL stuck at 0 V | SCL bridged to its ground neighbour, or a module or chip holding the line |
  | no pull-up on SDA / SCL | R3 / R4 |
  | SDA stuck at 3.3 V | SDA bridged to the supply pin next to it (section 2 table). A voltmeter shows a normal 3.3 V |
  | SDA and SCL are joined | a bridge between the SDA and SCL pins of one chip |
  | bus blocked | the wires look free but the transfers hang: section 4 |

### How the firmware checks a chip

It calls the chip's address on SDA, clocked by SCL. A chip that is there, powered and working pulls SDA low for one
clock pulse (ACK). No ACK: the chip is listed as missing. So "missing" only means "no answer": the chip can be
unsoldered, without power or dead, or something else blocks the bus.

One of the five main chips is called again about every 0.6 s (every 10 s when the bus is blocked), so they come back
without a restart. The OLEDs are only looked for at the start.

| Quick test | Part | Address |
|---|---|---|
| Buttons | U9 XL9535 | 0x20 |
| Motors | U8 PCA9685 | 0x40 |
| Battery | U7 ADS7830, and a voltage between 3 and 5 V | 0x48 |
| Gyro | GY-521 | 0x68 |
| Distance | VL53L0X, or an HC-SR04P | 0x29 |
| Eyes | U12 PCA9546A only, not the OLEDs behind it | 0x71 |

The page's live log shows only new messages. The bus scan runs at boot, so it does not appear there.

### Without a cable: full log over Wi-Fi

```bash
cd firmware && ./launch.sh robot logs
```

Answer **yes** to "Over Wi-Fi?". When the log connects, ESPHome prints its setup report again, including the
boot scan (`Results from bus scanning`) and any `SDA is held LOW` / `SCL is held LOW` recovery warnings. If
`neo-robot.local` does not resolve, give the address:

```bash
cd firmware && ROBOT_IP=192.168.1.42 ./launch.sh robot logs
```

What to look for:

| Line in the log | Meaning |
|---|---|
| `ESPHome version ... compiled on ...` | Date of the firmware that really runs |
| `Recovery: failed, SCL is held low on the bus` (under SDA GPIO14) | SCL is stuck at 0 V: section 4, *SCL held low* |
| `Found no devices` | No chip answered |
| `I2C software timeout`, again and again | The bus is blocked |
| `OTA rollback detected! Rolled back from partition ...` | An update was installed, but the robot reset before it was confirmed (about 60 s), so the old firmware runs. Send it again and leave the power on for 2 minutes. If it rolls back again, the new firmware crashes |

The second `I2C Bus` in the log (GPIO26 / GPIO27) is the camera's own bus. It is not concerned.

### With the cable in J4

Same command, answer **no** to "Over Wi-Fi?", then pick the serial port.

### Power while testing

With the push button SW2, the board stays on only when the firmware turns on the power hold through the XL9535
(P07), over I²C. With a dead bus it switches off as soon as the button is released. Use the slide switch SW3
while testing.

## 4. Finding the fault, step by step

### SCL held low (the fault found on 30 December 2026)

A missing R4 does not explain it: the ESP32's own weak pull-up would still hold SCL high. Something pulls it down.

1. Power off (USB and battery). Unplug the ESP32-CAM, both OLEDs, the GY-521, the VL53L0X and any microSD card.
2. **Board alone:** measure J12 pin 3 (SCL) to pin 2 (GND).
   - 0 Ω to a few hundred Ω: the fault is on the board. Look for a bridge between SCL and its ground neighbour
     (section 2 table: U7 14–13, U8 26–25, U9 22–21, U12 14–13). No bridge: one of these chips is damaged. Start
     with U12.
   - Several kΩ or more: no short on the board. Go on.
3. **ESP32-CAM alone:** measure IO15 to GND. About 0 Ω: the ESP32-CAM is damaged or has a short.
4. **Each module alone:** measure SCL to GND the same way.
5. All good: put only the ESP32-CAM back, power on and read the log. Then add the modules one at a time, with the
   power off each time.

The steps below are the general method, for any fault.

### Step 1: unplug the modules

1. Power off.
2. Unplug both OLEDs, the GY-521 and the VL53L0X. Take out any microSD card.
3. Power on and read **Missing parts** again.

If XL9535, PCA9685, ADS7830 and PCA9546A are no longer listed, one of the modules was pulling the bus down.
Plug them back one at a time, restarting after each one. If all chips are still missing, go on.

### Step 2: SDA and SCL voltages, power on

Measure against GND, at the ESP32-CAM socket (IO14 = SDA, IO15 = SCL) or at J12 (pin 3 SCL, pin 4 SDA).

| Reading | Meaning |
|---|---|
| A line at **0 V** | Held down: SCL bridged to its ground neighbour (section 2 table), or a damaged chip |
| A line **between 0.5 and 2.5 V** | A fight on the line: a part powered the wrong way, or a short through a chip |
| Both at **3.3 V** | Free, **or** bridged to the 3.3 V supply (same reading): do step 3 and step 4 |

### Step 3: resistance checks, power off

| Check | Normal | Fault |
|---|---|---|
| SDA to +3V3 | about 4.7 kΩ (R3) | about 0 Ω: SDA bridged to the VDD pin next to it |
| SCL to +3V3 | about 4.7 kΩ (R4) | open: R4 missing or badly soldered |
| SCL to GND | high | about 0 Ω: SCL bridged to the ground pin next to it |
| SDA to SCL | about 9.4 kΩ (R3 + R4 through 3V3) | about 0 Ω: SDA and SCL bridged together |

### Step 4: ESP32-CAM contacts

From the IO14 pin on the module itself (not the socket) to U9 pin 23, and from IO15 to U9 pin 22: both should
read about 0 Ω. Otherwise the socket contact or its solder joint is bad.

### Step 5: look

With a magnifier, check the pin pairs in the section 2 table on U7, U8, U9 and U12.

## 5. Expected bus scan

With every chip fitted and the modules in:

| Address | Part |
|---|---|
| 0x20 | U9 XL9535 |
| 0x29 | VL53L0X (J23) |
| 0x40 | U8 PCA9685 |
| 0x48 | U7 ADS7830 |
| 0x68 | GY-521 (J12) |
| 0x70 | U8 PCA9685 All Call (normal, until the firmware turns it off) |
| 0x71 | U12 PCA9546A |

The two OLEDs (0x3C) sit behind the PCA9546A and appear only when a channel is open.

## 6. Log

| Date | Result |
|---|---|
| 29 December 2026 | Design review: no error found (section 1). Web page: **Missing parts** lists all chips. Next: step 1 |
| 30 December 2026 | Reported by the user: the OLEDs worked for some time, then stopped. They stay off after a 10 s power cut. So the bus has worked: a fault present since assembly is less likely than a part or contact that failed |
| 30 December 2026 | Quick test: FAIL 4/10 (Buttons, Motors, Battery, Gyro, Distance, Eyes), every part on the bus |
| 30 December 2026 | Boot log: `SCL is held low on the bus`, `Found no devices`, then `I2C software timeout` about every 0.6 s. The firmware running was the one of 29 December, after an OTA rollback. Next: J12 pin 3 to pin 2, power off, everything unplugged |
