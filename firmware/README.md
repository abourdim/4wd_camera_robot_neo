# Firmware of the 4WD camera robot NEO

ESPHome firmware for the ESP32-CAM on the NEO board, ported from the
[2WD robot](https://github.com/abourdim/2wd_camera_robot_leds) and extended. Drive it from a phone, watch its
camera, start a demo with a button. It also runs while the board is only partly soldered: a missing chip only
switches off its own functions, and the web page lists what is missing.

**Status:** compiles for the ESP32 and passes its simulation. Not yet tried on a real robot.

## Start

```bash
./launch.sh robot        # first time: Wi-Fi, compile, flash over USB (J4)
./launch.sh robot open   # the web page
./launch.sh robot ota    # later updates over Wi-Fi
./launch.sh tests        # check the board part by part
```

`./launch.sh` alone shows the menu. The page is also at `http://neo-robot.local`. Without your Wi-Fi, the robot
opens its own network, `neo-robot fallback`.

## First: set up the wheels

Which way a wheel turns depends on how its two wires are soldered. Lift the robot, open the group **Wheel setup**
and press *Try front left*. The wheel must turn **forward**. If not, switch on *Front left reversed*. Do this for
all four: "drive straight", the turns and the demos rely on it.

## On the robot

| | Short press | Long press |
|---|---|---|
| **USER1** (SW4) | Stops whatever runs. If nothing runs: next demo, it starts 2 s after the last press | |
| **USER2** (SW5) | Horn | 1 s: next light show. 3 s: quick test |
| **Power button** (SW2) | | 2 s: off |

Both power options work, and the firmware finds out which one is fitted: with **SW2**, keep it pressed until the
four notes. With the slide switch **SW3**, the firmware never touches the power hold.

## Demos

| Demo | What it does | Needs |
|---|---|---|
| Explorer 🤖 | Drives around, slows down near things, turns away from the side that was hit | bumpers or distance sensor |
| Moth 🦋 | Looks for the brightest light | light sensor or camera |
| Guard dog 🚨 | Watches for motion, then siren, police lights and a lunge | camera |
| Follow 👋 | Turns towards what moves | camera |
| Keep distance 📏 | Stays in front of your hand | distance sensor |
| Turtle 🐢 | Drives a program: `REPEAT 4 [F30 R90]` | gyro for exact turns |
| Sumo 🥊 | Looks for the other robot and pushes, for one minute | bumpers or distance sensor |
| Simon 🎵 | Memory game: the rings play, repeat it on the bumpers | bumpers, NeoPixels |
| Theremin 🎶 | Your hand plays notes | distance sensor |
| Dance 💃 | Wheels, lights and servos to a tune | |
| Max power ⚡ | Battery test with everything on. Lift the robot | |
| Line follower 🛣️ | Follows tape on the floor. Tape across the track = finish line, lap times | camera |
| Colour cards 🎨 | Paper cards on the floor are orders: green dash, red stop, blue left, yellow right | camera |
| Maze 🧩 | Right hand on the wall | bumpers or distance sensor |
| Colour hunt 🎯 | Finds the *Hunt colour* and drives to it | camera |
| Card coder 🃏 | Show colour cards one by one, press USER2: they run as a Turtle program | camera |
| Jedi 🖐️ | Wave a hand: it turns, or backs away | camera |

Also: photo booth, peekaboo, eyes that follow motion, Morse key and sender, clock on the two screens.

## The web page

One tab per group, in English, French or Arabic (🌐 at the top). At the bottom, four buttons:

- **🎮 Drive pad**: camera, joystick, phone tilt, keyboard.
- **🔬 Apps**: the learning apps, see below.
- **📷 Studio**: photos, videos, stop-motion, time-lapse, fun filters, a colour picker that lights the robot, and
  the camera settings (size, brightness, effect...). The video has one viewer place: close the Drive pad first.
- **❓ Help**: one sentence for every option. The small **?** beside an option shows the same.

Three tabs have a panel of their own: **🚗 Drive** (arrows, record and replay, live map, dance DJ), **🐢 Turtle**
(blocks, draw a path, write your name, light painting, film each step, open and save) and **🎮 Demos** (a card each).

The page is `web_page.js`, made by `make_web_js.py` from ESPHome's own page and our scripts. `launch.sh` makes it
before each compile. If you compile without `launch.sh`, run `make_web_js.py` first after changing a script.

## Apps 🔬

The **🔬 Apps** button (above the Drive pad) opens 35 apps for learning, in French, English or Arabic. The page is
also at `http://neo-robot.local/neo/`. Each app says what it does and what it teaches, shows its values live, and
most can download their measurements as a CSV file for a spreadsheet. The big **STOP** button stops the app and the
wheels, and a running demo too. The demos above stay as they are.

| | Apps |
|---|---|
| **Control** | 1 Video driving · 2 Telemetry dashboard (every sensor live) · 3 Status screens · 4 Car lights · 5 Emergency stop (measures the reaction time) |
| **Measuring lab** | 6 Distance sensor test (against a ruler, on different materials) · 7 Light logger · 8 Inclinometer · 9 Wi-Fi signal map · 10 Motor test bench · 11 Speed test · 12 Battery endurance |
| **Autonomy** | 13 Obstacle avoidance · 14 Parking assistant · 15 Straight line (with and without the gyro) · 16 Precise turns · 17 Radar scan · 18 Follow a target · 19 Line follower (camera) · 20 Colour-card commands (camera) |
| **Security** | 21 Intrusion guard (photo + siren) · 22 Lift and fall alarm · 23 Collision log · 24 Timelapse |
| **Programming** | 25 Record and replay · 26 Waypoint mission (`forward 50`, `turn 90`, `wait 2`… in French or English) |
| **Lab games** | 27 Chameleon · 28 Wi-Fi hunt · 29 Binary clock · 30 Binary quiz · 31 Game of Life · 32 QR code · 33 Robot pet · 34 Colour Simon (with cards) · 35 Wi-Fi treasure (hide and seek between robots) |

- An app keeps the safety rules of the robot (falls, low battery, wheels in the air) but not the obstacle brake:
  avoidance, parking and following do their own. Apps that drive towards a wall stop at their set distance.
- A fall or a low battery stops the wheels but keeps the app open, with its measurements. Apps made to be carried or
  tipped (inclinometer, Wi-Fi map, lift alarm, dashboard, light logger...) do not count a tilt as a fall.
- An app stops the wheels when the Apps page is silent for 3 s (phone locked, out of range, page closed). Only the
  battery endurance test goes on without a phone.
- The robot does not switch off for "no use" while the Apps page is open.
- Battery endurance keeps its last result (minutes, volts) after a power-off. The full table is lost: download the
  CSV before the robot switches off.
- Precise turns, radar, avoidance, and missions with a turn need the gyro (GY-521) and refuse to start without it.
- Photos (timelapse, guard) stay in the robot's memory, 20 at most, and are lost when it switches off: the microSD
  pins are used by the board.
- Settings that the apps change (wheel directions, *Wheels start turning at*, headlights) are the robot's own
  settings, so they are kept.
- Closing the Apps page, driving with the Drive pad, or starting a demo ends the running app.

**Not yet tried on a real robot.** To check on the first one, in `neo_apps.h`:
- which way the GY-521 points (`IMU_FLIP`): in the Inclinometer, the nose up must give a positive angle, the left
  side up a positive roll. If both are reversed, set it to -1. "Up" is measured by itself at the start;
- that the XL9535 interrupt reaches IO13: without it, the Emergency stop app shows `--` for the reaction time
  (the stop itself still works);
- the line follower, colour cards, colour hunt and card games: the thresholds depend on the floor and the light.

To try the page without a robot: copy the HTML between the two `NEOHTML` markers of `neo_apps_page.h` into a file
and open it in a browser with `?demo` at the end of the address. It then answers with made-up values.

## Safety

- Motors are off at start, and stop when no command arrives for 1 s or the connection drops.
- The robot brakes for obstacles (12 cm). A pressed bumper blocks that direction only, so you can drive away.
- It stops when it falls over, and at 3.4 V. At 3.25 V, or after 10 minutes without use, it switches off
  (with the slide switch it can only sleep: turn the switch off and on to wake it).
- The motors are 3 V types: their average voltage is limited, so the speed is the same with a full and a half
  empty battery.
- All NeoPixels together stay under 450 mA (`led_max_ma` in the YAML).
- As on the 2WD robot, there is no password on the web page, on updates or on the fallback network: anyone on
  the same network can drive the robot and see its camera.

## New compared with the 2WD robot

The web page, the Studio, the Turtle, Drive and Demos panels, six demos and the lab games come from the ESP32-CAM
plugin v5 (`024_esp32_cam_plugin_v5`). Not ported from it: the start-up demo, the guard dog's bark and photo, the
night light, and the command-line tools for a class (`robot.py`).

Four motors on the PCA9685, brakes for obstacles, bumpers by side, gyro (drives straight, exact turns, notices falls
and shakes), battery percentage, soft power, two-screen eyes, automatic car lights (head, tail, brake, reverse, turn
signals), 12 light modes, four servos, five new demos (Keep distance, Simon, Theremin, Dance as a demo, and choosing
with a button), keyboard driving, and a web page that needs no internet.

## Servos

They need 50 Hz PWM, and all 16 PCA9685 channels share one frequency. *Servos on* therefore also slows the motor PWM
from 1.5 kHz to 50 Hz, and the motors run a little rougher. Leave it off without servos.

## If something is wrong

| | |
|---|---|
| **Missing parts** starts with "I2C bus:" | A wire of the bus is stuck, joined or without pull-up: [../docs/troubleshooting/i2c_bus.md](../docs/troubleshooting/i2c_bus.md) |
| Eyes upside down, or left and right swapped | Switches in **Eyes and screens** |
| Wheels only hum at low speed | Raise *Wheels start turning at* |
| Drifts to one side with "Drive straight" on | A wheel is reversed: do the wheel setup again |
| OLED plugged in while running | Restart: the screens are only looked for at the start |
| No camera | *Camera: try again*, then check the ribbon cable |
| Restarts when the motors start | Weak battery or USB port: use a charged battery |

## Files

| File | |
|---|---|
| `4wd_camera_robot_neo.yaml` | Pins, web page, settings |
| `neo_board.h` | Motors, servos, buttons, power, battery, gyro, HC-SR04P |
| `neo_robot.h` | Driving, safety, demos |
| `neo_lights.h`, `neo_eyes.h`, `neo_ui.h` | NeoPixels, eyes, screens |
| `neo_vision.h`, `neo_games.h` | Camera picture; Turtle, Morse, Simon |
| `neo_apps.h`, `neo_apps_page.h` | The 35 apps and their page |
| `page.js`, `help.js`, `drive.js`, `studio.js` | The web page: tabs, languages and panels; help; Drive pad and Apps button; Studio |
| `make_web_js.py`, `web_page.js` | Joins them with ESPHome's page; the result (do not edit) |
| `launch.sh` | Everything from the command line |
| `*_test.*` | The board tests |

LED numbers follow the PCB file. `docs/design/ring_channels.csv` and `kicad/README.md` still have older ones.
