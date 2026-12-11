# Vidéo promo : robot 4WD caméra (version FR)

Script, plan de tournage et plan de montage. Version française d'abord ; la version anglaise reprend les
mêmes images avec une autre voix off et d'autres sous-titres.

## 1. Le brief

| | |
|---|---|
| Produit | Robot 4 roues motrices à ESP32-CAM, une seule carte, open source |
| Publics | Makers, écoles et ateliers, acheteurs de kit |
| Livrables | 1 vidéo principale de 60 s + 3 versions courtes de 15 s (une par public) |
| Formats | 9:16 (Reels, TikTok, Shorts) et 16:9 (YouTube), 1080p, 30 i/s |
| Son | Voix off FR + sous-titres incrustés (beaucoup regardent sans le son), musique libre de droits |
| Marque | Logo WORKSHOP DIY + QR code vers https://github.com/abourdim/4wd_camera_robot_neo |

### ⚠️ Avant de tourner
Le dépôt ne contient **pas encore de firmware** ([todo.md](../todo.md)). Les plans « en action » (ligne
droite avec l'IMU, arrêt devant un obstacle, vidéo sur le téléphone) demandent un firmware qui tourne.
D'ici là, on peut faire un **teaser** avec seulement les scènes de rendus 3D (scènes 2 et 8) et des plans
de la carte réelle.

## 2. Logo et QR code (à ne pas oublier)

| Où | Quoi | Règle |
|---|---|---|
| Toute la vidéo | Logo WORKSHOP DIY en filigrane, coin haut droit | Petit (≈ 8 % de la largeur), 70 % d'opacité, jamais sous les sous-titres |
| 0–4 s | Logo en grand avec une petite animation d'apparition | Après le premier plan accroche, pas avant |
| Scène 7 (montage) | Gros plan sur le **QR code imprimé sur la carte** | Il se scanne pour de vrai : c'est la preuve que c'est open source |
| Écran de fin | Logo + QR code en grand + URL en texte | Le QR fait au moins 40 % de la largeur, reste à l'écran **4 s minimum**, sur fond clair et uni |
| Les 3 versions courtes | Même écran de fin | Raccourci à 3 s |

Fichiers à préparer :
- **Logo** : il n'existe aujourd'hui que sous forme de cuivre sur le circuit. Il faut un **PNG
  transparent haute résolution** (ou un SVG), tiré des polygones de la carte ou du fichier d'origine.
- **QR code** : un **PNG à fort contraste**, généré depuis l'URL GitHub, avec une marge blanche de
  4 modules. Le tester avec deux téléphones avant le montage.

## 3. Ce qu'on montre et pourquoi

| Fonction | Message à l'écran | Public visé |
|---|---|---|
| ESP32-CAM | Vidéo en direct sur le téléphone, en Wi-Fi | tous |
| IMU MPU-6050 (gyroscope + accéléromètre) | Roule droit même si les moteurs ne sont pas identiques ; tourne d'exactement 90° ; sait quand on le soulève, le penche ou le cogne | makers, écoles |
| Capteur laser VL53L0X (temps de vol) | Mesure la distance au laser, en millimètres, avec un faisceau étroit ; voit les obstacles mous ou en biais qui piègent l'ultrason ; monté sur une rehausse au-dessus des yeux | makers, écoles |
| HC-SR04P (au choix) | Le capteur à ultrasons, moins cher, sur le même emplacement | acheteurs de kit |
| 2 yeux OLED | Le robot a un visage et des expressions | écoles |
| 4 anneaux de LED RVB (24 NeoPixel) | Clignotants, état du robot, jeux de lumière en couleur | écoles, makers |
| 4 pare-chocs | Sent un choc même sans capteur | écoles |
| 4 moteurs, 4 roues motrices | Accroche sur tous les sols, tourne sur place | tous |
| Batterie 18650, recharge USB-C | Se recharge comme un téléphone, batterie protégée | acheteurs de kit |
| Adaptateur ESP32-C3 | On change le cerveau sans changer de carte | makers |
| Open source, soudure à la main, châssis découpé au laser | On le monte, on le comprend, on le modifie | makers, écoles |

## 4. Script de la vidéo principale (60 s)

| Temps | Image | Voix off FR | Texte à l'écran |
|---|---|---|---|
| **1** · 0–4 s | Le robot fonce droit vers la caméra, les yeux s'allument, puis le logo apparaît | « Il roule, il voit, il comprend. » | ROBOT 4WD CAMÉRA |
| **2** · 4–12 s | Rendu 3D de la carte qui tourne ; des étiquettes apparaissent sur chaque bloc | « Une seule carte : caméra Wi-Fi, quatre moteurs, batterie, capteurs. » | ESP32-CAM · 4 moteurs · USB-C · IMU · Laser |
| **3** · 12–22 s | Écran partagé : sans IMU le robot dérive, avec IMU il file droit. Puis virage à 90°, puis on le soulève et les yeux s'étonnent | « Avec son gyroscope, il roule droit, tourne pile à 90 degrés… et sait quand on le soulève. » | IMU 6 axes |
| **4** · 22–32 s | Faisceau laser dessiné en animation ; la distance en mm s'affiche ; le robot s'arrête devant un coussin | « Son capteur laser mesure les distances au millimètre, même sur un coussin. » | VL53L0X · temps de vol laser |
| **5** · 32–40 s | Vue de la caméra sur le téléphone pendant que le robot roule | « Pilotez-le depuis votre téléphone et voyez ce qu'il voit. » | Vidéo en direct · Wi-Fi |
| **6** · 40–48 s | Montage rapide : yeux OLED, anneaux de LED, pare-chocs, prise USB-C | « Des yeux expressifs, des lumières, des pare-chocs. Il se recharge en USB-C. » | — |
| **7** · 48–55 s | Accéléré du montage : châssis, carte, capteurs ; gros plan sur le QR imprimé sur la carte | « Vous le montez vous-même. Tout est open source. » | Open source · À souder soi-même |
| **8** · 55–60 s | Écran de fin : logo, QR code, URL | « Le code et les plans sont sur GitHub. » | WORKSHOP DIY · github.com/abourdim/4wd_camera_robot_neo |

Durée de la voix off : environ 110 mots, soit un rythme calme de 2 mots par seconde.

## 5. Les trois versions de 15 s

| Version | 0–3 s | 3–12 s | 12–15 s |
|---|---|---|---|
| **Makers** | Rendu de la carte qui tourne | IMU en écran partagé + faisceau laser + adaptateur C3 | Logo + QR GitHub : « Open source. Hackez-le. » |
| **Écoles** | Les yeux s'allument | Soulevé, il réagit ; pare-chocs ; anneaux de LED ; mains d'enfants qui montent le robot | Logo + QR : « Apprendre en construisant. » |
| **Kit** | Demi-tour sur place | Tout ce qui est dans la boîte, recharge USB-C, vue caméra sur le téléphone | Logo + QR : « Le kit complet. » |

## 6. Plan de tournage

| # | Plan | Cadre | Matériel et astuce |
|---|---|---|---|
| T1 | Le robot arrive droit sur l'objectif | Bas, au ras du sol, objectif grand angle | Téléphone posé au sol, en 4K pour pouvoir recadrer |
| T2 | Les yeux qui s'allument | Gros plan | Pièce sombre, une lumière douce sur le côté |
| T3 | Robot sans IMU qui dérive / avec IMU qui va droit | Vue de dessus | Ruban adhésif au sol comme ligne, même point de départ, deux prises |
| T4 | Virage à 90° | Vue de dessus | Équerre en ruban adhésif au sol |
| T5 | Quelqu'un soulève le robot, les yeux réagissent | Plan moyen | Mains dans le champ, fond uni |
| T6 | Arrêt devant un coussin | Côté, au ras du sol | Prendre aussi un mur pour comparer |
| T7 | Écran du téléphone pendant la conduite | Par-dessus l'épaule + capture d'écran | Enregistrer l'écran en même temps |
| T8 | Anneaux de LED, pare-chocs, branchement USB-C | Gros plans | Macro ou téléphone tout près |
| T9 | Montage complet | Vue de dessus, fixe | Trépied, accéléré, environ 20 min ramenées à 6 s |
| T10 | QR code sur la carte | Macro | Lumière rasante pour bien lire la sérigraphie |
| T11 | Mains d'enfants qui montent le robot | Plan moyen | Seulement avec l'accord écrit des parents ; sinon, mains d'adultes |

Conseils : tourner en lumière du jour ou avec 2 lampes douces, un fond uni (table claire, tapis gris),
caméra stable, chaque plan pris 3 fois.

## 7. Scènes animées (à partir des rendus)

| Scène | Source | Contenu |
|---|---|---|
| Carte qui tourne | 3D KiCad (`kicad/outputs/renders/render_iso.png`, `render_top.png`) | Rotation lente, étiquettes qui apparaissent |
| Faisceau laser | Rendu de la rehausse VL53L0X + graphisme | Cône étroit du laser face au cône large de l'ultrason |
| Dérive / ligne droite | Schéma vu de dessus | Trajectoire en pointillés qui part de travers, puis droite |
| Écran de fin | Logo + QR | Fond clair, QR bien grand |

## 8. Montage

- **Logiciel** : CapCut (rapide, sous-titres automatiques en FR) ou DaVinci Resolve (gratuit, plus fin).
- **Rythme** : une coupe toutes les 1,5 à 3 s ; le texte reste au moins 1,5 s à l'écran.
- **Sous-titres** : gros, blancs avec un contour, en bas mais au-dessus de la zone des boutons
  TikTok et Reels (garder libres les 20 % du bas et les 10 % de droite en 9:16).
- **Musique** : électro ou pop entraînante, libre de droits (YouTube Audio Library, Pixabay Music),
  baissée sous la voix.
- **Couleurs** : celles du logo ; titres en gras et sans empattement.

## 9. Étapes

1. Valider ce script.
2. Préparer le logo en PNG ou SVG et le QR code en PNG.
3. Faire tourner le firmware (mouvements, IMU, capteur, vidéo, yeux, LED).
4. Tourner les plans T1–T11.
5. Créer les scènes animées.
6. Monter la vidéo de 60 s en FR, puis les trois versions de 15 s.
7. Vérifier que le QR se scanne sur la vidéo finale, en plein écran sur un téléphone.
8. Faire la version EN : même montage, voix off et sous-titres en anglais.
