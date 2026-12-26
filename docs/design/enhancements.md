# Enhancements: cheaper version, better features

Ideas studied on 7 December 2026 to make the robot cheaper to build and more attractive to buyers of the
design. Nothing here is decided unless marked so. The checklist of what to do is in [todo.md](../todo.md).

Prices are in US dollars without VAT. The cost figures come from the JLCPCB/LCSC cost page made for the
older `v1-one-board` branch (6 December 2026); they are close for this board but must be redone for it.
Prices marked *estimate* were not checked live.

## 1. Where the money goes today

One robot, 20 robots ordered (older v1 cost page):

| Part of the cost | Per robot |
|---|---|
| Board assembled by JLCPCB (PCB, assembly, parts, shipping) | $17.89 |
| Parts you solder by hand (LCSC) | $7.77 |
| Modules, motors, wheels, battery (AliExpress, single-unit prices) | $40.80 |
| **Total** | **about $66** |

Most of the saving is in the bought modules and motors, not on the board.

Biggest single items: 4 N20 motors + 4 wheels (about $16 with mecanum wheels, about $10 with the plain wheels used
since 11 December 2026), ESP32-CAM ($6), two OLEDs ($5), distance sensor, 18650 holder ($4.95 at LCSC, out of
stock), cell ($4). On the board: PCA9685 ($3.23), ADS7830 ($1.80), and 16 Extended part types at $3.07 each per
JLCPCB order (the 4 × PCF8574, $1.68, went with the NeoPixel rings).

## 2. 2WD with ball casters

Replace the two front motors with ball casters ("roulettes"); the two rear motors drive.

| | 4WD today | 2WD + casters |
|---|---|---|
| Motors and wheels | 4 × N20 + 4 wheels ≈ $16 | 2 × N20 + 2 wheels + 2 casters ≈ $9 *(estimate)* |
| Motor drivers fitted | 4 × L9110S | 2 × L9110S (front drivers U14, U15 not fitted) |
| Saving per robot | | **about $7–8** |

**For:** turns on the spot cleanly (4WD skids sideways in a turn), uses less current, easier to drive straight
with the gyro.
**Against:** ball casters get stuck on carpet and door thresholds; "4WD" no longer fits; the battery must sit
close to the driven wheels to keep grip.

**How (chosen 7 December 2026):** one big W420 ball caster on the board, footprint
`BallCaster_W420_M3_40mm_Standoff6.5` from the v5 design (2 × M3 holes 40 mm apart added), placed as **CST2**
at the front centre (x 132.58, y 14.91). A second footprint of the same caster, `BallCaster_W420_M3_40mm`
(with outline on the bottom silkscreen), is on the board as **CST1**, parked below the rear edge for placing. The ball must reach about **26.5 mm** below the board to match the
43 mm wheels; the caster (20 mm tall) on **6.5 mm M3 standoffs** does it *(heights from the 3D models; check
on the real robot)*. Keep metal away from the ESP32-CAM antenna (Wi-Fi).

Alternative without board holes: small casters bolted to the M2 holes of the removed front motor brackets
(18 mm apart), with an adapter plate if the caster's holes do not match.

**Advice:** one board, two builds. *Full* = 4 motors, as today. *Lite* = 2 rear motors, 2 drivers, the caster.
One design file, two price points.

## 3. Other savings that keep the good features

| Change | Saving per robot | Effect on features |
|---|---|---|
| **Cheap 18650 holder** instead of the MPD BH-18650-PC (e.g. MYOUNG C5290175, $0.67 at LCSC) | about $4 | none |
| **Two cells charged outside the robot**, no charger on the board: see [battery_2cell_study.md](battery_2cell_study.md) | about $0.5 + 2 Extended fees | 2 × run time |
| **Buy modules and motors in lots** (the $40.80 uses single-unit prices) | $4–8 *(estimate)* | none |
| ~~**LED rings → RGB NeoPixels**~~ **Done 11 December 2026** (16 more NeoPixels, 4 per ring): replaced the 32 yellow/green LEDs, 4 PCF8574 and 32 resistors | about $1.5, 4 chips and about 100 hand-solder joints fewer | **better**: full-colour rings. Limit brightness in firmware (current). |
| **Drop the PCA9546A I²C switch**: set the second OLED to 0x3D with the resistor on its back | about $1 + one Extended fee per order | none; the buyer moves one resistor |
| **Fewer Extended part types** at JLCPCB: use Basic parts where an equivalent exists | about $0.5–1 at 20 boards | none |

