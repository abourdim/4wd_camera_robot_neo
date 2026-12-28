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

Also: photo booth, peekaboo, eyes that follow motion, Morse key and sender, clock on the two screens.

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
| `drive.js` | The 🎮 Drive pad |
| `launch.sh` | Everything from the command line |
| `*_test.*` | The board tests |

LED numbers follow the PCB file. `docs/design/ring_channels.csv` and `kicad/README.md` still have older ones.
