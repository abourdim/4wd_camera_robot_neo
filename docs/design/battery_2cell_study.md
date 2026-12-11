# Study: two cells in a holder, no charging on the board

Question (7 December 2026): power the robot from **two cells in a holder**, charged **outside** the robot in
a separate charger, so the board needs no charger. Nothing here is decided. See also
[enhancements.md](enhancements.md) and [todo.md](../todo.md).

"LiPo" here means two **18650 Li-ion cells**: they are the cells that fit a holder and come out for charging.
LiPo *pouches* do not fit a holder; for those see section 6.

## 1. Today (v1)

- One 18650 cell (1S, 3.0–4.2 V) in the MPD BH-18650-PC holder (LCSC C5339083, $4.95, out of stock).
- Charged on the board: USB-C → TP4056 (1 A) with red/green LEDs, load sharing so the robot runs from USB
  while charging, DW01A + 2 × AO3400A protection, reverse-battery P-FET, soft power.
- System rail = battery voltage. It feeds the 4 × L9110S and the **3 V** N20 motors directly, the LED rings,
  the NeoPixels, and the 3.3 V regulator U6 for the ESP32-CAM and the logic (an AP2112K-3.3 LDO since
  11 December 2026; it was a TPS63001 buck-boost when this study was written).

## 2. What goes away when charging is off the board

| Part (refs from the v1 BOM, check on this board) | Saving |
|---|---|
| TP4056 charger (U3) and its program resistor (R18, 1.2 kΩ) | $0.18 + Extended fee |
| Charge LEDs CHG / FULL (D5, D6) and their resistors | ≈ $0.05 |
| Charge-only USB-C socket (J2) and its Schottky | $0.20 + Extended fee |
| Load-sharing P-FET and its parts | ≈ $0.10 |
| **Total** | **≈ $0.5 per board + 2 Extended fees ($6.14 per JLCPCB order)**, fewer joints |

**Keep:** the data USB-C (J3) with the CH340C for programming. Through its Schottky it can still power the
robot from USB for programming and tests, without cells (motors off). Keep reverse-battery protection and
soft power.

For the buyer: a 2-bay 18650 charger costs about $3–5 *(estimate)* and charges each cell on its own, which
also keeps the two cells balanced.

## 3. The two ways to connect two cells

| | **2P: parallel** (3.0–4.2 V, double capacity) | **2S: series** (6.0–8.4 V, 7.4 V nominal) |
|---|---|---|
| Board changes | **Small**: same 1S power design, only the holder and charger parts change | **Large**: new 5 V rail, new 3.3 V input, motor voltage, battery divider, protection |
| Motors | 3 V N20 as today | 3 V N20 would be overdriven (8.4 V). Use **6 V N20** (same size and price) |
| 3.3 V supply | U6 LDO stays | AP2112K max 6 V in: **not usable on 8.4 V**. Needs a buck converter (2S → 5 V, ≈ 3 A), then the LDO from 5 V |
| NeoPixels, LED rings | as today | **Must not see 8.4 V** (NeoPixels max ≈ 5.5 V). Feed them from the new 5 V rail |
| L9110S drivers | as today | fine (rated up to 12 V) |
| Protection | DW01A works (1S). **A cell put in backwards is short-circuited by the other cell**: needs a fuse (PTC) per cell or a keyed holder | DW01A is 1S only: use protected cells + firmware cut-off at 6.4 V + a PTC fuse, or a 2S protection IC. A cell put in backwards only gives ≈ 0 V (no short): safer |
| Battery reading | divider as today | divider to change (8.4 V full scale) |
| Run time | **2 ×** today | ≈ 2 × today (same energy), lower current |
| Motor power | as today | more speed and torque headroom |
| Cells | must be at the same voltage when inserted (charge them together) | must be charged separately and matched (a 2-bay charger does it) |

## 4. Holders on LCSC (checked live, 7 December 2026)

| Part | LCSC | 1 pc | Stock | Note |
|---|---|---|---|---|
| MYOUNG BH-18650-A1AJ006, **1 cell**, through-hole | C5290175 | $0.67 | 1,608 | Two of them = free choice of 2P or 2S in the copper, **$1.34 instead of today's $4.95** |
| MYOUNG BH-18650-A1BJ021, **2 cells**, through-hole, post mount | C20606804 | $1.56 | 806 | **Check the datasheet:** 2-cell holders are often linked in series inside |
| MYOUNG BH-18650-B1BA007, **2 cells**, SMT, gold | C6937126 | $2.14 | 1,565 | Same check |
| MPD BH-18650-PC, 1 cell (today) | C5339083 | $4.95 | 0 | Out of stock |

Even if the robot stays at one cell, the C5290175 is a cheaper, in-stock replacement for the MPD holder
*(footprint to check)*.

**Space:** a 2-cell pack is about 77 × 41 mm, against 77 × 21 mm today, under the board between the motors.
Ground clearance (≈ 9 mm today), the motor brackets and the caster (CST2 at the front) must be checked
before choosing.

## 5. Recommendation

1. **2P with two single holders (C5290175)** if the goal is *cheap and simple*: almost no redesign, double run
   time, the 3 V motors and the whole power design stay. Add one PTC fuse per cell against a reversed cell,
   and tell buyers to charge both cells together.
2. **2S** only if the robot needs more motor power or a 5 V rail for other add-ons: it is a power-stage
   redesign (5 V buck, 6 V motors, NeoPixel/ring supply, divider, protection).

In both cases the charger, its USB-C socket, LEDs and load-sharing parts leave the board.

**To decide:** 2P or 2S · one 2-cell holder or two single holders · keep USB power for programming (yes,
recommended) · fuse type.

## 6. If the cells are LiPo pouches

Pouches cannot sit in a holder. A 2S pouch pack (7.4 V) plugs in with a JST connector and is charged outside
with a **balance charger** through its balance lead; on the board it is the same as **2S** above. A 1S pouch
on the existing JST-PH footprint (J1) is the same as today's 1S. Pouches must be strapped down and protected
from screw heads.
