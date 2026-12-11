# Facebook videos: 4WD camera robot (FR, EN, AR)

The Facebook cuts of the promo video, in three languages. They reuse the footage and animations from
[video_promo_en.md](video_promo_en.md) / [video_promo_fr.md](video_promo_fr.md); only the format, the
voice-over, the subtitles and the end card change.

## 1. What to deliver

| Placement | Ratio | Size | Length | Languages |
|---|---|---|---|---|
| **Feed post** | 4:5 | 1080 × 1350 | 60 s | FR · EN · AR |
| **Reel** | 9:16 | 1080 × 1920 | 30 s | FR · EN · AR |
| **Story / ad** | 9:16 | 1080 × 1920 | 15 s | FR · EN · AR |

That makes 9 files. Name them `robot4wd_<placement>_<lang>.mp4`, for example `robot4wd_reel_ar.mp4`.

## 2. Facebook rules of thumb

- **Most people watch muted**: subtitles are mandatory. Burn them into Reels and Stories; for the feed
  post, also upload an `.srt` file per language (`robot4wd_feed.en_US.srt`, `robot4wd_feed.fr_FR.srt`,
  `robot4wd_feed.ar_AR.srt`) so that Facebook can show the viewer's language.
- **First 3 seconds**: the robot driving toward the camera, no logo and no title first.
- **Safe areas**: in 9:16, keep the top 14 % and bottom 20 % free of text (profile name, buttons,
  caption). In 4:5, keep 5 % margins.
- **Cover image**: the robot with its eyes lit, plus a short title in the video's language.
- **Logo and QR code**: same rules as the promo video. Watermark logo all along; end card with a large
  logo, QR code (at least 40 % of the width) and URL, **at least 4 s** (3 s in the 15 s version).
- **QR target**: GitHub for the makers and schools posts; the **order page** for kit ads (URL to
  provide).

## 3. Arabic version (RTL)

| Topic | Rule |
|---|---|
| Language | Modern Standard Arabic (understood everywhere). A dialect version (for example Algerian Darija) can follow for local pages |
| Direction | Subtitles and titles **right-aligned**, read right to left |
| Fonts | Cairo, Tajawal or Noto Kufi Arabic, bold for titles; check the letters join correctly in the editor |
| Numbers | Western digits (90, 2, USB-C) to match the product labels |
| Animations | Labels and arrows enter **from the right**; a drive from right to left in the first shot reads more naturally |
| Logo | Keep the WORKSHOP DIY logo unchanged (Latin text); watermark **top left** so it doesn't collide with the start of Arabic titles |
| Technical names | Keep ESP32-CAM, IMU, VL53L0X, USB-C in Latin letters next to the Arabic |
| Voice | A native speaker; record at a calm pace, Arabic runs about 10 % longer than English |

## 4. Feed post, 60 s (4:5)

