# Promo video: 4WD camera robot (EN)

Script, shot list and edit plan. English version of [video_promo_fr.md](video_promo_fr.md): same
footage, English voice-over and subtitles.

## 1. Brief

| | |
|---|---|
| Product | Four-wheel-drive ESP32-CAM robot, one board, open source |
| Audiences | Makers, schools and workshops, kit buyers |
| Deliverables | 1 main 60 s video + 3 short 15 s versions (one per audience) |
| Formats | 9:16 (Reels, TikTok, Shorts) and 16:9 (YouTube), 1080p, 30 fps |
| Sound | English voice-over + burned-in subtitles (many people watch muted), royalty-free music |
| Brand | WORKSHOP DIY logo + QR code to https://github.com/abourdim/4wd_camera_robot_neo |

### ⚠️ Before filming
The repository has **no firmware yet** ([todo.md](../todo.md)). The action shots (straight line with the
IMU, stopping at an obstacle, video on the phone) need working firmware. Until then, a **teaser** can
use only the 3D render scenes (scenes 2 and 8) and shots of the real board.

## 2. Logo and QR code (don't forget)

| Where | What | Rule |
|---|---|---|
| Whole video | WORKSHOP DIY logo as a watermark, top right | Small (≈ 8 % of the width), 70 % opacity, never under the subtitles |
| 0–4 s | Large logo with a short reveal animation | After the opening hook shot, not before |
| Scene 7 (assembly) | Close-up of the **QR code printed on the board** | It really scans: proof that it is open source |
| End card | Large logo + QR code + URL as text | QR at least 40 % of the width, on screen **4 s minimum**, on a plain light background |
| The 3 short versions | Same end card | Cut to 3 s |

Files to prepare:
- **Logo:** it only exists as copper on the board today. Make a **high-resolution transparent PNG**
  (or an SVG), from the board polygons or the original artwork.
- **QR code:** a **high-contrast PNG** generated from the GitHub URL, with a 4-module white margin.
  Test it with two phones before editing.

## 3. What we show and why

| Feature | On-screen message | Audience |
|---|---|---|
| ESP32-CAM | Live video on your phone over Wi-Fi | all |
| MPU-6050 IMU (gyroscope + accelerometer) | Drives straight even when the motors differ; turns exactly 90°; knows when it is lifted, tilted or bumped | makers, schools |
| VL53L0X laser time-of-flight sensor | Measures distance by laser, in millimetres, with a narrow beam; sees soft or angled obstacles that fool ultrasound; sits on a riser above the eyes | makers, schools |
| HC-SR04P (option) | The cheaper ultrasonic sensor, same socket | kit buyers |
| 2 OLED eyes | The robot has a face and expressions | schools |
| 4 RGB LED rings (24 NeoPixels) | Indicators, robot status, colour light shows | schools, makers |
| 4 bumpers | Feels a collision even without the sensor | schools |
| 4 motors, 4-wheel drive | Grips on any floor, spins on the spot | all |
| 18650 battery, USB-C charging | Charges like a phone, protected battery | kit buyers |
| ESP32-C3 adapter | Swap the brain without changing the board | makers |
| Open source, hand-solderable, laser-cut chassis | Build it, understand it, change it | makers, schools |

## 4. Main video script (60 s)

| Time | Picture | English voice-over | On-screen text |
|---|---|---|---|
| **1** · 0–4 s | The robot drives straight at the camera, its eyes light up, then the logo appears | "It drives. It sees. It understands." | 4WD CAMERA ROBOT |
| **2** · 4–12 s | 3D render of the board turning; labels pop up on each block | "One board: Wi-Fi camera, four motors, battery, sensors." | ESP32-CAM · 4 motors · USB-C · IMU · Laser |
| **3** · 12–22 s | Split screen: without the IMU the robot drifts, with it it drives straight. Then a 90° turn, then someone lifts it and the eyes look surprised | "Its gyroscope keeps it straight, turns it exactly 90 degrees… and tells it when it's picked up." | 6-axis IMU |
| **4** · 22–32 s | Animated laser beam; distance in mm on screen; the robot stops in front of a cushion | "Its laser sensor measures distance to the millimetre, even on a cushion." | VL53L0X · laser time of flight |
| **5** · 32–40 s | Camera view on the phone while the robot drives | "Drive it from your phone and see what it sees." | Live video · Wi-Fi |
| **6** · 40–48 s | Quick cuts: OLED eyes, LED rings, bumpers, USB-C plug | "Expressive eyes, lights, bumpers. And it charges over USB-C." | — |
| **7** · 48–55 s | Assembly time-lapse: chassis, board, sensors; close-up of the QR printed on the board | "You build it yourself. Everything is open source." | Open source · Solder it yourself |
| **8** · 55–60 s | End card: logo, QR code, URL | "Code and design files are on GitHub." | WORKSHOP DIY · github.com/abourdim/4wd_camera_robot_neo |

