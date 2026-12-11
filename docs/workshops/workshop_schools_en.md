# School workshop: build the 4WD camera robot (EN)

A workshop in 2 half-days. Students solder, assemble, test and program the robot's behaviour. English
version of [atelier_ecoles_fr.md](atelier_ecoles_fr.md).

## 1. Setup (defaults, to adjust)

| | |
|---|---|
| Audience | Ages 11 to 16 (technology class, computer science, robotics club, fablab) |
| Group | 15 students in **5 teams of 3**, so **5 robots**, matching the LCSC cart for 5 robots ([lcsc_cart_5_robots.html](../ordering/lcsc_cart_5_robots.html)) |
| Staff | 1 facilitator + 1 adult (teacher), so at least **1 adult per 8 students at the soldering stations** |
| Length | 2 half-days of 3 h 30 (or 4 sessions of 1 h 45) |
| Prerequisites | None; the first solder joints are made on a practice board |
| Learning goals | Soldering, reading a board, understanding sensors and actuators, changing a behaviour |

## 2. Done before the workshop (by the facilitator)

The surface-mount parts (0805, SOT-23, SOIC, TSSOP, USB-C) are **too small for a first soldering
session**.
- Order the boards **with the SMD parts already fitted** (JLCPCB assembly), or fit them yourself
  beforehand.
- **Flash the firmware** on the 5 ESP32-CAMs and test it on a complete board.
  ⚠️ The firmware is not in the repository yet ([todo.md](../todo.md)); the workshop depends on it.
- Laser-cut the 5 chassis ([chassis/](../../chassis)).
- Prepare and check the **team bags** (list in § 4).
- Charge the **protected** 18650 batteries and keep them in a separate box.
- Print the student sheets with the **WORKSHOP DIY logo at the top** and the **GitHub QR code at the
  bottom**.
- Give each station a practice board (perfboard + 10 resistors).

## 3. What students solder (through-hole only)

| Part | Qty | References | Difficulty |
|---|---|---|---|
| Bumper switches | 4 | SW6–SW9 | ★ |
| Buzzer | 1 | BZ1 | ★ mind the polarity |
| Light sensor | 1 | R78 | ★ |
| Male headers for servos and PWM | 5 | J5, J19–J22 | ★ |
| Female sockets for OLED, IMU, sensor, ESP32-CAM | 6 to 8 | J10/J11 (or J13/J14), J12, J23 (or J24), U1 sockets | ★★ keep them flat: solder one pin first |
| Battery screw terminal | 1 | J3 | ★★ |
| 18650 holder | 1 | BT1 | ★★ big pads, heat longer |
| Bulk capacitors | 2 | C13/C14 (or C15/C16) | ★★ **polarity matters** |
| Motor wires | 4 × 2 | J6, J8, J15, J17 | ★★ tin the wires first |

## 4. Team bag

- 1 board (SMD parts fitted) with the logo and QR code
- 1 laser-cut chassis + screws, 4 N20 motors + brackets, 4 wheels (43 mm)
- 1 ESP32-CAM, already flashed, + its USB programmer
- 2 × 0.96" OLED displays, 1 GY-521 module (IMU), 1 VL53L0X **or** HC-SR04P module (+ its riser)
- The through-hole parts from § 3
- 1 protected 18650 battery (**handed over by the adult at step 7**)

Per station: temperature-controlled iron at 330 °C with a stand, sponge or brass wool, **lead-free**
solder, side cutters, flat pliers, desoldering braid, safety glasses, fume extractor, mat.

## 5. Safety (read at the start)

- The iron is **always in its stand**. It is never passed from hand to hand.
- **Glasses** for soldering and for cutting leads; cut toward the table, not toward your face.
- Fume extractor on, room ventilated; wash hands after soldering.
- **Lithium battery:** the adult fits it, once the board has been checked. Never put metal across its
  terminals. A battery that gets hot or swells goes into the sand bucket.
- Long hair tied back, no drinks on the soldering tables.

## 6. Half-day 1, "Solder and build" (3 h 30)

| Time | Step | What students do | Check |
|---|---|---|---|
| 20 min | **1. Welcome** | Promo video, tour of a finished robot, safety rules, team roles (solderer, checker, builder; they rotate) | Everyone can name 2 rules |
| 15 min | **2. Read the board** | Find the blocks: brain, motors, power, sensors. Game: "find D12, BT1, J12" | Each team has found 5 references |
| 30 min | **3. Learn to solder** | 10 joints on the practice board; a good joint is shiny and cone-shaped | Facilitator approves 3 joints per student |
| 75 min | **4. Solder the board** | In order: buzzer, light sensor, switches, headers, sockets, terminal, battery holder, capacitors | The checker confirms the **polarity** of the buzzer and capacitors |
| 15 min | Break | | |
| 45 min | **5. Build the chassis** | Motors in their brackets, solder the wires, mount the board, fit the wheels | The wheels turn freely |
| 10 min | **6. Tidy up** | Irons unplugged, waste sorted | |

## 7. Half-day 2, "Bring the robot to life" (3 h 30)

| Time | Step | What students do | Check |
|---|---|---|---|
| 20 min | **7. First power-on** | Visual check, then the adult fits the battery; plug in the ESP32-CAM, the eyes, the IMU, the sensor | The eyes light up; USB-C charging: red LED then green |
| 30 min | **8. Tests** | Robot web page: each motor, each LED ring, the buzzer, the bumpers | Test sheet ticked |
| 40 min | **9. Explore the sensors** | **IMU:** tilt the robot and watch the angles; straight line with and without correction. **Laser:** measure a hand, a wall, a cushion; compare with a ruler | Measurement table filled in |
| 15 min | Break | | |
| 50 min | **10. Challenges** | ① 3 m straight line along a tape ② Park 10 cm from a wall ③ Slalom ④ Eye expression of your choice | Points per challenge |
| 25 min | **11. Program a behaviour** | Change a setting (speed, stopping distance, LED colour) or a block, depending on level | The change shows on the robot |
| 20 min | **12. Show and review** | Each team demos its robot in 2 min; feedback form; scan the QR code to find the project at home | Form filled in |

## 8. Going further, by level

| Level | Activity |
|---|---|
| Ages 11–13 | Change eye expressions and colours, play a tune on the buzzer |
| Ages 13–15 | Tune the stopping distance, robot that runs from light (light sensor), alarm when lifted (IMU) |
| Ages 15+ | Read the code, tune the IMU heading correction (proportional), add a servo to tilt the camera |

## 9. Handouts to print (logo at the top, QR code at the bottom)

1. **Safety sheet** (1 page, posted at each station)
2. **Board map** with the parts to solder coloured by step (render `kicad/render_top.png`)
3. **Step-by-step build sheet** with photos
4. **Test sheet:** motors, LEDs, buzzer, bumpers, IMU, sensor, charging
5. **Challenge sheet** with scoring
6. **"I built my robot" certificate**, with the logo and QR code
7. **End-of-workshop feedback form**

## 10. After the workshop

- The robots stay at the school (robotics club) or go home with the students if the school bought the
  kits.
- The QR code on the board and on the sheets leads to the GitHub repository: code, design files,
  updates.
- Photos and videos of the workshop, with written parental consent, for the project page and the
  [schools promo video](../videos/video_promo_en.md#5-the-three-15-s-versions).

## 11. To decide

- Exact age and number of students.
- Boards with SMD parts assembled by JLCPCB (recommended) or by the facilitator.
- Block programming (simpler) or Arduino code; the firmware and its settings are still to be written.
- Robots stay at the school or go home with the students (this changes the budget).