Same pictures and timing as the [60 s promo script](video_promo_en.md#4-main-video-script-60-s),
reframed for 4:5. Voice-over per language:

| # | Time | EN | FR | AR |
|---|---|---|---|---|
| 1 | 0–4 s | It drives. It sees. It understands. | Il roule, il voit, il comprend. | يسير، يرى، ويفهم. |
| 2 | 4–12 s | One board: Wi-Fi camera, four motors, battery, sensors. | Une seule carte : caméra Wi-Fi, quatre moteurs, batterie, capteurs. | لوحة واحدة: كاميرا Wi-Fi، أربعة محركات، بطارية وحساسات. |
| 3 | 12–22 s | Its gyroscope keeps it straight, turns it exactly 90 degrees… and tells it when it's picked up. | Avec son gyroscope, il roule droit, tourne pile à 90 degrés… et sait quand on le soulève. | بفضل الجيروسكوب يسير في خط مستقيم، ويستدير 90 درجة بدقة… ويعرف متى ترفعه. |
| 4 | 22–32 s | Its laser sensor measures distance to the millimetre, even on a cushion. | Son capteur laser mesure les distances au millimètre, même sur un coussin. | حساس الليزر يقيس المسافة بالمليمتر، حتى أمام وسادة. |
| 5 | 32–40 s | Drive it from your phone and see what it sees. | Pilotez-le depuis votre téléphone et voyez ce qu'il voit. | قُده من هاتفك وشاهد ما يراه. |
| 6 | 40–48 s | Expressive eyes, lights, bumpers. And it charges over USB-C. | Des yeux expressifs, des lumières, des pare-chocs. Il se recharge en USB-C. | عيون معبّرة، أضواء، ومصدّات. ويُشحن عبر USB-C. |
| 7 | 48–55 s | You build it yourself. Everything is open source. | Vous le montez vous-même. Tout est open source. | تركّبه بنفسك. وكل شيء مفتوح المصدر. |
| 8 | 55–60 s | Code and design files are on GitHub. | Le code et les plans sont sur GitHub. | الكود والتصاميم متاحة على GitHub. |

On-screen titles per scene:

| # | EN | FR | AR |
|---|---|---|---|
| 1 | 4WD CAMERA ROBOT | ROBOT 4WD CAMÉRA | روبوت 4WD بكاميرا |
| 2 | ESP32-CAM · 4 motors · USB-C · IMU · Laser | ESP32-CAM · 4 moteurs · USB-C · IMU · Laser | ESP32-CAM · 4 محركات · USB-C · IMU · ليزر |
| 3 | 6-axis IMU | IMU 6 axes | IMU بستة محاور |
| 4 | VL53L0X · laser time of flight | VL53L0X · temps de vol laser | VL53L0X · قياس المسافة بالليزر |
| 5 | Live video · Wi-Fi | Vidéo en direct · Wi-Fi | بث مباشر · Wi-Fi |
| 7 | Open source · Solder it yourself | Open source · À souder soi-même | مفتوح المصدر · لحام بيدك |
| 8 | WORKSHOP DIY · github.com/abourdim/4wd_camera_robot_neo | (same) | (same) |

## 5. Reel, 30 s (9:16)

| Time | Picture | EN | FR | AR |
|---|---|---|---|---|
| 0–3 s | Drives toward the camera, eyes light up | It drives. It sees. | Il roule. Il voit. | يسير. ويرى. |
| 3–9 s | IMU split screen: drift vs straight; then lifted, eyes react | A gyroscope to drive straight… and feel when it's lifted. | Un gyroscope pour rouler droit… et sentir quand on le soulève. | جيروسكوب ليسير مستقيمًا… ويشعر عندما ترفعه. |
| 9–15 s | Laser beam animation, stops at a cushion | A laser that measures to the millimetre. | Un laser qui mesure au millimètre. | ليزر يقيس بالمليمتر. |
| 15–21 s | Phone camera view while driving | Drive it from your phone. | Pilotez-le depuis votre téléphone. | قُده من هاتفك. |
| 21–26 s | Assembly time-lapse, QR on the board | Build it yourself. Open source. | Montez-le vous-même. Open source. | ركّبه بنفسك. مفتوح المصدر. |
| 26–30 s | End card: logo, QR, URL | Scan to get started. | Scannez pour commencer. | امسح الرمز وابدأ. |

## 6. Story / ad, 15 s (9:16)

One version per audience and per language (the [three 15 s versions](video_promo_en.md#5-the-three-15-s-versions)):

| Audience | EN end line | FR end line | AR end line | QR target |
|---|---|---|---|---|
| Makers | Open source. Hack it. | Open source. Hackez-le. | مفتوح المصدر. طوّره كما تشاء. | GitHub |
| Schools | Learn by building. | Apprendre en construisant. | تعلّم بالبناء. | GitHub (or workshop page) |
| Kit | The complete kit. | Le kit complet. | الطقم الكامل. | Order page |

## 7. Post text (caption)

**EN**
> Meet the 4WD camera robot 🤖 One board: ESP32-CAM, gyroscope, laser distance sensor, 4 motors,
> colour LED rings, USB-C charging. Build it yourself, it's open source.
> 👉 https://github.com/abourdim/4wd_camera_robot_neo
> #robotics #ESP32 #maker #STEM #opensource

**FR**
> Voici le robot 4WD caméra 🤖 Une seule carte : ESP32-CAM, gyroscope, capteur laser, 4 moteurs,
> anneaux de LED couleur, recharge USB-C. À construire soi-même, tout est open source.
> 👉 https://github.com/abourdim/4wd_camera_robot_neo
> #robotique #ESP32 #maker #STEM #opensource

**AR**
> تعرّف على روبوت 4WD بكاميرا 🤖 لوحة واحدة: ESP32-CAM، جيروسكوب، حساس ليزر للمسافة، 4 محركات،
> حلقات LED ملوّنة، وشحن عبر USB-C. ركّبه بنفسك، فهو مفتوح المصدر.
> 👈 https://github.com/abourdim/4wd_camera_robot_neo
> #روبوتات #ESP32 #صانع #STEM #مفتوح_المصدر

## 8. Steps

1. Approve the texts in all three languages; have the Arabic checked by a native speaker.
2. Record three voice-overs (FR, EN, AR) for the 60 s and 30 s cuts.
3. Edit the 4:5 feed version first, then derive the Reel and the Story.
4. Make the subtitles: burned in for Reels and Stories, `.srt` per language for the feed.
5. Check the QR code scans from a phone screen in each of the 9 files.
6. Post with the caption in the page's language; Facebook ads can target each language separately.

⚠️ As for every video: the action shots need working firmware ([todo.md](../todo.md)).