**Keep:** ESP32-CAM (camera and Wi-Fi are the main feature), the two OLED eyes (the robot's face), the IMU
($1.50), a low-dropout 3.3 V supply (the AP2112K-3.3 since 11 December 2026; high-dropout regulators such as the
AMS1117 give ESP32-CAM brown-outs, the most common complaint about these boards), soft power and USB-C charging.

**Possible but harder for beginners:** remove the CH340C and its USB-C port, program once with a $2
ESP32-CAM-MB adapter and update over Wi-Fi afterwards. Saves about $1–2.

### Estimated result, 20 robots

| Version | Per robot *(estimate)* |
|---|---|
| v1 today, 4WD | about $66 |
| Lite 4WD (section 3) | about $52 |
| **Lite 2WD + casters** | **about $43** |

## 4. Features that make it more attractive

| Feature | Cost | Notes |
|---|---|---|
| Phone/web control with live camera stream | firmware only | The main selling point; must work out of the box. |
| Expressive OLED eyes reacting to bumpers, distance, tilt | firmware only | Cheap, very visible in a video. |
| RGB LED rings (section 3) | saves money | Status colours, battery level, turn signals. |
| Obstacle avoidance with the distance sensor and bumpers | firmware only | |
| Face or colour tracking with the camera | firmware only | Good demo; ESP32 is slow, keep it simple. |
| Battery level on the eyes and web page | firmware only | The board already measures the cell. |
| Free expander pins for add-ons | none | XL9535 P05, P06, P10, P12, P13, P15 are free; floor sensors could come back on a small add-on board. |

## 5. Fixes for the next board revision

Found while bringing up the first assembled v1 boards. Nothing is changed on the v1 board files yet.

### IO0 pull-up (added 26 December 2026)

Add a **10 kΩ resistor from IO0 to +3V3**, next to SW1 (BOOT). It is the same 0805 10 kΩ as R5, R6, R11 and
R13, so no new part type.

- **Why:** IO0 is a strapping pin: low at reset starts the ESP32 in download mode, and the robot looks dead. On v1
  only SW1 is wired to it (the MMBT3904 auto-boot transistor was removed), so its level at reset rests on the
  ESP32's internal pull-up of about 45 kΩ. Flux residue, a damp board or a leaky switch can pull that low. The
  other strapping pins already have their own resistors: R13 on IO12, R6 on IO2, R4 on IO15.
- **Cost:** less than a cent. It draws 0.33 mA only while SW1 is pressed. IO0 also carries the camera clock
  (XCLK) inside the module; the ESP32 drives that line hard, so 10 kΩ makes no difference to it.
- **On v1 boards:** not needed while IO0 reads 3.3 V at reset. If a board prints
  `boot:0x3 (DOWNLOAD_BOOT…)` with SW1 released, solder a 10 kΩ from SW1 pin 1 to a +3V3 pad.

## 6. Studied and dropped

### Rotary encoder (menu knob)

Idea: an EC11 encoder with push button on the rear edge, push = power, turn = menu on the OLED eyes,
A/B on free XL9535 pins. Dropped on 7 December 2026: it needs board rework and rerouting for little gain.

LCSC prices checked on 7 December 2026, encoders with push button:

| Part | LCSC | 1 pc | Stock | Clicks / pulses | Verdict |
|---|---|---|---|---|---|
| SHETIME BMQ31-N1A1-2112-A | C52995053 | $0.24 | 1,258 | 12 / 12 | SMD thumb-wheel, 7.0 × 6.4 mm; datasheet shows only A, B, GND: **no push button** despite the listing |
| G-Switch GT-EVC046CA-L1 | C53454158 | $0.90 | 89 | 6 / 12 | SMD; stock too low |
| **ALPS EC11E09244BS** | C470742 | **$2.23** | 2,504 | 18 / 9 | Cheapest usable EC11 with push |
| ALPS EC11E15244G1 | C370970 | $2.42 | 1,370 | 30 / 15 | |
| ALPS EC11E18244A5 | C255515 | $2.47 | 2,254 | 36 / 18 | |

If it comes back: the EC11E09244BS, in place of the 12 × 12 power button footprint (option A, not fitted by
default), push wired as the power button.
