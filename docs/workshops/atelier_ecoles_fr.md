# Atelier écoles : construire le robot 4WD caméra (FR)

Un atelier en 2 demi-journées. Les élèves soudent, montent, testent et programment le comportement
du robot.

## 1. Le cadre (valeurs par défaut, à ajuster)

| | |
|---|---|
| Public | Collège et lycée, 11 à 16 ans (technologie, NSI, club robotique, fablab) |
| Groupe | 15 élèves en **5 équipes de 3**, donc **5 robots**, comme le panier LCSC prévu pour 5 robots ([lcsc_cart_5_robots.html](../ordering/lcsc_cart_5_robots.html)) |
| Encadrement | 1 animateur + 1 adulte (enseignant), soit au moins **1 adulte pour 8 élèves aux postes de soudure** |
| Durée | 2 demi-journées de 3 h 30 (ou 4 séances de 1 h 45) |
| Prérequis | Aucun ; une première soudure se fait sur une carte d'essai |
| Ce qu'on retient | Souder, lire une carte, comprendre capteurs et actionneurs, modifier un comportement |

## 2. Ce qui est fait avant l'atelier (par l'animateur)

Les composants CMS (0805, SOT-23, SOIC, TSSOP, USB-C) sont **trop petits pour une première soudure**.
- Commander les cartes **avec les CMS déjà montés** (assemblage JLCPCB), ou les monter soi-même avant.
- **Flasher le firmware** sur les 5 ESP32-CAM et le tester sur une carte complète.
  ⚠️ Le firmware n'existe pas encore dans le dépôt ([todo.md](../todo.md)) : c'est la condition pour
  faire l'atelier.
- Découper les 5 châssis au laser ([chassis/](../../chassis)).
- Préparer les **sachets par équipe** (liste au § 4) et les vérifier.
- Charger les batteries 18650 (**protégées**) et les ranger dans une boîte à part.
- Imprimer les fiches élèves avec le **logo WORKSHOP DIY en haut** et le **QR code GitHub en bas**.
- Préparer pour chaque poste une carte d'essai pour s'entraîner à souder (perfboard + 10 résistances).

## 3. Ce que soudent les élèves (traversant uniquement)

| Pièce | Nombre | Repères | Difficulté |
|---|---|---|---|
| Interrupteurs pare-chocs | 4 | SW6–SW9 | ★ |
| Buzzer | 1 | BZ1 | ★ attention au sens |
| Capteur de lumière | 1 | R78 | ★ |
| Barrettes mâles servo et PWM | 5 | J5, J19–J22 | ★ |
| Supports femelles OLED, IMU, capteur, ESP32-CAM | 6 à 8 | J10/J11 (ou J13/J14), J12, J23 (ou J24), supports U1 | ★★ bien à plat, souder d'abord une seule broche |
| Bornier à vis batterie | 1 | J3 | ★★ |
| Support de pile 18650 | 1 | BT1 | ★★ grosses pastilles, chauffer plus longtemps |
| Condensateurs de réserve | 2 | C13/C14 (ou C15/C16) | ★★ **sens obligatoire** |
| Fils des moteurs | 4 × 2 | J6, J8, J15, J17 | ★★ étamer les fils d'abord |

## 4. Sachet par équipe

- 1 carte (CMS déjà montés) avec le logo et le QR code
- 1 châssis découpé au laser + visserie, 4 moteurs N20 + supports, 4 roues (43 mm)
- 1 ESP32-CAM déjà flashée + son adaptateur USB
- 2 écrans OLED 0,96", 1 module GY-521 (IMU), 1 module VL53L0X **ou** HC-SR04P (+ sa rehausse)
- Les pièces traversantes du § 3
- 1 batterie 18650 protégée (**remise par l'adulte à l'étape 7**)

Par poste : fer thermostaté à 330 °C avec support, éponge ou laine de laiton, étain **sans plomb**,
pince coupante, pince plate, tresse à dessouder, lunettes, extracteur de fumées, tapis.

## 5. Sécurité (à lire en début d'atelier)

- Le fer est **toujours sur son support**. On ne le passe pas de main en main.
- **Lunettes** pour souder et pour couper les pattes ; on coupe vers la table, pas vers le visage.
- Extracteur de fumées allumé, salle aérée ; on se lave les mains après avoir soudé.
- **Batterie lithium** : c'est l'adulte qui la met en place, une fois la carte vérifiée. Jamais de
  pièce métallique entre ses bornes. Une batterie qui chauffe ou gonfle va dans le bac à sable.
- Cheveux longs attachés, pas de boissons sur les tables de soudure.