Voice-over length: about 100 words, a calm pace of under 2 words per second.

## 5. The three 15 s versions

| Version | 0–3 s | 3–12 s | 12–15 s |
|---|---|---|---|
| **Makers** | Board render turning | IMU split screen + laser beam + C3 adapter | Logo + GitHub QR: "Open source. Hack it." |
| **Schools** | Eyes light up | Lifted, it reacts; bumpers; LED rings; children's hands building the robot | Logo + QR: "Learn by building." |
| **Kit** | Spin on the spot | Everything in the box, USB-C charging, camera view on the phone | Logo + QR: "The complete kit." |

## 6. Shot list

| # | Shot | Framing | Kit and tip |
|---|---|---|---|
| T1 | The robot drives straight at the lens | Low, at floor level, wide lens | Phone on the floor, film in 4K so you can reframe |
| T2 | The eyes light up | Close-up | Dark room, one soft side light |
| T3 | Robot without IMU drifting / with IMU driving straight | Top view | Tape line on the floor, same start point, two takes |
| T4 | 90° turn | Top view | Tape right angle on the floor |
| T5 | Someone lifts the robot, the eyes react | Medium shot | Hands in frame, plain background |
| T6 | Stops in front of a cushion | Side, at floor level | Also film a wall for comparison |
| T7 | Phone screen while driving | Over the shoulder + screen recording | Record the screen at the same time |
| T8 | LED rings, bumpers, USB-C plug | Close-ups | Macro or phone very close |
| T9 | Full assembly | Top view, locked off | Tripod, time-lapse, about 20 min down to 6 s |
| T10 | QR code on the board | Macro | Raking light so the silkscreen reads well |
| T11 | Children's hands building the robot | Medium shot | Only with written parental consent; otherwise adult hands |

Tips: shoot in daylight or with 2 soft lamps, plain background (light table, grey mat), steady camera,
3 takes of each shot.

## 7. Animated scenes (from the renders)

| Scene | Source | Content |
|---|---|---|
| Board turning | KiCad 3D (`kicad/outputs/renders/render_iso.png`, `render_top.png`) | Slow rotation, labels popping up |
| Laser beam | VL53L0X riser render + graphics | Narrow laser cone vs wide ultrasonic cone |
| Drift / straight line | Top-view diagram | Dotted path veering off, then straight |
| End card | Logo + QR | Light background, large QR |

## 8. Editing

- **Software:** CapCut (fast, automatic English subtitles) or DaVinci Resolve (free, finer control).
- **Pace:** a cut every 1.5 to 3 s; text stays on screen at least 1.5 s.
- **Subtitles:** large, white with an outline, low but above the TikTok and Reels buttons (keep the
  bottom 20 % and the right 10 % clear in 9:16).
- **Music:** upbeat electro or pop, royalty-free (YouTube Audio Library, Pixabay Music), ducked under
  the voice.
- **Colours:** the logo's; bold sans-serif titles.

## 9. Steps

1. Approve this script.
2. Prepare the logo as PNG or SVG and the QR code as PNG.
3. Get the firmware running (motion, IMU, sensor, video, eyes, LEDs).
4. Film shots T1–T11.
5. Build the animated scenes.
6. Edit the 60 s video, then the three 15 s versions.
7. Check the QR scans from the final video, full screen on a phone.
8. The French version uses the same edit: see [video_promo_fr.md](video_promo_fr.md).
