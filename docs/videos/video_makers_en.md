# Makers video: 4WD camera robot (EN)

A technical YouTube video: what is on the board, why it was designed that way, and how to change it.
Same branding as the [promo video](video_promo_en.md): WORKSHOP DIY logo and GitHub QR code. English
version of [video_makers_fr.md](video_makers_fr.md).

## 1. Brief

| | |
|---|---|
| Audience | Makers, hobby electronics people, fablabs, students |
| Length | **3 min** for YouTube in 16:9, plus a 45 s clip in 9:16 |
| Tone | Direct, technical, honest about the limits |
| Message | "One complete, open board, hand-solderable, designed to be modified" |
| Call to action | Scan the QR code, star the repository, fork it, contribute |

## 2. Logo and QR code

- **WORKSHOP DIY logo:** watermark top right for the whole video; large in the intro (3 s).
- **GitHub QR code:** small in the bottom right during the "Files" chapter; large on the end card
  (5 s) with the URL https://github.com/abourdim/4wd_camera_robot_neo.
- Close-up of the **QR code printed on the board**, scanned live with a phone.
- YouTube end screen: link to the repository + next video.

## 3. Chapters (YouTube timestamps)

| Time | Chapter | Picture | Voice-over (excerpt) |
|---|---|---|---|
| 0:00 | **Hook** | The robot drives in and stops dead in front of a hand | "One board, four motors, a camera, an IMU, a laser. And it's all open." |
| 0:10 | **Intro + logo** | Logo, title | "Here's what's inside, and why." |
| 0:15 | **Overview** | 3D render turning, blocks highlighted one by one | "135 by 158 millimetres, two layers, designed in KiCad 9, with parts chosen for hand soldering." |
| 0:35 | **The brain** | ESP32-CAM in its sockets, then the ESP32-C3 SuperMini adapter plugged in its place | "The ESP32-CAM streams video over Wi-Fi. Don't need the camera? A C3 adapter drops into the same sockets." |
| 0:55 | **The I²C bus** | Animated diagram: one bus, addresses lighting up (0x20, 0x68, 0x29, 0x71, 0x3C) | "The ESP32-CAM has few free pins, so everything shares one I²C bus: an XL9535 expander, the IMU, the laser sensor, and a switch for the two displays. The 24 colour LEDs take just one more pin." |
| 1:20 | **IMU** | Live gyro plots; straight line without and then with correction | "No two N20 motors are the same. The gyro measures the drift and the firmware corrects it: 90-degree turns, falls, being picked up." |
| 1:45 | **VL53L0X or HC-SR04P** | Graphic: narrow laser cone vs wide ultrasonic cone; readings on a cushion and an angled wall | "Laser time of flight: narrow beam, millimetre readings, it sees soft surfaces. Ultrasound is cheaper and sees wider. Same socket, your choice. Both sit on a riser above the eyes." |
| 2:05 | **Power** | Close-ups: 18650, TP4056, DW01A protection, soft power button, bulk capacitors | "A protected 18650, USB-C charging, a soft power button with software hold, and big capacitors for the motors' current spikes." |
| 2:20 | **Hack it** | Servo and PWM headers, user buttons, light sensor, buzzer, either/or footprints (OLED flat or upright, LiPo or 18650) | "Servo pins, PWM outputs, either/or footprints: this board is made to be repurposed." |
| 2:35 | **Files** | Repository tree, KiCad open, JLCPCB files, LCSC cart | "Schematic, PCB, fab files, LCSC parts list: it's all on GitHub." |
| 2:45 | **Honest limits** | On-screen text | "Version 1: the firmware is in progress and the IMU orientation is still to be decided. Contributions welcome." |
| 2:52 | **End card** | Large logo + QR code + URL | "The link's in the QR code. Fork it." |

## 4. Assets to prepare

| Type | Source | Note |
|---|---|---|
| 3D renders | `kicad/outputs/renders/`, adapter renders (`kicad/adapters/adapter_*/render_*.png`) | Transparent background, already cropped |
| KiCad screen captures | Schematic, PCB, 3D view | Dark theme, zoom readable at 1080p |
| IMU plots | Firmware serial log or the Arduino serial plotter | Needs the firmware |
| Laser / ultrasonic cone graphic | To draw | 2 colours, very simple |
| I²C bus diagram | To draw from the table in the [README](../../kicad/README.md) | Readable addresses |
| Real footage | Board macro, robot in action | See the shot list in the [promo video](video_promo_en.md#6-shot-list) |

## 5. 45 s short version (9:16)

Spin-on-the-spot hook (3 s), then the I²C bus (8 s), IMU with and without correction (10 s), laser vs ultrasound
(10 s), "it's all open" on the repository (8 s), logo + QR code (6 s).

## 6. YouTube description (template)

```
Open-source 4WD camera robot: ESP32-CAM, MPU-6050 IMU, VL53L0X laser sensor, 4 N20 motors,
24 RGB LEDs (NeoPixels), 18650 battery with USB-C charging. 2-layer board, KiCad 9, hand-solderable.

Files (schematic, PCB, fab, BOM): https://github.com/abourdim/4wd_camera_robot_neo

0:00 Hook · 0:15 Overview · 0:35 Brain · 0:55 I²C bus · 1:20 IMU · 1:45 Laser or ultrasound
2:05 Power · 2:20 Hack it · 2:35 Files · 2:45 Limits
```