## 6. Déroulé : demi-journée 1, « Souder et monter » (3 h 30)

| Durée | Étape | Ce que font les élèves | Point de contrôle |
|---|---|---|---|
| 20 min | **1. Accueil** | Vidéo promo, tour du robot fini, règles de sécurité, rôles dans l'équipe (soudeur, contrôleur, monteur ; on tourne) | Tout le monde peut citer 2 règles |
| 15 min | **2. Lire la carte** | Repérer les blocs : cerveau, moteurs, énergie, capteurs. Jeu : « trouve D12, BT1, J12 » | Chaque équipe a trouvé 5 repères |
| 30 min | **3. Apprendre à souder** | 10 soudures sur la carte d'essai ; une belle soudure est brillante et en forme de cône | L'animateur valide 3 soudures par élève |
| 75 min | **4. Souder la carte** | Dans l'ordre : buzzer, capteur de lumière, interrupteurs, barrettes, supports, bornier, support de pile, condensateurs | Le contrôleur vérifie le **sens** du buzzer et des condensateurs |
| 15 min | Pause | | |
| 45 min | **5. Monter le châssis** | Moteurs sur leurs supports, souder les fils, fixer la carte, mettre les roues | Les roues tournent librement |
| 10 min | **6. Rangement** | Fers débranchés, déchets triés | |

## 7. Déroulé : demi-journée 2, « Faire vivre le robot » (3 h 30)

| Durée | Étape | Ce que font les élèves | Point de contrôle |
|---|---|---|---|
| 20 min | **7. Premier allumage** | Contrôle visuel, puis l'adulte met la batterie ; on enfiche l'ESP32-CAM, les yeux, l'IMU, le capteur | Les yeux s'allument ; charge USB-C : LED rouge puis verte |
| 30 min | **8. Tests** | Page web du robot : chaque moteur, chaque anneau de LED, le buzzer, les pare-chocs | Fiche de test cochée |
| 40 min | **9. Découvrir les capteurs** | **IMU** : pencher le robot et regarder les angles ; ligne droite avec et sans correction. **Laser** : mesurer une main, un mur, un coussin ; comparer avec une règle | Tableau des mesures rempli |
| 15 min | Pause | | |
| 50 min | **10. Défis** | ① Ligne droite de 3 m sur un ruban ② Se garer à 10 cm d'un mur ③ Slalom ④ Expression des yeux au choix | Points par défi |
| 25 min | **11. Programmer un comportement** | Modifier un paramètre (vitesse, distance d'arrêt, couleur des LED) ou un bloc, selon le niveau | Le changement se voit sur le robot |
| 20 min | **12. Présentation et bilan** | Chaque équipe montre son robot en 2 min ; questionnaire ; scan du QR code pour retrouver le projet à la maison | Questionnaire rempli |

## 8. Pour aller plus loin, selon le niveau

| Niveau | Activité |
|---|---|
| 11–13 ans | Changer les expressions des yeux et les couleurs, faire jouer une mélodie au buzzer |
| 13–15 ans | Régler la distance d'arrêt, robot qui fuit la lumière (capteur de lumière), alarme quand on le soulève (IMU) |
| 15 ans et plus | Lire le code, régler la correction de cap de l'IMU (proportionnelle), ajouter un servo pour incliner la caméra |

## 9. Documents à imprimer (logo en haut, QR code en bas)

1. **Fiche sécurité** (1 page, affichée à chaque poste)
2. **Plan de la carte** avec les repères à souder colorés par étape (rendu `kicad/render_top.png`)
3. **Fiche de montage** pas à pas avec photos
4. **Fiche de test** : moteurs, LED, buzzer, pare-chocs, IMU, capteur, charge
5. **Fiche défis** avec le barème
6. **Diplôme « J'ai construit mon robot »**, avec le logo et le QR code
7. **Questionnaire** de fin d'atelier

## 10. Après l'atelier

- Les robots restent à l'école (club robotique) ou repartent avec les élèves si l'école a acheté les kits.
- Le QR code sur la carte et sur les fiches mène au dépôt GitHub : code, plans, mises à jour.
- Photos et vidéos de l'atelier, avec l'accord écrit des parents, pour la page du projet et la
  [vidéo promo écoles](../videos/video_promo_fr.md#5-les-trois-versions-de-15-s).

## 11. Points à décider

- Âge exact et nombre d'élèves.
- Cartes déjà assemblées en CMS par JLCPCB (recommandé) ou montées par l'animateur.
- Programmation en blocs (plus simple) ou en code Arduino ; le firmware et ses réglages sont à écrire.
- Les robots restent à l'école ou partent avec les élèves (ce qui change le budget).
