# Vidéo makers : robot 4WD caméra (FR)

Une vidéo technique pour YouTube : ce qu'il y a dans la carte, pourquoi ces choix, et comment la
modifier. Même identité que la [vidéo promo](video_promo_fr.md) : logo WORKSHOP DIY et QR code GitHub.

## 1. Le brief

| | |
|---|---|
| Public | Makers, électroniciens amateurs, fablabs, étudiants |
| Durée | **3 min** pour YouTube en 16:9, plus un extrait de 45 s en 9:16 |
| Ton | Direct, technique, honnête sur les limites |
| Message | « Une carte complète, ouverte, à souder soi-même, pensée pour être modifiée » |
| Ce qu'on veut qu'ils fassent | Scanner le QR code, mettre une étoile au dépôt, forker, contribuer |

## 2. Logo et QR code

- **Logo** WORKSHOP DIY : en filigrane, coin haut droit, pendant toute la vidéo ; en grand dans
  l'intro (3 s).
- **QR code GitHub** : en petit dans le coin bas droit pendant le chapitre « Fichiers » ; en grand sur
  l'écran de fin (5 s) avec l'URL https://github.com/abourdim/4wd_camera_robot_neo.
- Gros plan sur le **QR code sérigraphié sur la carte** : on le scanne en direct avec un téléphone.
- Carte de fin YouTube : lien vers le dépôt + vidéo suivante.

## 3. Chapitres (repères YouTube)

| Temps | Chapitre | Image | Voix off FR (extrait) |
|---|---|---|---|
| 0:00 | **Accroche** | Le robot avance, s'arrête net devant la main | « Une carte, 4 moteurs, une caméra, un IMU, un laser. Et tout est ouvert. » |
| 0:10 | **Intro + logo** | Logo, titre | « Voici ce qu'il y a dedans, et pourquoi. » |
| 0:15 | **Vue d'ensemble** | Rendu 3D qui tourne, blocs surlignés un par un | « 135 par 158 millimètres, 2 couches, conçue sous KiCad 9, composants choisis pour être soudés à la main. » |
| 0:35 | **Le cerveau** | ESP32-CAM sur ses supports, puis l'adaptateur ESP32-C3 SuperMini qu'on enfiche à la place | « L'ESP32-CAM pour la vidéo en Wi-Fi. Pas besoin de caméra ? Un adaptateur C3 se met à sa place. » |
| 0:55 | **Le bus I²C** | Schéma animé : un bus, les adresses qui s'allument (0x20, 0x68, 0x29, 0x71, 0x3C) | « L'ESP32-CAM a peu de broches libres. Tout passe donc par un seul bus I²C : extenseur XL9535, IMU, capteur laser, aiguilleur pour les deux écrans. Les 24 LED couleur ne prennent qu'une broche de plus. » |
| 1:20 | **IMU** | Courbes du gyroscope en direct ; ligne droite sans puis avec correction | « Deux moteurs N20 ne sont jamais identiques. Le gyroscope mesure la dérive et le firmware la corrige : virages à 90°, chute, robot soulevé. » |
| 1:45 | **VL53L0X ou HC-SR04P** | Graphique : cône étroit du laser face au cône large de l'ultrason ; mesures sur un coussin et sur un mur en biais | « Laser à temps de vol : faisceau étroit, mesure en millimètres, il voit les surfaces molles. L'ultrason coûte moins cher et voit plus large. Même emplacement, vous choisissez. Les deux montent sur une rehausse au-dessus des yeux. » |
| 2:05 | **Énergie** | Gros plans : 18650, TP4056, protection DW01A, bouton marche/arrêt logiciel, condensateurs de réserve | « Une 18650 protégée, recharge en USB-C, mise en marche par bouton avec maintien logiciel, et de gros condensateurs pour les pics de courant des moteurs. » |
| 2:20 | **Pour le modifier** | Barrettes servo et PWM, boutons utilisateur, capteur de lumière, buzzer, emplacements au choix (OLED à plat ou debout, LiPo ou 18650) | « Des broches servo, des sorties PWM, des emplacements au choix : la carte est faite pour être détournée. » |
| 2:35 | **Fichiers** | Arborescence du dépôt, KiCad ouvert, fichiers JLCPCB, panier LCSC | « Schéma, PCB, fichiers de fabrication, nomenclature LCSC : tout est sur GitHub. » |
| 2:45 | **Les limites, honnêtement** | Texte à l'écran | « Version 1 : le firmware est en cours et l'orientation de l'IMU est encore à décider. Les contributions sont les bienvenues. » |
| 2:52 | **Écran de fin** | Logo + QR code en grand + URL | « Le lien est dans le QR code. Forkez-le. » |

## 4. Images à préparer

| Type | Source | Remarque |
|---|---|---|
| Rendus 3D | `kicad/outputs/renders/`, rendus des adaptateurs (`kicad/adapters/adapter_*/render_*.png`) | Fond transparent, déjà recadrés |
| Captures KiCad | Schéma, PCB, vue 3D | Thème sombre, zoom lisible en 1080p |
| Courbes IMU | Enregistrement série du firmware, ou traceur série Arduino | Nécessite le firmware |
| Graphique des cônes laser / ultrason | À dessiner | 2 couleurs, très simple |
| Schéma du bus I²C | À dessiner à partir du tableau du [README](../../kicad/README.md) | Adresses lisibles |
| Plans réels | Macro de la carte, robot en action | Voir le plan de tournage de la [vidéo promo](video_promo_fr.md#6-plan-de-tournage) |

## 5. Version courte de 45 s (9:16)

Accroche avec demi-tour sur place (3 s), puis bus I²C (8 s), IMU avec et sans correction (10 s), laser contre ultrason
(10 s), « tout est ouvert » sur le dépôt (8 s), logo + QR code (6 s).

## 6. Description YouTube (modèle)

```
Robot 4WD caméra open source : ESP32-CAM, IMU MPU-6050, capteur laser VL53L0X, 4 moteurs N20,
24 LED RVB (NeoPixel), batterie 18650 rechargeable en USB-C. Carte 2 couches, KiCad 9, à souder à la main.

Fichiers (schéma, PCB, fabrication, nomenclature) : https://github.com/abourdim/4wd_camera_robot_neo

0:00 Accroche · 0:15 Vue d'ensemble · 0:35 Cerveau · 0:55 Bus I²C · 1:20 IMU · 1:45 Laser ou ultrason
2:05 Énergie · 2:20 Pour le modifier · 2:35 Fichiers · 2:45 Limites
```
