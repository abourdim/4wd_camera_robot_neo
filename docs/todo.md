# To do: make the design ready to sell

What the 4WD camera robot design still needs before it is attractive to buyers of the design files
(digital download on Etsy, Gumroad or similar). Started 7 December 2026, for the `route-v1` board
(placement rework, VL53L0X, re-routed). Details and reasons for the ideas: [enhancements.md](design/enhancements.md).

☐ = open · ◐ = started · ☑ = done

## 1. Must have

Without these, few people will buy.

| | Item | Why | Notes |
|---|---|---|---|
| ☐ | **Build and test a real robot** | Buyers pay for a design that is proven to work. No board has been built yet. | Order 5 boards, build at least one, run the acceptance tests in section 15 of the [spec](design/4wd_camera_robot_spec.html). Fix what is wrong, then call it v1.0. |
| ☐ | **Photos and a short video** | Today there are only KiCad renders. | 30–60 s clip: driving, OLED eyes, LED rings, camera stream. |
| ☐ | **Firmware** | An ESP32-CAM board without code is just a board. There is no code in the repo. | Motors, OLED eyes, LED rings, buzzer, VL53L0X, IMU, bumpers, buttons, battery level, camera stream on a web page with on-screen drive controls. |
| ☐ | **Mounting holes** | The board has one M3 hole (H1, centre) plus the caster standoffs. Buyers need more holes to fix it to a chassis or lid; the laser-cut chassis in `chassis/` has its own hole pattern to match. | Open item in [kicad/README.md](../kicad/README.md#open-items). |
| ☐ | **BOM for v1** | The schematic PDF was regenerated on 10 December 2026. `kicad/outputs/4wd_camera_robot_neo_bom.csv` still misses J24 and C13–C16 (`kicad/production/bom.csv` is current); some LCSC numbers are still marked `check`. | |
| ◐ | **Order guide and cost** | Buyers need Gerbers, BOM and positions ready to upload, and the cost per robot. | Production files are in `kicad/production/`; [order_and_cost.html](ordering/order_and_cost.html) has the JLCPCB steps and live prices (10 December 2026: about $95 per robot for 5, $68 for 100, before VAT). Still to do: check the PCB and shipping estimates in the JLCPCB quote tool, and a buyer-facing version. |
| ☐ | **IMU orientation decided** | Footprint has the module standing; the spec had it flat. | |
| ☐ | **Second source for BT1** | The 18650 holder (MPD BH-18650-PC, LCSC C5339083) is out of stock at LCSC. | Give buyers a link where they can buy it. |
| ☐ | **License file** | The repo has none; buyers need to know what they may do. | For example: personal use only, no reselling boards or files. A commercial license can be sold separately. |
| ☐ | **Check third-party content** | Everything in the zip must be yours to sell. | KiCad library parts are fine in designs; check any footprint, 3D model or code taken from elsewhere. |
| ☐ | **Clean buyer package** | The repo is a workshop, not a product. | Ship: KiCad project + parts library, Gerber zip, BOM/positions, schematic PDF, firmware, guides, a "start here" README. Leave out: generator scripts, session export, conversation explainer, DRC/ERC reports, `archive/`. |

## 2. Should have

What makes it worth paying for instead of a free robot.

| | Item | Notes |
|---|---|---|
| ☐ | **Step-by-step ordering guide** | Screenshots of the JLCPCB order and the cost per robot. |
| ☐ | **List of parts bought separately** | ESP32-CAM, OLEDs, VL53L0X, GY-521, N20 motors, wheels, 18650 cell and holder: links and prices. |
| ☐ | **Assembly guide** | Soldering order, photo per step, first power-on checks (rail voltages before plugging in modules), flashing (hold BOOT while switching on). |
| ◐ | **Chassis or mounting** | Laser-cut chassis in progress: `chassis/chassis.lbrn2` and the outline iterations `chassis/chassis*.svg`. Still to add: a cut guide, material and thickness, and an STL/STEP option. |
| ☐ | **Troubleshooting and FAQ** | ESP32-CAM brown-outs, upload mode, expected I²C scan, battery safety and charging. |
| ☐ | **Pinout / I²C map card** | One-page PDF or image from the spec tables. |

## 3. Nice to have

| | Item | Notes |
|---|---|---|
| ☐ | **Three price tiers** | Files only · files + firmware + guides · commercial license. |
| ☐ | **Version history** | Changelog and free updates within v1.x. |
| ☐ | **Support channel** | Buyer-only email or Discord, with a stated response time. |
| ☐ | **Example projects** | Obstacle avoidance, face tracking with the camera, phone control. |
| ☐ | **Build log** | Hackaday.io or YouTube; free attention that leads to the shop page. |
| ☐ | **Better renders** | Top view, 3D view with modules fitted, exploded view, for the listing photos. |

## 4. Cheaper "Lite" version (ideas, not decided)

Rough estimates; prices not checked live. Details in [enhancements.md](design/enhancements.md).

| | Idea | Saving per robot | Effect |
|---|---|---|---|
| ☐ | **2WD + ball casters**: rear motors drive, the front motors are replaced by casters on their bracket holes; front motor drivers not fitted | about $7–8 | Turns on the spot; worse on carpet. Same board, two builds. Picture still to redraw for this board. |
| ☐ | **Cheap 18650 holder** instead of the MPD | about $4 | none |
| ☐ | **Buy modules and motors in lots** | $4–8 | none |
| ☐ | **LED rings → RGB NeoPixels** (drop 32 LEDs, 4 PCF8574, 32 resistors) | about $1.5, fewer hand-solder joints | full-colour rings |
| ☐ | **Drop the PCA9546A**: second OLED set to 0x3D | about $1 | buyer moves one resistor on the OLED |
| ☐ | **Fewer Extended part types** at JLCPCB ($3.07 each per order) | about $0.5–1 | none |
| ☐ | **Two 18650 cells, charged outside the robot** (2P or 2S): charger leaves the board | about $0.5 + 2 Extended fees; holder $3.6 cheaper | 2 × run time. See [battery_2cell_study.md](design/battery_2cell_study.md). |

## 5. Product page

| | Item |
|---|---|
| ☐ | Say clearly that it is a **digital download**, not hardware. |
| ☐ | List what is in the zip. |
| ☐ | Skill level (SMD soldering?), tools needed, KiCad version (9). |
| ☐ | Realistic cost per robot built from the files. |
| ☐ | Short license summary and refund policy for digital files. |

## 6. Done or decided

| | Item | Date |
|---|---|---|
| ☑ | Distance sensor is a **VL53L0X** (placement rework). | 7 Dec 2026 |
| ☑ | U16 part note corrected: PCA9546A I²C switch is at **0x71**, not 0x70 (schematic, board, BOM, netlist, `circuit.py`). | 7 Dec 2026 |
| ☑ | Rotary encoder **dropped**. Cheapest usable EC11 with push was ALPS EC11E09244BS (LCSC C470742, $2.23); cheap SMD ones had no push button or too little stock. | 7 Dec 2026 |
