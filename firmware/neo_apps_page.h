// neo_apps_page.h - the Apps page (French, English, Arabic), served by neo_apps.h at /neo/.
// It is plain HTML between the two NEOHTML markers: edit it here. To try it without a robot, copy the HTML into
// a file and open it with ?demo at the end of the address: it then answers with made-up values.
#pragma once

static const char NEO_APPS_PAGE[] = R"NEOHTML(<!DOCTYPE html>
<html lang="fr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1">
<title>NEO</title>
<style>
:root{--bg:#ececec;--card:#fff;--ink:#1d1d1d;--mute:#666;--yel:#ffd400;--red:#d92128;--green:#178a43;--blue:#1f6fd1}
*{box-sizing:border-box}
body{margin:0;font-family:system-ui,-apple-system,"Segoe UI",Roboto,"Noto Sans Arabic",Tahoma,sans-serif;background:var(--bg);color:var(--ink);-webkit-tap-highlight-color:transparent}
header{position:sticky;top:0;z-index:5;display:flex;align-items:center;gap:8px;padding:8px 12px;background:#1d1d1d;color:#fff;flex-wrap:wrap}
.logo{font-weight:800;font-size:20px;letter-spacing:1px;cursor:pointer}
.logo b{color:var(--yel)}
.pill{background:#333;border-radius:999px;padding:3px 10px;font-size:13px;white-space:nowrap}
.pill.bad{background:var(--red)}
.sp{flex:1}
.lang button{background:none;border:1px solid #555;color:#fff;border-radius:6px;padding:3px 7px;font-size:13px;margin-inline-start:3px}
.lang button.on{background:var(--yel);color:#000;border-color:var(--yel)}
main{padding:12px;max-width:900px;margin:0 auto 110px}
h1{font-size:20px;margin:8px 4px}
h2{margin:18px 4px 8px;font-size:16px}
h2 span{background:var(--yel);padding:1px 6px}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(155px,1fr));gap:10px}
.card{background:var(--card);border-radius:12px;padding:10px 12px;box-shadow:0 1px 2px #0002;cursor:pointer}
.card:active{transform:scale(.98)}
.card .n{font-size:12px;color:var(--mute)}.card .t{font-weight:700;margin:2px 0}.card .d{font-size:13px;color:var(--mute)}
.box{background:#fff;border-radius:12px;padding:12px;margin:10px 0}
.learn{font-size:14px;color:var(--mute)} .learn b{background:var(--yel);color:#000;padding:0 4px}
.row{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
.btn{border:0;border-radius:10px;padding:10px 14px;font-size:15px;font-weight:600;background:#1d1d1d;color:#fff;cursor:pointer}
.btn.y{background:var(--yel);color:#000}.btn.r{background:var(--red)}.btn.g{background:var(--green)}.btn.l{background:#ddd;color:#000}
.vals{display:grid;grid-template-columns:repeat(auto-fill,minmax(125px,1fr));gap:8px}
.val{background:#f4f4f4;border-radius:8px;padding:6px 8px}
.val .l{font-size:12px;color:var(--mute)}.val .v{font-size:20px;font-weight:700;font-variant-numeric:tabular-nums;direction:ltr;unicode-bidi:isolate}
[dir=rtl] .val .v{text-align:right}
.ctl{margin:8px 0}.ctl .l{font-size:14px;display:flex;justify-content:space-between}
input[type=range]{width:100%;accent-color:#1d1d1d}
select,input[type=number],input[type=text]{font-size:15px;padding:6px;border-radius:8px;border:1px solid #bbb}
.tg{display:flex;align-items:center;gap:8px;margin:6px 0;font-size:15px}
.tg input{width:22px;height:22px;accent-color:#1d1d1d}
#cam{width:100%;border-radius:10px;background:#111;aspect-ratio:4/3;object-fit:contain;display:block}
.joy{width:210px;height:210px;border-radius:50%;background:#d6d6d6;position:relative;touch-action:none;margin:8px auto;border:3px solid #bbb}
.knob{width:76px;height:76px;border-radius:50%;background:var(--yel);position:absolute;left:64px;top:64px;box-shadow:0 2px 4px #0004;pointer-events:none}
canvas{width:100%;background:#fafafa;border-radius:8px;display:block}
.note{background:var(--yel);padding:8px 10px;border-radius:8px;font-weight:600;margin:8px 0}
.help{font-size:14px;background:#f4f4f4;border-radius:8px;padding:8px 10px;white-space:pre-line}
table{border-collapse:collapse;width:100%}td,th{border-bottom:1px solid #ddd;padding:4px 6px;text-align:start;font-size:14px}
textarea{width:100%;height:170px;font-family:ui-monospace,monospace;font-size:15px;direction:ltr;text-align:left;border-radius:8px;border:1px solid #bbb;padding:8px}
.wgrid{display:grid;grid-template-columns:repeat(6,1fr);gap:4px;direction:ltr}
.wgrid div{aspect-ratio:1;border-radius:6px;background:#ddd;display:flex;align-items:center;justify-content:center;font-size:12px;cursor:pointer;font-weight:600}
.gal{display:grid;grid-template-columns:repeat(auto-fill,minmax(140px,1fr));gap:6px}.gal img{width:100%;border-radius:6px}
.sw{width:100%;height:50px;border-radius:8px;border:1px solid #ccc}
#stop{position:fixed;bottom:16px;inset-inline-end:16px;width:86px;height:86px;border-radius:50%;background:var(--red);color:#fff;font-weight:800;font-size:18px;border:4px solid #fff;box-shadow:0 2px 10px #0006;z-index:9;cursor:pointer}
#es{display:none;position:sticky;top:48px;z-index:4;background:var(--red);color:#fff;padding:10px 12px;font-weight:700;align-items:center;gap:10px}
#es .btn{background:#fff;color:var(--red)}
footer{text-align:center;font-size:12px;color:var(--mute);margin:28px 0}
a{color:var(--blue)}
</style>
</head>
<body>
<header>
  <div class="logo" id="home"><b>NEO</b></div>
  <span class="pill" id="bat">--</span>
  <span class="pill" id="conn">…</span>
  <span class="sp"></span>
  <span class="lang"><button data-l="fr">FR</button><button data-l="en">EN</button><button data-l="ar">عربي</button></span>
</header>
<div id="es"><span id="estext"></span><span class="sp"></span><button class="btn" id="release"></button></div>
<main id="main"></main>
<button id="stop">STOP</button>
<script>
"use strict";
const $ = s => document.querySelector(s);
const DEMO = location.protocol === 'file:' || location.search.includes('demo');
let lang = localStorage.getItem('neo-lang') || 'fr';
let S = {a: {}};          // last telemetry from NEO
let cur = null;           // app on screen
let updaters = [];        // functions called with each new telemetry
let logRows = [], logCols = [];

// ---------------------------------------------------------------- texts
const T = {
fr: {
 pick: "Choisis une appli", back: "← Applis", release: "Repartir", lost: "pas de liaison", demo: "démo",
 untested: "Programme tout neuf : pas encore testé sur un vrai robot. Tu fais partie des premiers testeurs !",
 learn: "Tu apprends", csv: "Télécharger le tableau (CSV)", estop: "ARRÊT D'URGENCE",
 cat5: "Jeux du labo", click: "Clic (USER2)", newgame: "Nouvelle partie", again: "Recommencer", sound: "bips", number: "nombre", clicks: "clics", score: "points", bits: "bits", was: "c'était",
 gen: "étape", alive: "cellules", joyp: "joie", round: "manche", hours: "heures", minutes: "minutes", iam: "adresse de NEO", find: "robot à chercher", hunt: "Chercher", hide: "Être le trésor", qrtext: "contenu",
 h_binquiz: "Lis le nombre en binaire sur l'écran, puis appuie autant de fois sur USER2 (ou le bouton). Attends 2,5 s : c'est ta réponse. 3 bonnes réponses de suite = un bit de plus.",
 h_binclock: "Un carré plein vaut 1, un vide vaut 0. Additionne les nombres écrits sous les carrés pleins.",
 h_life: "Une cellule vit avec 2 ou 3 voisines, naît avec 3, sinon elle meurt. Tout part de l'image de la caméra : souris !",
 h_cardsimon: "NEO montre des couleurs. Répète-les en montrant des cartes rouge, verte, bleue et jaune à la caméra, une par une. Enlève la carte entre deux.",
 h_treasure: "Un robot est le trésor : ouvre cette appli dessus, lis son adresse et cache-le. Sur un autre robot, tape cette adresse (6 caractères) : lumières et bips s'accélèrent quand tu t'approches. Un téléphone sur le même Wi-Fi peut aussi être le trésor.",
 h_wifihunt: "Conduis NEO ou porte-le : plus il est près de la box Wi-Fi, plus les bips sont rapides.",
 h_pet: "Appuie sur USER2 (ou le bouton) pour le caresser. Trop de caresses = fâché. Dans le noir, il dort.",
 v_hot: "BRÛLANT", v_warm: "chaud", v_cool: "tiède", v_cold: "froid", v_ask: "à toi", v_right: "juste", v_wrong: "faux", v_watch: "regarde bien", v_yourturn: "à toi : les cartes !",
 v_happy: "content", v_normal: "normal", v_angry: "fâché", v_sad: "triste", v_love: "amoureux", v_sleepy: "endormi", v_treasure: "je suis le trésor", v_lost: "je ne l'entends pas", v_sixletters: "il faut 6 caractères",
 v_dark: "trop sombre", v_white: "blanc", v_grey: "gris", v_orange: "orange", v_pink: "rose", v_cyan: "cyan", v_purple: "violet",
 cat0: "Pilotage et télémétrie", cat1: "Labo de mesure", cat2: "Comportements autonomes", cat3: "Sécurité et surveillance", cat4: "Programmation",
 note_nosensor: "Pas de capteur de distance détecté (VL53L0X ou HC-SR04P). Cette appli en a besoin.",
 note_wheelsup: "Roues en l'air ! Pose NEO sur une boîte avant de faire tourner les moteurs.",
 note_nogyro: "Le gyroscope (GY-521) n'est pas prêt : laisse NEO immobile une seconde, ou vérifie qu'il est branché.",
 note_nocam: "La caméra ne répond pas. Vérifie sa nappe, puis redémarre NEO.",
 es_bumper: "pare-chocs touché", es_tilt: "NEO penche trop", es_phone: "STOP du téléphone", es_button: "bouton appuyé", es_battery: "batterie trop faible", es_lift: "NEO soulevé", es_link: "téléphone déconnecté",
 max: "Vitesse max", res: "Image", qvga: "QVGA 320×240 (fluide)", vga: "VGA 640×480 (net)", speed: "Vitesse", go: "Départ", halt: "Arrêt", reset: "Remettre à zéro", clear: "Effacer",
 zero: "Cap à zéro", cal: "Calibrer le gyroscope (NEO immobile)", level0: "Ce sol est plat", page: "Écran", p0: "Batterie", p1: "Wi-Fi", p2: "Distance", p3: "Système", auto: "Défilement automatique",
 head: "Phares", hazard: "Feux de détresse", phone: "STOP (téléphone)", rt: "Temps de réaction", best: "Record", n: "Essais", cause: "Cause", state: "État",
 mean: "Moyenne", sd: "Écart-type", min: "Min", maxv: "Max", lost_pct: "Mesures perdues", sensor: "Capteur", nmes: "Mesures",
 int: "Intervalle", light: "Lumière", level: "De niveau ?", beep: "Bip quand c'est plat", pitch: "Avant / arrière", roll: "Côté", heading: "Cap", gyro: "Rotation",
 rssi: "Signal", avg: "Signal moyen", phones: "Téléphones",
 wheel: "Roue", w0: "Avant gauche", w1: "Avant droite", w2: "Arrière gauche", w3: "Arrière droite", w4: "Les 4",
 tfwd: "Tourner en avant", trev: "Tourner en arrière", inv: "Inverser le sens (cette roue)", ramp: "Rampe 0 → 100 %", seen: "Elle tourne !",
 duty: "Puissance", dead: "Zone morte", invd: "Sens inversé", vsys: "Tension du rail", save: "Garder cet étalonnage", calsp: "Étalonnage (à 100 %)",
 load: "Charge", l0: "Rien", l1: "Lumières", l2: "Moteurs (roues en l'air)", elapsed: "Durée", volts: "Tension", pct: "Charge",
 dstop: "Distance d'arrêt", dl: "Libre à gauche", dr: "Libre à droite", turns: "Virages", target: "Cible", err: "Écart",
 corr: "Correction par gyroscope", kp: "Gain Kp", secs: "Durée", final: "Écart final", angle: "Angle", doturn: "Tourner", square: "Carré", side: "Côté (cm)",
 asked: "Demandé", got: "Obtenu", turned: "Tourné", step: "Pas", progress: "Avancement", set: "Distance à garder", out: "Commande moteur",
 thr: "Seuil (0 = automatique)", dark: "Ligne foncée sur sol clair", flip: "Inverser la direction", cx: "Position de la ligne", fps: "Images / s",
 col: "Couleur vue", motion: "Mouvement", hue: "Teinte", sat: "Saturation", bright: "Luminosité",
 arm: "Armer", disarm: "Désarmer", sens: "Sensibilité (% de l'image)", dchange: "Changement de distance (cm)", usecam: "Utiliser la caméra", usedist: "Utiliser la distance",
 alarms: "Alarmes", why: "Déclenchée par", photos: "Photos", photonow: "Photo maintenant", g: "Accélération", tilt: "Inclinaison", armed: "Armé", alarm: "Alarme",
 bumps: "Chocs", next: "Prochaine photo", rec: "Enregistrer", play: "Rejouer", len: "Durée enregistrée", enderr: "Écart de cap à la fin",
 norders: "Nombre d'ordres", send: "Envoyer", run: "Lancer", line: "Ligne", order: "Ordre", material: "Matière", ruler: "Règle (cm)", add: "Ajouter la mesure", rerr: "Erreur",
 distance: "Distance", battery: "Batterie", time: "temps (s)", results: "Résultats", left: "gauche", right: "droite",
 leg_lights: "Sur le robot : clignotants orange, freins rouges, phares blancs, feu de recul blanc.",
 leg_colors: "Rouge = stop · Vert = avance · Bleu = tourne à droite · Jaune = tourne à gauche",
 h_wifimap: "Porte NEO (ou conduis-le) de case en case. Sur chaque case, attends que la valeur se stabilise, puis touche la case : NEO note la force du signal qu'il reçoit de la box Wi-Fi.",
 h_speed: "Pose NEO à 1,5 m d'un mur, face au mur, puis Départ. La pente de la courbe distance/temps donne la vitesse.",
 h_radar: "Pose NEO au milieu de la pièce. Il tourne sur place et mesure la distance tous les quelques degrés.",
 h_line: "Colle un ruban noir de 2 cm sur un sol clair. Pose NEO dessus.",
 h_guard: "Après « Armer », tu as 10 s pour t'éloigner.",
 h_lift: "Arme l'alarme, puis essaie de soulever NEO. Le bouton USER2 du robot l'arrête aussi.",
 h_mission: "Un ordre par ligne :\nAVANCE 50 (cm)   RECULE 20\nGAUCHE 90 (degrés)   DROITE 45\nATTENDS 1.5 (secondes)   VITESSE 60 (%)   BIP\nLes distances viennent de l'étalonnage du test de vitesse (appli 11).",
 v_idle: "prêt", v_run: "en marche", v_done: "terminé", v_stopped: "arrêté", v_ramp: "rampe", v_test: "test", v_go: "avance", v_back: "recule", v_look: "regarde",
 v_turn: "tourne", v_off: "désarmé", v_arming: "armement…", v_armed: "armé", v_alarm: "ALARME", v_rec: "enregistre", v_play: "rejoue", v_fail: "erreur", v_stop: "stop",
 v_red: "rouge", v_green: "vert", v_blue: "bleu", v_yellow: "jaune", v_none: "aucune", v_dist: "la distance", v_cam: "la caméra", v_true: "oui", v_false: "non",
 v_phone: "téléphone", v_bumper: "pare-chocs", v_button: "bouton", v_unknown: "ordre inconnu", v_number: "il manque le nombre", v_toolong: "trop long (60 ordres max)", v_nogyro: "il faut le gyroscope", lastrun: "Dernier essai",
 v_empty: "programme vide", v_obstacle: "obstacle devant", "v_": "—"
},
en: {
 pick: "Choose an app", back: "← Apps", release: "Release", lost: "no link", demo: "demo",
 untested: "Brand-new program: not yet tested on a real robot. You are one of the first testers!",
 learn: "You learn", csv: "Download the table (CSV)", estop: "EMERGENCY STOP",
 cat5: "Lab games", click: "Click (USER2)", newgame: "New game", again: "Start again", sound: "beeps", number: "number", clicks: "clicks", score: "score", bits: "bits", was: "it was",
 gen: "step", alive: "cells", joyp: "joy", round: "round", hours: "hours", minutes: "minutes", iam: "NEO's address", find: "robot to find", hunt: "Hunt", hide: "Be the treasure", qrtext: "content",
 h_binquiz: "Read the binary number on the screen, then press USER2 (or the button) that many times. Wait 2.5 s: that is your answer. 3 right in a row = one more bit.",
 h_binclock: "A filled box is 1, an empty one is 0. Add the numbers written under the filled boxes.",
 h_life: "A cell lives with 2 or 3 neighbours, is born with 3, and dies otherwise. It all starts from the camera picture: smile!",
 h_cardsimon: "NEO shows colours. Repeat them by holding red, green, blue and yellow cards up to the camera, one by one. Take the card away in between.",
 h_treasure: "One robot is the treasure: open this app on it, read its address and hide it. On another robot, type that address (6 characters): lights and beeps get faster as you get closer. A phone on the same Wi-Fi can be the treasure too.",
 h_wifihunt: "Drive NEO or carry it: the closer to the Wi-Fi router, the faster the beeps.",
 h_pet: "Press USER2 (or the button) to pat it. Too many pats = cross. In the dark it sleeps.",
 v_hot: "HOT", v_warm: "warm", v_cool: "cool", v_cold: "cold", v_ask: "your turn", v_right: "right", v_wrong: "wrong", v_watch: "watch me", v_yourturn: "your turn: cards!",
 v_happy: "happy", v_normal: "normal", v_angry: "cross", v_sad: "sad", v_love: "in love", v_sleepy: "asleep", v_treasure: "I am the treasure", v_lost: "can't hear it", v_sixletters: "6 characters, please",
 v_dark: "too dark", v_white: "white", v_grey: "grey", v_orange: "orange", v_pink: "pink", v_cyan: "cyan", v_purple: "purple",
 cat0: "Control and telemetry", cat1: "Measurement lab", cat2: "Autonomous behavior", cat3: "Security and monitoring", cat4: "Programming",
 note_nosensor: "No distance sensor found (VL53L0X or HC-SR04P). This app needs one.",
 note_wheelsup: "Wheels in the air! Put NEO on a box before you spin the motors.",
 note_nogyro: "The gyroscope (GY-521) is not ready: keep NEO still for a second, or check that it is plugged in.",
 note_nocam: "The camera does not answer. Check its ribbon cable, then restart NEO.",
 es_bumper: "bumper hit", es_tilt: "NEO is tilted too far", es_phone: "phone STOP", es_button: "button pressed", es_battery: "battery too low", es_lift: "NEO lifted", es_link: "phone disconnected",
 max: "Top speed", res: "Picture", qvga: "QVGA 320×240 (smooth)", vga: "VGA 640×480 (sharp)", speed: "Speed", go: "Start", halt: "Stop", reset: "Reset", clear: "Clear",
 zero: "Heading to zero", cal: "Calibrate the gyroscope (NEO still)", level0: "This floor is flat", page: "Screen", p0: "Battery", p1: "Wi-Fi", p2: "Distance", p3: "System", auto: "Auto cycle",
 head: "Headlights", hazard: "Hazard lights", phone: "STOP (phone)", rt: "Reaction time", best: "Record", n: "Tries", cause: "Cause", state: "State",
 mean: "Mean", sd: "Std deviation", min: "Min", maxv: "Max", lost_pct: "Lost readings", sensor: "Sensor", nmes: "Readings",
 int: "Interval", light: "Light", level: "Level?", beep: "Beep when level", pitch: "Front / back", roll: "Side", heading: "Heading", gyro: "Rotation",
 rssi: "Signal", avg: "Average signal", phones: "Phones",
 wheel: "Wheel", w0: "Front left", w1: "Front right", w2: "Rear left", w3: "Rear right", w4: "All 4",
 tfwd: "Spin forward", trev: "Spin backward", inv: "Reverse direction (this wheel)", ramp: "Ramp 0 → 100 %", seen: "It's turning!",
 duty: "Power", dead: "Dead zone", invd: "Reversed", vsys: "Rail voltage", save: "Keep this calibration", calsp: "Calibration (at 100 %)",
 load: "Load", l0: "Nothing", l1: "Lights", l2: "Motors (wheels in the air)", elapsed: "Elapsed", volts: "Voltage", pct: "Charge",
 dstop: "Stop distance", dl: "Free on the left", dr: "Free on the right", turns: "Turns", target: "Target", err: "Error",
 corr: "Gyroscope correction", kp: "Gain Kp", secs: "Duration", final: "Final error", angle: "Angle", doturn: "Turn", square: "Square", side: "Side (cm)",
 asked: "Asked", got: "Got", turned: "Turned", step: "Step", progress: "Progress", set: "Distance to keep", out: "Motor command",
 thr: "Threshold (0 = automatic)", dark: "Dark line on a light floor", flip: "Reverse steering", cx: "Line position", fps: "Frames / s",
 col: "Color seen", motion: "Motion", hue: "Hue", sat: "Saturation", bright: "Brightness",
 arm: "Arm", disarm: "Disarm", sens: "Sensitivity (% of the picture)", dchange: "Distance change (cm)", usecam: "Use the camera", usedist: "Use the distance",
 alarms: "Alarms", why: "Triggered by", photos: "Photos", photonow: "Photo now", g: "Acceleration", tilt: "Tilt", armed: "Armed", alarm: "Alarm",
 bumps: "Hits", next: "Next photo", rec: "Record", play: "Replay", len: "Recorded time", enderr: "Heading error at the end",
 norders: "Number of orders", send: "Send", run: "Run", line: "Line", order: "Order", material: "Material", ruler: "Ruler (cm)", add: "Add the reading", rerr: "Error",
 distance: "Distance", battery: "Battery", time: "time (s)", results: "Results", left: "left", right: "right",
 leg_lights: "On the robot: amber turn signals, red brake lights, white headlights, white reversing light.",
 leg_colors: "Red = stop · Green = go · Blue = turn right · Yellow = turn left",
 h_wifimap: "Carry NEO (or drive it) from square to square. On each square, wait for the value to settle, then tap the square: NEO notes how strong the signal from the Wi-Fi box is.",
 h_speed: "Place NEO 1.5 m from a wall, facing it, then Start. The slope of the distance/time line is the speed.",
 h_radar: "Place NEO in the middle of the room. It turns on the spot and measures the distance every few degrees.",
 h_line: "Stick a 2 cm black tape on a light floor. Put NEO on it.",
 h_guard: "After \"Arm\", you have 10 s to walk away.",
 h_lift: "Arm the alarm, then try to lift NEO. The robot's USER2 button stops it too.",
 h_mission: "One order per line:\nF 50 (cm forward)   B 20 (back)\nL 90 (degrees left)   R 45 (right)\nW 1.5 (wait, seconds)   S 60 (speed %)   BEEP\nDistances come from the speed test calibration (app 11).",
 v_idle: "ready", v_run: "running", v_done: "done", v_stopped: "stopped", v_ramp: "ramp", v_test: "test", v_go: "going", v_back: "backing", v_look: "looking",
 v_turn: "turning", v_off: "disarmed", v_arming: "arming…", v_armed: "armed", v_alarm: "ALARM", v_rec: "recording", v_play: "replaying", v_fail: "error", v_stop: "stop",
 v_red: "red", v_green: "green", v_blue: "blue", v_yellow: "yellow", v_none: "none", v_dist: "distance", v_cam: "camera", v_true: "yes", v_false: "no",
 v_phone: "phone", v_bumper: "bumper", v_button: "button", v_unknown: "unknown order", v_number: "number missing", v_toolong: "too long (60 orders max)", v_nogyro: "needs the gyroscope", lastrun: "Last run",
 v_empty: "empty program", v_obstacle: "obstacle ahead", "v_": "—"
},
ar: {
 pick: "اختر تطبيقا", back: "→ التطبيقات", release: "انطلق من جديد", lost: "لا اتصال", demo: "تجربة",
 untested: "برنامج جديد تماما: لم يجرب بعد على روبوت حقيقي. أنت من أوائل المجربين!",
 learn: "تتعلم", csv: "تنزيل الجدول (CSV)", estop: "توقف طارئ",
 cat5: "ألعاب المختبر", click: "نقرة (USER2)", newgame: "لعبة جديدة", again: "من جديد", sound: "صفير", number: "العدد", clicks: "النقرات", score: "النقاط", bits: "البتات", was: "كان",
 gen: "الخطوة", alive: "الخلايا", joyp: "الفرح", round: "الجولة", hours: "الساعات", minutes: "الدقائق", iam: "عنوان NEO", find: "الروبوت المطلوب", hunt: "ابحث", hide: "كن الكنز", qrtext: "المحتوى",
 h_binquiz: "اقرأ العدد الثنائي على الشاشة ثم اضغط USER2 (أو الزر) بعدده. انتظر 2.5 ثانية: هذا جوابك. 3 إجابات صحيحة متتالية = بت إضافي.",
 h_binclock: "المربع الممتلئ يساوي 1 والفارغ 0. اجمع الأعداد المكتوبة تحت المربعات الممتلئة.",
 h_life: "تعيش الخلية بجارتين أو ثلاث، وتولد بثلاث، وإلا تموت. تبدأ اللعبة من صورة الكاميرا: ابتسم!",
 h_cardsimon: "يعرض NEO ألوانا. كررها بإظهار بطاقات حمراء وخضراء وزرقاء وصفراء للكاميرا واحدة تلو الأخرى. أبعد البطاقة بين كل اثنتين.",
 h_treasure: "روبوت واحد هو الكنز: افتح عليه هذا التطبيق واقرأ عنوانه ثم أخفه. على روبوت آخر اكتب ذلك العنوان (6 رموز): تتسارع الأضواء والصفير كلما اقتربت. يمكن لهاتف على نفس الواي فاي أن يكون الكنز أيضا.",
 h_wifihunt: "قد NEO أو احمله: كلما اقترب من جهاز الواي فاي تسارع الصفير.",
 h_pet: "اضغط USER2 (أو الزر) لتداعبه. كثرة المداعبة = غضب. في الظلام ينام.",
 v_hot: "ساخن جدا", v_warm: "دافئ", v_cool: "فاتر", v_cold: "بارد", v_ask: "دورك", v_right: "صحيح", v_wrong: "خطأ", v_watch: "شاهد جيدا", v_yourturn: "دورك: البطاقات!",
 v_happy: "سعيد", v_normal: "عادي", v_angry: "غاضب", v_sad: "حزين", v_love: "محب", v_sleepy: "نائم", v_treasure: "أنا الكنز", v_lost: "لا أسمعه", v_sixletters: "يلزم 6 رموز",
 v_dark: "مظلم جدا", v_white: "أبيض", v_grey: "رمادي", v_orange: "برتقالي", v_pink: "وردي", v_cyan: "سماوي", v_purple: "بنفسجي",
 cat0: "القيادة والقياس عن بعد", cat1: "مختبر القياس", cat2: "سلوك ذاتي", cat3: "الأمن والمراقبة", cat4: "البرمجة",
 note_nosensor: "لم يُعثر على حساس مسافة (VL53L0X أو HC-SR04P). هذا التطبيق يحتاج إليه.",
 note_wheelsup: "العجلات في الهواء! ضع NEO على علبة قبل تشغيل المحركات.",
 note_nogyro: "الجيروسكوب (GY-521) غير جاهز: اترك NEO ثابتا لثانية، أو تحقق من توصيله.",
 note_nocam: "الكاميرا لا تستجيب. تحقق من شريطها ثم أعد تشغيل NEO.",
 es_bumper: "اصطدام بالمصد", es_tilt: "NEO مائل أكثر من اللازم", es_phone: "توقف من الهاتف", es_button: "ضغط على زر", es_battery: "البطارية ضعيفة جدا", es_lift: "رُفع NEO", es_link: "انقطع الاتصال بالهاتف",
 max: "السرعة القصوى", res: "الصورة", qvga: "QVGA 320×240 (سلسة)", vga: "VGA 640×480 (واضحة)", speed: "السرعة", go: "انطلاق", halt: "توقف", reset: "تصفير", clear: "مسح",
 zero: "الاتجاه إلى الصفر", cal: "معايرة الجيروسكوب (NEO ثابت)", level0: "هذه الأرض مستوية", page: "الشاشة", p0: "البطارية", p1: "Wi-Fi", p2: "المسافة", p3: "النظام", auto: "تمرير تلقائي",
 head: "المصابيح الأمامية", hazard: "أضواء التحذير", phone: "توقف (الهاتف)", rt: "زمن رد الفعل", best: "الرقم القياسي", n: "المحاولات", cause: "السبب", state: "الحالة",
 mean: "المتوسط", sd: "الانحراف المعياري", min: "الأدنى", maxv: "الأقصى", lost_pct: "قياسات ضائعة", sensor: "الحساس", nmes: "القياسات",
 int: "الفاصل الزمني", light: "الضوء", level: "مستو؟", beep: "صفارة عند الاستواء", pitch: "أمام / خلف", roll: "جانب", heading: "الاتجاه", gyro: "الدوران",
 rssi: "الإشارة", avg: "متوسط الإشارة", phones: "الهواتف",
 wheel: "العجلة", w0: "أمامية يسرى", w1: "أمامية يمنى", w2: "خلفية يسرى", w3: "خلفية يمنى", w4: "الأربع",
 tfwd: "دوران إلى الأمام", trev: "دوران إلى الخلف", inv: "عكس الاتجاه (هذه العجلة)", ramp: "تدرج 0 ← 100 %", seen: "إنها تدور!",
 duty: "القدرة", dead: "المنطقة الميتة", invd: "معكوس", vsys: "جهد خط التغذية", save: "احفظ هذه المعايرة", calsp: "المعايرة (عند 100 %)",
 load: "الحمل", l0: "لا شيء", l1: "الأضواء", l2: "المحركات (العجلات في الهواء)", elapsed: "المدة", volts: "الجهد", pct: "الشحن",
 dstop: "مسافة التوقف", dl: "فراغ على اليسار", dr: "فراغ على اليمين", turns: "الالتفافات", target: "الهدف", err: "الفرق",
 corr: "تصحيح بالجيروسكوب", kp: "الكسب Kp", secs: "المدة", final: "الفرق النهائي", angle: "الزاوية", doturn: "استدر", square: "مربع", side: "الضلع (سم)",
 asked: "المطلوب", got: "المحقق", turned: "تمت الاستدارة", step: "الخطوة", progress: "التقدم", set: "المسافة المحافظ عليها", out: "أمر المحرك",
 thr: "العتبة (0 = تلقائي)", dark: "خط داكن على أرض فاتحة", flip: "عكس التوجيه", cx: "موضع الخط", fps: "صور / ث",
 col: "اللون المرئي", motion: "الحركة", hue: "الصبغة", sat: "التشبع", bright: "السطوع",
 arm: "تفعيل", disarm: "إلغاء التفعيل", sens: "الحساسية (% من الصورة)", dchange: "تغير المسافة (سم)", usecam: "استعمال الكاميرا", usedist: "استعمال المسافة",
 alarms: "الإنذارات", why: "سبب الإنذار", photos: "الصور", photonow: "صورة الآن", g: "التسارع", tilt: "الميل", armed: "مفعل", alarm: "إنذار",
 bumps: "الاصطدامات", next: "الصورة التالية", rec: "تسجيل", play: "إعادة التشغيل", len: "المدة المسجلة", enderr: "فرق الاتجاه في النهاية",
 norders: "عدد الأوامر", send: "إرسال", run: "تشغيل", line: "السطر", order: "الأمر", material: "المادة", ruler: "المسطرة (سم)", add: "أضف القياس", rerr: "الخطأ",
 distance: "المسافة", battery: "البطارية", time: "الزمن (ث)", results: "النتائج", left: "يسار", right: "يمين",
 leg_lights: "على الروبوت: إشارات برتقالية، مصابيح فرامل حمراء، مصابيح أمامية بيضاء، ضوء رجوع أبيض.",
 leg_colors: "أحمر = توقف · أخضر = تقدم · أزرق = استدر يمينا · أصفر = استدر يسارا",
 h_wifimap: "احمل NEO (أو قده) من مربع إلى مربع. في كل مربع انتظر حتى تستقر القيمة ثم المس المربع: يسجل NEO قوة الإشارة التي يستقبلها من جهاز Wi-Fi.",
 h_speed: "ضع NEO على بعد 1.5 م من جدار ومواجها له، ثم انطلاق. ميل منحنى المسافة/الزمن هو السرعة.",
 h_radar: "ضع NEO في وسط الغرفة. يدور في مكانه ويقيس المسافة كل بضع درجات.",
 h_line: "الصق شريطا أسود عرضه 2 سم على أرض فاتحة. ضع NEO فوقه.",
 h_guard: "بعد «تفعيل» لديك 10 ثوان للابتعاد.",
 h_lift: "فعّل الإنذار ثم حاول رفع NEO. زر USER2 على الروبوت يوقفه أيضا.",
 h_mission: "أمر واحد في كل سطر (بالحروف اللاتينية):\nF 50 (تقدم بالسم)   B 20 (رجوع)\nL 90 (يسارا بالدرجات)   R 45 (يمينا)\nW 1.5 (انتظر بالثواني)   S 60 (السرعة %)   BEEP\nالمسافات تأتي من معايرة اختبار السرعة (التطبيق 11).",
 v_idle: "جاهز", v_run: "يعمل", v_done: "انتهى", v_stopped: "متوقف", v_ramp: "تدرج", v_test: "اختبار", v_go: "يتقدم", v_back: "يرجع", v_look: "ينظر",
 v_turn: "يستدير", v_off: "غير مفعل", v_arming: "جار التفعيل…", v_armed: "مفعل", v_alarm: "إنذار", v_rec: "يسجل", v_play: "يعيد", v_fail: "خطأ", v_stop: "توقف",
 v_red: "أحمر", v_green: "أخضر", v_blue: "أزرق", v_yellow: "أصفر", v_none: "لا شيء", v_dist: "المسافة", v_cam: "الكاميرا", v_true: "نعم", v_false: "لا",
 v_phone: "الهاتف", v_bumper: "المصد", v_button: "زر", v_unknown: "أمر غير معروف", v_number: "الرقم ناقص", v_toolong: "طويل جدا (60 أمرا كحد أقصى)", v_nogyro: "يحتاج إلى الجيروسكوب", lastrun: "آخر اختبار",
 v_empty: "برنامج فارغ", v_obstacle: "عائق أمامي", "v_": "—"
}};
function t(k) { const d = T[lang]; return (d && d[k] !== undefined) ? d[k] : (T.fr[k] !== undefined ? T.fr[k] : k); }

// ---------------------------------------------------------------- apps
// Each app: id, number, category, name / what it does / what you learn (fr, en, ar), widgets.
const SL = (k, min, max, def, unit, l, step) => ({t: 'sl', k, min, max, def, unit, l: l || k, step: step || 1});
const BT = (k, v, l, c) => ({t: 'bt', k, v, l, c: c || ''});
const TG = (k, def, l) => ({t: 'tg', k, def, l});
const SE = (k, opts, def, l) => ({t: 'se', k, opts, def, l});
const V = (p, l, u, d, tr) => ({t: 'v', p, l, u: u || '', d: d === undefined ? 0 : d, tr});
const CH = (x, ys, ls, ylab) => ({t: 'ch', x, ys, ls, ylab});
const HELP = k => ({t: 'help', k});
const RES = (key, eq, cols) => ({t: 'res', key, eq, cols});
const ROW = (...w) => ({t: 'row', w});
const GO = ROW(BT('go', '', 'go', 'g'), BT('halt', '', 'halt', 'r'));

const APPS = [
 {id: 'drive', n: 1, c: 0, cam: 1, joy: 1, tx: {
   fr: ["Pilotage vidéo", "Conduis NEO depuis le téléphone en regardant la caméra.", "serveur web, flux vidéo, temps de latence"],
   en: ["Video driving", "Drive NEO from the phone while watching its camera.", "web server, video streaming, latency"],
   ar: ["القيادة بالفيديو", "قد NEO من الهاتف وأنت تشاهد الكاميرا.", "خادم الويب، بث الفيديو، زمن التأخير"]},
  ui: [SL('max', 20, 100, 70, '%'), V('mm', 'distance', 'mm'), V('ml', 'left', '%'), V('mr', 'right', '%')]},
 {id: 'telemetry', n: 2, c: 0, tx: {
   fr: ["Tableau de bord", "Tous les capteurs en direct : batterie, distance, angles, lumière, Wi-Fi.", "lire un capteur, les unités"],
   en: ["Telemetry dashboard", "Every sensor live: battery, distance, angles, light, Wi-Fi.", "reading sensors, units"],
   ar: ["لوحة القياس", "كل الحساسات مباشرة: البطارية، المسافة، الزوايا، الضوء، Wi-Fi.", "قراءة الحساسات، الوحدات"]},
  ui: [{t: 'vals', list: [V('bat', 'battery', 'V', 2), V('pct', 'pct', '%'), V('vsys', 'vsys', 'V', 2), V('mm', 'distance', 'mm'), V('rs', 'sensor'),
        V('p', 'pitch', '°', 1), V('r', 'roll', '°', 1), V('h', 'heading', '°', 0), V('gz', 'gyro', '°/s', 0), V('g', 'g', 'g', 2),
        V('lux', 'light', '%'), V('rssi', 'rssi', 'dBm'), V('bump', 'bumps'), V('a.ax', 'ax', 'g', 2), V('a.ay', 'ay', 'g', 2), V('a.az', 'az', 'g', 2)]},
       ROW(BT('zero', '', 'zero', 'l'), BT('level', '', 'level0', 'l'), BT('clear', '', 'clear', 'l')),
       CH(0, [1], ['distance'], 'mm'), CH(0, [2, 3], ['pitch', 'roll'], '°'), {t: 'csv'}]},
 {id: 'status', n: 3, c: 0, tx: {
   fr: ["Écrans d'état", "Les yeux de NEO affichent batterie, adresse, distance et système.", "le bus I²C, afficher des données"],
   en: ["Status screens", "NEO's eyes show battery, address, distance and system.", "the I²C bus, displaying data"],
   ar: ["شاشات الحالة", "تعرض عينا NEO البطارية والعنوان والمسافة والنظام.", "ناقل I²C، عرض البيانات"]},
  ui: [SE('page', [['0', 'p0'], ['1', 'p1'], ['2', 'p2'], ['3', 'p3']], '0'), TG('auto', 1, 'auto')]},
 {id: 'lights', n: 4, c: 0, joy: 1, tx: {
   fr: ["Feux de voiture", "Clignotants, freins, phares et feu de recul sur les anneaux lumineux.", "machine à états"],
   en: ["Car lights", "Turn signals, brakes, headlights and reversing light on the LED rings.", "state machine"],
   ar: ["أضواء السيارة", "إشارات الانعطاف والفرامل والمصابيح وضوء الرجوع على حلقات الضوء.", "آلة الحالات"]},
  ui: [HELP('leg_lights'), TG('head', 1, 'head'), TG('hazard', 0, 'hazard')]},
 {id: 'estop', n: 5, c: 0, tx: {
   fr: ["Arrêt d'urgence", "NEO roule ; un pare-chocs, un bouton ou le téléphone le coupent. Mesure le temps de réaction.", "sécurité, interruptions, temps de réaction"],
   en: ["Emergency stop", "NEO drives; a bumper, a button or the phone cuts it. Measures the reaction time.", "safety cut-out, interrupts, reaction time"],
   ar: ["التوقف الطارئ", "يسير NEO؛ المصد أو الزر أو الهاتف يوقفه. يقيس زمن رد الفعل.", "قطع الأمان، المقاطعات، زمن رد الفعل"]},
  ui: [SL('speed', 20, 80, 35, '%'), ROW(BT('go', '', 'go', 'g'), BT('phone', '', 'phone', 'r'), BT('reset', '', 'reset', 'l')),
       {t: 'vals', list: [V('a.st', 'state', '', 0, 1), V('a.rt', 'rt', 'ms', 1), V('a.best', 'best', 'ms', 1), V('a.n', 'n'), V('a.cause', 'cause', '', 0, 1)]}]},
 {id: 'distlab', n: 6, c: 1, tx: {
   fr: ["Test du capteur de distance", "Compare le capteur à une règle sur du bois, du tissu noir, du verre, de la mousse.", "exactitude et précision, limites d'un capteur"],
   en: ["Distance sensor test", "Compare the sensor with a ruler on wood, black cloth, glass, foam.", "accuracy vs precision, sensor limits"],
   ar: ["اختبار حساس المسافة", "قارن الحساس بالمسطرة على الخشب والقماش الأسود والزجاج والإسفنج.", "الدقة والضبط، حدود الحساس"]},
  ui: [{t: 'vals', list: [V('mm', 'distance', 'mm'), V('a.mean', 'mean', 'mm', 1), V('a.sd', 'sd', 'mm', 1), V('a.min', 'min', 'mm'), V('a.max', 'maxv', 'mm'),
        V('a.n', 'nmes'), V('a.lost', 'lost_pct', '%'), V('a.sensor', 'sensor')]}, ROW(BT('reset', '', 'reset', 'l')), {t: 'ruler'}]},
 {id: 'lightlog', n: 7, c: 1, tx: {
   fr: ["Enregistreur de lumière", "Mesure la lumière à intervalles réguliers et trace la courbe.", "analogique → numérique"],
   en: ["Light logger", "Records the light level at regular intervals and plots it.", "analog to digital"],
   ar: ["مسجل الضوء", "يقيس الضوء على فترات منتظمة ويرسم المنحنى.", "من التماثلي إلى الرقمي"]},
  ui: [SL('int', 1, 60, 2, 's'), {t: 'vals', list: [V('lux', 'light', '%'), V('a.n', 'nmes')]}, ROW(BT('clear', '', 'clear', 'l')), CH(0, [1], ['light'], '%'), {t: 'csv'}]},
 {id: 'incline', n: 8, c: 1, tx: {
   fr: ["Inclinomètre", "Mesure une pente en degrés, comme un niveau à bulle.", "accéléromètre, gravité"],
   en: ["Inclinometer", "Measures a slope in degrees, like a spirit level.", "accelerometer, gravity"],
   ar: ["مقياس الميل", "يقيس الانحدار بالدرجات مثل ميزان الماء.", "مقياس التسارع، الجاذبية"]},
  ui: [{t: 'bubble'}, {t: 'vals', list: [V('p', 'pitch', '°', 1), V('r', 'roll', '°', 1), V('a.level', 'level', '', 0, 1)]},
       ROW(BT('zero', '', 'level0', 'l')), TG('beep', 1, 'beep')]},
 {id: 'wifimap', n: 9, c: 1, tx: {
   fr: ["Carte du Wi-Fi", "Dessine la carte du signal Wi-Fi que NEO reçoit dans la pièce.", "ondes radio, les murs qui les bloquent"],
   en: ["Wi-Fi signal map", "Draws a map of the Wi-Fi signal NEO receives in the room.", "radio waves, walls that block them"],
   ar: ["خريطة Wi-Fi", "ترسم خريطة إشارة Wi-Fi التي يستقبلها NEO في الغرفة.", "الموجات اللاسلكية، الجدران التي تحجبها"]},
  ui: [HELP('h_wifimap'), {t: 'vals', list: [V('rssi', 'rssi', 'dBm'), V('a.avg', 'avg', 'dBm', 0)]}, {t: 'wgrid'}, ROW(BT('clear', '', 'clear', 'l')), {t: 'csv'}]},
 {id: 'motors', n: 10, c: 1, tx: {
   fr: ["Banc d'essai moteurs", "Teste chaque roue, règle son sens et trouve sa zone morte.", "courbe de réponse d'un moteur"],
   en: ["Motor test bench", "Tests each wheel, sets its direction and finds its dead zone.", "motor response curve"],
   ar: ["منصة اختبار المحركات", "تختبر كل عجلة وتضبط اتجاهها وتجد منطقتها الميتة.", "منحنى استجابة المحرك"]},
  ui: [SE('sel', [['0', 'w0'], ['1', 'w1'], ['2', 'w2'], ['3', 'w3'], ['4', 'w4']], '4', 'wheel'),
       ROW(BT('test', 'fwd', 'tfwd', 'g'), BT('test', 'rev', 'trev', 'g'), BT('inv', '', 'inv', 'l')),
       ROW(BT('ramp', '', 'ramp', 'y'), BT('seen', '', 'seen', 'g'), BT('halt', '', 'halt', 'r')),
       {t: 'vals', list: [V('a.st', 'state', '', 0, 1), V('a.duty', 'duty', '%'), V('vsys', 'vsys', 'V', 2)]}, {t: 'wheels'},
       CH(0, [1], ['vsys'], 'V', 'duty')]},
 {id: 'speed', n: 11, c: 1, tx: {
   fr: ["Test de vitesse", "Mesure la vitesse de NEO en roulant vers un mur.", "vitesse = distance / temps"],
   en: ["Speed test", "Measures NEO's speed by driving toward a wall.", "speed = distance / time"],
   ar: ["اختبار السرعة", "يقيس سرعة NEO بالسير نحو جدار.", "السرعة = المسافة / الزمن"]},
  ui: [HELP('h_speed'), SL('duty', 20, 100, 50, '%'), ROW(BT('go', '', 'go', 'g'), BT('halt', '', 'halt', 'r'), BT('save', '', 'save', 'y')),
       {t: 'vals', list: [V('a.st', 'state', '', 0, 1), V('a.speed', 'speed', 'cm/s', 1), V('a.cal', 'calsp', 'cm/s', 1)]},
       CH(0, [1], ['distance'], 'mm'), RES('a.st', 'done', [['a.duty', 'duty', '%'], ['a.speed', 'speed', 'cm/s']])]},
 {id: 'battery', n: 12, c: 1, tx: {
   fr: ["Endurance de la batterie", "Fait travailler NEO jusqu'à la batterie faible et trace la courbe de tension.", "énergie, capacité d'une batterie"],
   en: ["Battery endurance", "Runs NEO until the battery is low and plots the voltage curve.", "energy, battery capacity"],
   ar: ["تحمل البطارية", "يشغل NEO حتى تضعف البطارية ويرسم منحنى الجهد.", "الطاقة، سعة البطارية"]},
  ui: [SE('load', [['0', 'l0'], ['1', 'l1'], ['2', 'l2']], '0', 'load'), SE('int', [['10', '10 s'], ['30', '30 s'], ['60', '60 s']], '10', 'int'), GO,
       {t: 'vals', list: [V('bat', 'volts', 'V', 2), V('pct', 'pct', '%'), V('a.min', 'elapsed', 'min', 1), V('a.last', 'lastrun')]}, CH(0, [1], ['volts'], 'V', 'min'), {t: 'csv'}]},
 {id: 'avoid', n: 13, c: 2, tx: {
   fr: ["Évitement d'obstacles", "NEO avance, s'arrête devant un obstacle, regarde à gauche et à droite et choisit.", "décider avec un seuil"],
   en: ["Obstacle avoidance", "NEO drives, stops before an obstacle, looks left and right, and picks a way.", "threshold decisions"],
   ar: ["تجنب العوائق", "يتقدم NEO ويتوقف أمام العائق وينظر يمينا ويسارا ثم يختار.", "اتخاذ القرار بعتبة"]},
  ui: [SL('dist', 10, 80, 25, 'cm', 'dstop'), SL('speed', 25, 80, 45, '%'), GO,
       {t: 'vals', list: [V('a.st', 'state', '', 0, 1), V('mm', 'distance', 'mm'), V('a.dl', 'dl', 'mm'), V('a.dr', 'dr', 'mm'), V('a.turns', 'turns')]}]},
 {id: 'parking', n: 14, c: 2, tx: {
   fr: ["Aide au stationnement", "Bips de plus en plus rapides et arrêt à la distance voulue, comme une voiture.", "retour d'information"],
   en: ["Parking assistant", "Faster and faster beeps and a stop at the chosen distance, like a car.", "feedback to the user"],
   ar: ["مساعد الركن", "صفارات تتسارع وتوقف عند المسافة المطلوبة مثل السيارة.", "التغذية الراجعة"]},
  ui: [SL('target', 5, 50, 10, 'cm'), SL('speed', 25, 70, 40, '%'), GO,
       {t: 'vals', list: [V('mm', 'distance', 'mm'), V('a.st', 'state', '', 0, 1), V('a.err', 'err', 'mm'), V('a.best', 'best', 'mm')]},
       RES('a.st', 'done', [['a.target', 'target', 'cm'], ['a.err', 'err', 'mm']])]},
 {id: 'straight', n: 15, c: 2, tx: {
   fr: ["Ligne droite", "Garde le cap avec le gyroscope. Compare avec et sans correction.", "régulation proportionnelle (P)"],
   en: ["Straight line", "Holds the heading with the gyroscope. Compare with and without correction.", "proportional (P) control"],
   ar: ["الخط المستقيم", "يحافظ على الاتجاه بالجيروسكوب. قارن مع التصحيح وبدونه.", "التحكم التناسبي (P)"]},
  ui: [SL('speed', 25, 90, 50, '%'), SL('secs', 1, 10, 3, 's'), SL('kp', 0, 100, 20, '‰', 'kp'), TG('corr', 1, 'corr'), GO,
       {t: 'vals', list: [V('a.err', 'err', '°', 1), V('a.final', 'final', '°', 1)]}, CH(0, [1], ['err'], '°'),
       RES('a.final', null, [['a.corr', 'corr', '', 1], ['a.kp', 'kp', '‰'], ['a.final', 'final', '°']])]},
 {id: 'turns', n: 16, c: 2, tx: {
   fr: ["Virages précis", "Tourne exactement de 90° ou 180°, puis dessine un carré.", "intégrer une vitesse de rotation"],
   en: ["Precise turns", "Turns exactly 90° or 180°, then drives a square.", "integrating a turning rate"],
   ar: ["استدارات دقيقة", "يستدير 90° أو 180° بالضبط ثم يرسم مربعا.", "تكامل سرعة الدوران"]},
  ui: [ROW(BT('turn', '90', '↶ 90°', 'g'), BT('turn', '-90', '↷ 90°', 'g'), BT('turn', '180', '180°', 'g'), BT('turn', '45', '↶ 45°', 'l'), BT('turn', '-45', '↷ 45°', 'l')),
       {t: 'num', k: 'turn', def: 30, l: 'angle', b: 'doturn'}, {t: 'num', k: 'square', def: 30, l: 'side', b: 'square'},
       SL('kp', 2, 50, 12, '‰', 'kp'), ROW(BT('halt', '', 'halt', 'r')),
       {t: 'vals', list: [V('a.now', 'turned', '°', 1), V('a.asked', 'asked', '°'), V('a.got', 'got', '°', 1)]},
       RES('a.got', null, [['a.asked', 'asked', '°'], ['a.got', 'got', '°']])]},
 {id: 'radar', n: 17, c: 2, tx: {
   fr: ["Radar", "Tourne sur place, mesure tous les quelques degrés et dessine la pièce.", "coordonnées polaires"],
   en: ["Radar scan", "Turns on the spot, measures every few degrees and draws the room.", "polar coordinates"],
   ar: ["الرادار", "يدور في مكانه ويقيس كل بضع درجات ويرسم الغرفة.", "الإحداثيات القطبية"]},
  ui: [HELP('h_radar'), SE('step', [['10', '10°'], ['15', '15°'], ['20', '20°'], ['30', '30°']], '15', 'step'), GO,
       {t: 'vals', list: [V('a.angle', 'angle', '°'), V('a.done', 'progress'), V('mm', 'distance', 'mm')]}, {t: 'polar'}, {t: 'csv'}]},
 {id: 'follow', n: 18, c: 2, tx: {
   fr: ["Suivre une cible", "Reste à 30 cm d'une boîte qu'on déplace.", "boucle de régulation"],
   en: ["Follow a target", "Keeps 30 cm from a box you move.", "control loop"],
   ar: ["تتبع هدف", "يبقى على بعد 30 سم من علبة تحركها.", "حلقة التحكم"]},
  ui: [SL('set', 10, 80, 30, 'cm', 'set'), SL('kp', 5, 200, 30, '', 'kp'), SL('max', 25, 80, 50, '%'), GO,
       {t: 'vals', list: [V('mm', 'distance', 'mm'), V('a.out', 'out', '%')]}, CH(0, [1], ['distance'], 'mm'), CH(0, [2], ['out'], '%')]},
 {id: 'line', n: 19, c: 2, cam: 1, tx: {
   fr: ["Suiveur de ligne", "Suit un ruban noir au sol grâce à la caméra.", "traitement d'image simple"],
   en: ["Line follower", "Follows black tape on the floor with the camera.", "basic image processing"],
   ar: ["متتبع الخط", "يتبع شريطا أسود على الأرض بالكاميرا.", "معالجة صور بسيطة"]},
  ui: [HELP('h_line'), SL('speed', 20, 70, 35, '%'), SL('kp', 0, 300, 60, '%', 'kp'), SL('thr', 0, 255, 0, '', 'thr'), TG('dark', 1, 'dark'), TG('flip', 0, 'flip'), GO,
       {t: 'vals', list: [V('a.cx', 'cx', 'px', 0), V('a.err', 'err', '', 2), V('a.thr', 'thr'), V('a.fps', 'fps', '', 1)]}]},
 {id: 'colors', n: 20, c: 2, cam: 1, tx: {
   fr: ["Cartes de couleur", "Carte rouge = stop, verte = avance, bleue = droite, jaune = gauche.", "détection de couleur"],
   en: ["Color-card commands", "Red card = stop, green = go, blue = right, yellow = left.", "color detection"],
   ar: ["بطاقات الألوان", "بطاقة حمراء = توقف، خضراء = تقدم، زرقاء = يمين، صفراء = يسار.", "كشف الألوان"]},
  ui: [HELP('leg_colors'), SL('speed', 25, 70, 40, '%'), GO, {t: 'swatch'},
       {t: 'vals', list: [V('a.col', 'col', '', 0, 1), V('a.motion', 'state', '', 0, 1), V('a.h', 'hue', '°'), V('a.s', 'sat', '%'), V('a.v', 'bright', '%')]}]},
 {id: 'guard', n: 21, c: 3, cam: 1, tx: {
   fr: ["Gardien", "Détecte un mouvement, envoie une photo et sonne l'alarme.", "détection, alerte"],
   en: ["Intrusion guard", "Detects movement, sends a photo and sounds the alarm.", "detection, alerts"],
   ar: ["الحارس", "يكشف الحركة ويرسل صورة ويطلق الإنذار.", "الكشف، التنبيه"]},
  ui: [HELP('h_guard'), TG('cam', 1, 'usecam'), TG('usedist', 1, 'usedist'), SL('sens', 1, 50, 5, '%', 'sens'), SL('dist', 3, 100, 10, 'cm', 'dchange'),
       ROW(BT('arm', '', 'arm', 'r'), BT('disarm', '', 'disarm', 'g'), BT('clear', '', 'clear', 'l')),
       {t: 'vals', list: [V('a.st', 'state', '', 0, 1), V('a.motion', 'motion', '%', 1), V('a.alarms', 'alarms'), V('a.why', 'why', '', 0, 1), V('a.photos', 'photos')]}, {t: 'gal'}]},
 {id: 'lift', n: 22, c: 3, tx: {
   fr: ["Alarme de soulèvement", "Si on soulève ou renverse NEO, il coupe ses moteurs et hurle.", "détecter un événement"],
   en: ["Lift and fall alarm", "If NEO is lifted or tipped over, it cuts its motors and screams.", "detecting an event"],
   ar: ["إنذار الرفع", "إذا رُفع NEO أو انقلب، يوقف محركاته ويطلق صفارة.", "كشف حدث"]},
  ui: [HELP('h_lift'), ROW(BT('arm', '', 'arm', 'r'), BT('disarm', '', 'disarm', 'g'), BT('clear', '', 'clear', 'l')),
       {t: 'vals', list: [V('a.armed', 'armed', '', 0, 1), V('a.alarm', 'alarm', '', 0, 1), V('a.g', 'g', 'g', 2), V('a.tilt', 'tilt', '°', 1)]}, CH(0, [1], ['g'], 'g')]},
 {id: 'bumps', n: 23, c: 3, joy: 1, tx: {
   fr: ["Journal des chocs", "Compte les chocs avant et arrière et en fait des statistiques.", "enregistrer des données"],
   en: ["Collision log", "Counts front and rear hits and makes statistics.", "logging data"],
   ar: ["سجل الاصطدامات", "يعد الاصطدامات الأمامية والخلفية ويصنع إحصاءات.", "تسجيل البيانات"]},
  ui: [{t: 'bars'}, ROW(BT('reset', '', 'reset', 'l')), {t: 'csv'}]},
 {id: 'timelapse', n: 24, c: 3, tx: {
   fr: ["Timelapse", "Prend une photo toutes les N secondes (gardées dans la mémoire de NEO).", "fichiers, mémoire"],
   en: ["Timelapse", "Takes a photo every N seconds (kept in NEO's memory).", "files, storage"],
   ar: ["تصوير متقطع", "يلتقط صورة كل N ثانية (تحفظ في ذاكرة NEO).", "الملفات، التخزين"]},
  ui: [SL('int', 2, 600, 10, 's'), ROW(BT('go', '', 'go', 'g'), BT('halt', '', 'halt', 'r'), BT('clear', '', 'clear', 'l')),
       {t: 'vals', list: [V('a.photos', 'photos'), V('a.next', 'next', 's')]}, {t: 'gal'}]},
 {id: 'replay', n: 25, c: 4, joy: 1, tx: {
   fr: ["Enregistrer et rejouer", "Conduis à la main, NEO enregistre, puis refait le trajet tout seul.", "estimer sa position, les erreurs qui s'additionnent"],
   en: ["Record and replay", "Drive by hand, NEO records, then drives the route again by itself.", "estimating position from moves, errors that add up"],
   ar: ["سجل وأعد", "قد بيدك ويسجل NEO ثم يعيد المسار وحده.", "تقدير الموضع، الأخطاء التي تتراكم"]},
  ui: [ROW(BT('rec', '', 'rec', 'r'), BT('play', '', 'play', 'g'), BT('halt', '', 'halt', 'l')), TG('corr', 0, 'corr'),
       {t: 'vals', list: [V('a.st', 'state', '', 0, 1), V('a.len', 'len', 's', 1), V('a.enderr', 'enderr', '°', 1)]},
       CH(0, [1, 2], ['left', 'right'], ''), RES('a.enderr', null, [['a.corr', 'corr', '', 1], ['a.enderr', 'enderr', '°']])]},
 {id: 'mission', n: 26, c: 4, tx: {
   fr: ["Mission par étapes", "Écris un programme (avance, tourne, attends…) et NEO l'exécute.", "séquences, écrire un vrai programme"],
   en: ["Waypoint mission", "Write a program (forward, turn, wait…) and NEO runs it.", "sequencing, writing a real program"],
   ar: ["مهمة بالمراحل", "اكتب برنامجا (تقدم، استدر، انتظر…) وينفذه NEO.", "التسلسل، كتابة برنامج حقيقي"]},
  ui: [HELP('h_mission'), {t: 'prog'}, {t: 'vals', list: [V('a.st', 'state', '', 0, 1), V('a.step', 'order'), V('a.n', 'norders'), V('a.line', 'line'), V('a.err', 'err', '', 0, 1), V('a.cal', 'calsp', 'cm/s', 1)]}]},

 // ---- the lab games (from the ESP32-CAM plugin v5)
 {id: 'chameleon', n: 27, c: 5, cam: 1, tx: {
   fr: ["Caméléon", "Les lumières de NEO copient la couleur que tu montres à la caméra.", "couleur = rouge + vert + bleu"],
   en: ["Chameleon", "NEO's lights copy the colour you hold up to the camera.", "colour = red + green + blue"],
   ar: ["الحرباء", "تنسخ أضواء NEO اللون الذي تريه للكاميرا.", "اللون = أحمر + أخضر + أزرق"]},
  ui: [{t: 'swatch'}, {t: 'vals', list: [V('a.col', 'col', '', 0, 1), V('a.r', 'v_red'), V('a.g', 'v_green'), V('a.b', 'v_blue')]}]},
 {id: 'wifihunt', n: 28, c: 5, joy: 1, tx: {
   fr: ["Chasse au Wi-Fi", "Trouve la box Wi-Fi à l'oreille : lumières et bips disent chaud ou froid.", "les ondes faiblissent avec la distance"],
   en: ["Wi-Fi hunt", "Find the Wi-Fi router by ear: lights and beeps say hot or cold.", "radio waves fade with distance"],
   ar: ["صيد الواي فاي", "اعثر على جهاز الواي فاي بالسمع: الأضواء والصفير تقول ساخن أو بارد.", "تضعف الموجات مع المسافة"]},
  ui: [HELP('h_wifihunt'), {t: 'vals', list: [V('rssi', 'rssi', 'dBm'), V('a.st', 'state', '', 0, 1)]}, TG('sound', 1, 'sound')]},
 {id: 'binclock', n: 29, c: 5, tx: {
   fr: ["Horloge binaire", "L'heure écrite avec des 0 et des 1.", "compter en binaire"],
   en: ["Binary clock", "The time, written in 0s and 1s.", "counting in binary"],
   ar: ["الساعة الثنائية", "الوقت مكتوب بالأصفار والآحاد.", "العد بالنظام الثنائي"]},
  ui: [HELP('h_binclock'), {t: 'vals', list: [V('a.h', 'hours'), V('a.m', 'minutes')]}]},
 {id: 'binquiz', n: 30, c: 5, tx: {
   fr: ["Quiz binaire", "Un nombre en binaire s'affiche : clique autant de fois.", "lire un nombre binaire"],
   en: ["Binary quiz", "A binary number shows up: click that many times.", "reading binary numbers"],
   ar: ["مسابقة ثنائية", "يظهر عدد ثنائي: انقر بعدده.", "قراءة الأعداد الثنائية"]},
  ui: [HELP('h_binquiz'), {t: 'vals', list: [V('a.num', 'number'), V('a.clicks', 'clicks'), V('a.st', 'state', '', 0, 1), V('a.was', 'was'), V('a.score', 'score'), V('a.bits', 'bits')]}, ROW(BT('click', '', 'click', 'y'))]},
 {id: 'life', n: 31, c: 5, tx: {
   fr: ["Jeu de la vie", "Des cellules naissent et meurent sur l'écran, à partir de ton visage.", "des règles simples, un résultat complexe"],
   en: ["Game of Life", "Cells are born and die on the screen, starting from your face.", "simple rules, complex result"],
   ar: ["لعبة الحياة", "تولد خلايا وتموت على الشاشة انطلاقا من وجهك.", "قواعد بسيطة ونتيجة معقدة"]},
  ui: [HELP('h_life'), {t: 'vals', list: [V('a.gen', 'gen'), V('a.alive', 'alive')]}, ROW(BT('click', '', 'again', 'y'))]},
 {id: 'qr', n: 32, c: 5, tx: {
   fr: ["QR code", "NEO affiche son adresse : un ami la scanne et ouvre sa page.", "un code lisible par une caméra"],
   en: ["QR code", "NEO shows its address: a friend scans it and opens its page.", "a code that a camera can read"],
   ar: ["رمز QR", "يعرض NEO عنوانه: يمسحه صديق فيفتح صفحته.", "رمز تقرؤه الكاميرا"]},
  ui: [V('a.text', 'qrtext')]},
 {id: 'pet', n: 33, c: 5, tx: {
   fr: ["Animal robot", "NEO a besoin de toi : caresse-le, sinon il devient triste.", "états et émotions d'un programme"],
   en: ["Robot pet", "NEO needs you: pat it, or it gets sad.", "a program with states and moods"],
   ar: ["حيوان آلي أليف", "NEO يحتاج إليك: داعبه وإلا أصبح حزينا.", "برنامج له حالات ومشاعر"]},
  ui: [HELP('h_pet'), {t: 'vals', list: [V('a.st', 'state', '', 0, 1), V('a.joy', 'joyp', '%')]}, ROW(BT('click', '', 'click', 'y'))]},
 {id: 'cardsimon', n: 34, c: 5, cam: 1, tx: {
   fr: ["Simon des couleurs", "Retiens la suite de couleurs et répète-la avec des cartes.", "mémoire, reconnaître une couleur"],
   en: ["Colour Simon", "Remember the row of colours and repeat it with cards.", "memory, recognizing a colour"],
   ar: ["سايمون الألوان", "احفظ تسلسل الألوان وكرره بالبطاقات.", "الذاكرة، التعرف على اللون"]},
  ui: [HELP('h_cardsimon'), {t: 'vals', list: [V('a.st', 'state', '', 0, 1), V('a.col', 'col', '', 0, 1), V('a.round', 'round'), V('a.best', 'best')]}, ROW(BT('click', '', 'newgame', 'y'))]},
 {id: 'treasure', n: 35, c: 5, joy: 1, tx: {
   fr: ["Trésor Wi-Fi", "Cache-cache entre robots, avec les ondes radio.", "adresse Wi-Fi, force d'un signal"],
   en: ["Wi-Fi treasure", "Hide-and-seek between robots, with radio waves.", "Wi-Fi address, signal strength"],
   ar: ["كنز الواي فاي", "غميضة بين الروبوتات بالموجات اللاسلكية.", "عنوان الواي فاي، قوة الإشارة"]},
  ui: [HELP('h_treasure'), {t: 'txt', k: 'find', l: 'find', b: 'hunt', b0: 'hide'}, {t: 'vals', list: [V('a.me', 'iam'), V('a.st', 'state', '', 0, 1), V('a.dbm', 'rssi', 'dBm')]}, TG('sound', 1, 'sound')]},
];

// ---------------------------------------------------------------- network
async function api(url, opt) {
  if (DEMO) return demoApi(url, opt);
  try { const r = await fetch(url, opt); return r; } catch (e) { return null; }
}
const enc = encodeURIComponent;
function cmd(k, v) { return api(`/neo/cmd?k=${enc(k)}&v=${enc(v === undefined ? '' : v)}`); }

// ---------------------------------------------------------------- views
function el(tag, attrs, ...kids) {
  const e = document.createElement(tag);
  for (const [k, v] of Object.entries(attrs || {})) {
    if (k === 'on') for (const [ev, fn] of Object.entries(v)) e.addEventListener(ev, fn);
    else if (k === 'cls') e.className = v; else if (k === 'html') e.innerHTML = v; else e.setAttribute(k, v);
  }
  for (const k of kids) if (k !== null && k !== undefined) e.append(k.nodeType ? k : document.createTextNode(k));
  return e;
}
function appText(a) { return a.tx[lang] || a.tx.fr; }
function get(obj, path) { return path.split('.').reduce((o, k) => (o == null ? undefined : o[k]), obj); }
function fmt(v, d) {
  if (v === null || v === undefined || (typeof v === 'number' && isNaN(v))) return '—';
  if (typeof v === 'number') return v.toLocaleString(lang === 'ar' ? 'ar-u-nu-latn' : lang === 'en' ? 'en-US' : 'fr-FR', {minimumFractionDigits: d, maximumFractionDigits: d});
  return String(v);
}

function showHome() {
  leaveApp();
  cur = null;
  history.replaceState(null, '', location.pathname + location.search);
  const m = $('#main'); m.innerHTML = '';
  m.append(el('div', {cls: 'note'}, t('untested')));
  m.append(el('h1', {}, t('pick')));
  for (let c = 0; c < 6; c++) {
    m.append(el('h2', {}, el('span', {}, t('cat' + c))));
    const g = el('div', {cls: 'grid'});
    for (const a of APPS.filter(x => x.c === c)) {
      const [name, desc] = appText(a);
      g.append(el('div', {cls: 'card', on: {click: () => openApp(a.id)}}, el('div', {cls: 'n'}, String(a.n)), el('div', {cls: 't'}, name), el('div', {cls: 'd'}, desc)));
    }
    m.append(g);
  }
  m.append(el('footer', {}, 'NEO · powered by workshop-diy.org'));
  api('/neo/app?id=home');
}

function leaveApp() {
  const img = $('#cam'); if (img) img.src = '';   // closes the video stream
  updaters = []; logRows = []; logCols = [];
}

async function openApp(id) {
  const a = APPS.find(x => x.id === id); if (!a) return showHome();
  leaveApp();
  cur = a;
  history.replaceState(null, '', '#' + id);
  await api('/neo/app?id=' + id);
  const [name, desc, learn] = appText(a);
  const m = $('#main'); m.innerHTML = '';
  m.append(el('div', {cls: 'row'}, el('button', {cls: 'btn l', on: {click: showHome}}, t('back'))));
  m.append(el('h1', {}, `${a.n}. ${name}`));
  m.append(el('div', {cls: 'learn'}, desc, el('br'), t('learn') + ' : ', el('b', {}, learn)));
  const note = el('div', {cls: 'note', style: 'display:none'});
  m.append(note);
  updaters.push(s => { note.style.display = s.note ? '' : 'none'; if (s.note) note.textContent = t('note_' + s.note); });
  if (a.cam) {
    const src = DEMO ? '' : `http://${location.hostname}:8080/`;
    m.append(el('div', {cls: 'box'}, el('img', {id: 'cam', src, alt: ''})));
  }
  if (a.joy) m.append(el('div', {cls: 'box'}, joystick()));
  const box = el('div', {cls: 'box'});
  for (const w of a.ui) box.append(widget(w));
  m.append(box);
  // Send the starting value of every slider, switch and list, so NEO and the page agree.
  for (const w of flat(a.ui)) if (w.t === 'sl' || w.t === 'se') cmd(w.k, w.def); else if (w.t === 'tg') cmd(w.k, w.def ? 1 : 0);
  if (flat(a.ui).some(w => ['ch', 'polar', 'wgrid', 'csv'].includes(w.t))) pollLog();
}
function flat(ws) { return ws.flatMap(w => w.t === 'row' ? w.w : w.t === 'vals' ? w.list : [w]); }

function widget(w) {
  switch (w.t) {
    case 'row': { const r = el('div', {cls: 'row', style: 'margin:8px 0'}); w.w.forEach(x => r.append(widget(x))); return r; }
    case 'bt': return el('button', {cls: 'btn ' + w.c, on: {click: () => cmd(w.k, w.v)}}, T.fr[w.l] !== undefined ? t(w.l) : w.l);
    case 'sl': {
      const out = el('span', {}, fmt(+w.def, 0) + ' ' + w.unit);
      const inp = el('input', {type: 'range', min: w.min, max: w.max, step: w.step, value: w.def});
      inp.addEventListener('input', () => { out.textContent = fmt(+inp.value, 0) + ' ' + w.unit; });
      inp.addEventListener('change', () => { w.def = +inp.value; cmd(w.k, inp.value); });
      return el('div', {cls: 'ctl'}, el('div', {cls: 'l'}, el('span', {}, t(w.l)), out), inp);
    }
    case 'tg': {
      const inp = el('input', {type: 'checkbox'}); inp.checked = !!w.def;
      inp.addEventListener('change', () => { w.def = inp.checked ? 1 : 0; cmd(w.k, w.def); });
      return el('label', {cls: 'tg'}, inp, t(w.l));
    }
    case 'se': {
      const s = el('select', {});
      for (const [v, l] of w.opts) { const o = el('option', {value: v}, T.fr[l] !== undefined ? t(l) : l); if (String(v) === String(w.def)) o.selected = true; s.append(o); }
      s.addEventListener('change', () => { w.def = s.value; cmd(w.k, s.value); });
      return el('div', {cls: 'ctl'}, el('div', {cls: 'l'}, t(w.l || w.k)), s);
    }
    case 'num': {
      const inp = el('input', {type: 'number', value: w.def, style: 'width:90px'});
      return el('div', {cls: 'row', style: 'margin:8px 0'}, el('span', {}, t(w.l)), inp, el('button', {cls: 'btn', on: {click: () => cmd(w.k, inp.value)}}, t(w.b)));
    }
    case 'txt': {
      const inp = el('input', {type: 'text', maxlength: 17, style: 'width:130px', dir: 'ltr'});
      return el('div', {cls: 'row', style: 'margin:8px 0'}, el('span', {}, t(w.l)), inp, el('button', {cls: 'btn g', on: {click: () => cmd(w.k, inp.value)}}, t(w.b)),
        el('button', {cls: 'btn l', on: {click: () => { inp.value = ''; cmd(w.k, ''); }}}, t(w.b0)));
    }
    case 'vals': { const g = el('div', {cls: 'vals', style: 'margin:8px 0'}); w.list.forEach(x => g.append(widget(x))); return g; }
    case 'v': {
      const v = el('div', {cls: 'v'}, '—');
      updaters.push(s => {
        let x = get(s, w.p);
        if (w.tr) x = t('v_' + (x === undefined || x === null ? '' : x));
        else if (typeof x === 'number' && (x === -1 && ['mm', 'a.min', 'a.max', 'a.best', 'a.next'].includes(w.p))) x = null;
        v.textContent = fmt(x, w.d) + (x === null || x === undefined || w.tr ? '' : (w.u ? ' ' + w.u : ''));
      });
      return el('div', {cls: 'val'}, el('div', {cls: 'l'}, t(w.l)), v);
    }
    case 'help': return el('div', {cls: 'help', style: 'margin:8px 0'}, t(w.k));
    case 'csv': return el('p', {}, el('a', {href: DEMO ? '#' : '/neo/log', download: `neo-${cur.id}.csv`}, t('csv')));
    case 'ch': return chart(w);
    case 'polar': return polar();
    case 'wgrid': return wifiGrid();
    case 'bubble': return bubble();
    case 'bars': return bars();
    case 'gal': return gallery();
    case 'ruler': return rulerTable();
    case 'prog': return program();
    case 'swatch': { const d = el('div', {cls: 'sw'}); updaters.push(s => { const a = s.a || {}; d.style.background = `rgb(${a.r || 0},${a.g || 0},${a.b || 0})`; }); return d; }
    case 'wheels': return wheels();
    case 'res': return results(w);
  }
  return el('div');
}

// ---------------------------------------------------------------- joystick
function joystick() {
  const pad = el('div', {cls: 'joy'}), knob = el('div', {cls: 'knob'});
  pad.append(knob);
  let active = false, x = 0, y = 0, lastSend = 0, timer = null;
  const send = () => { api(`/neo/drive?x=${x.toFixed(2)}&y=${y.toFixed(2)}`); lastSend = Date.now(); };
  const move = e => {
    const r = pad.getBoundingClientRect(), R = r.width / 2;
    let dx = (e.clientX - r.left - R) / (R - 20), dy = (e.clientY - r.top - R) / (R - 20);
    const d = Math.hypot(dx, dy); if (d > 1) { dx /= d; dy /= d; }
    x = dx; y = -dy;
    knob.style.left = (R - 38 + dx * (R - 38)) + 'px'; knob.style.top = (R - 38 + dy * (R - 38)) + 'px';
    if (Date.now() - lastSend > 80) send();
  };
  pad.addEventListener('pointerdown', e => { active = true; pad.setPointerCapture(e.pointerId); move(e); timer = setInterval(() => { if (active) send(); }, 200); });
  pad.addEventListener('pointermove', e => { if (active) move(e); });
  const end = () => { active = false; x = y = 0; knob.style.left = knob.style.top = '64px'; clearInterval(timer); send(); setTimeout(send, 100); };
  pad.addEventListener('pointerup', end); pad.addEventListener('pointercancel', end);
  return pad;
}

// ---------------------------------------------------------------- charts and drawings
function canvas(h) { const c = el('canvas', {height: h || 200}); c.width = 600; return c; }  // drawn at 600 px wide, shown smaller
function frame(ctx, W, H) { ctx.clearRect(0, 0, W, H); ctx.font = (W > 400 ? 22 : 13) + 'px system-ui'; ctx.direction = 'ltr'; }
const COLORS = ['#1f6fd1', '#d92128', '#178a43', '#9b5de5'];
function chart(w) {
  const c = canvas(300);
  const legend = el('div', {style: 'font-size:13px;margin:4px 0'});
  w.ls.forEach((l, i) => legend.append(el('span', {style: `color:${COLORS[i]};margin-inline-end:12px`}, '■ ' + t(l))));
  c._draw = () => {
    const ctx = c.getContext('2d'), W = c.width, H = c.height, L = 70, B = 34;
    frame(ctx, W, H);
    const pts = logRows.filter(r => w.ys.every(i => isFinite(r[i])) && isFinite(r[w.x]));
    if (pts.length < 2) { ctx.fillStyle = '#999'; ctx.fillText('…', W / 2, H / 2); return; }
    const xs = pts.map(r => r[w.x]), ys = pts.flatMap(r => w.ys.map(i => r[i]));
    let x0 = Math.min(...xs), x1 = Math.max(...xs), y0 = Math.min(...ys), y1 = Math.max(...ys);
    if (y1 - y0 < 1e-6) { y0 -= 1; y1 += 1; } const pad = (y1 - y0) * .1; y0 -= pad; y1 += pad;
    if (x1 - x0 < 1e-6) x1 = x0 + 1;
    const X = v => L + (v - x0) / (x1 - x0) * (W - L - 10), Y = v => H - B - (v - y0) / (y1 - y0) * (H - B - 10);
    ctx.strokeStyle = '#ccc'; ctx.fillStyle = '#666';
    for (let i = 0; i <= 4; i++) { const v = y0 + (y1 - y0) * i / 4, yy = Y(v); ctx.beginPath(); ctx.moveTo(L, yy); ctx.lineTo(W - 10, yy); ctx.stroke(); ctx.fillText(v.toFixed(Math.abs(y1 - y0) < 10 ? 1 : 0), 4, yy + 8); }
    for (let i = 0; i <= 4; i++) { const v = x0 + (x1 - x0) * i / 4; ctx.fillText(v.toFixed(x1 - x0 < 10 ? 1 : 0), X(v) - 14, H - 6); }
    ctx.fillText(w.ylab || '', 4, 20);
    w.ys.forEach((col, k) => {
      ctx.strokeStyle = COLORS[k]; ctx.lineWidth = 2; ctx.beginPath();
      pts.forEach((r, i) => { const px = X(r[w.x]), py = Y(r[col]); i ? ctx.lineTo(px, py) : ctx.moveTo(px, py); });
      ctx.stroke();
    });
  };
  charts.push(c);
  return el('div', {style: 'margin:10px 0'}, legend, c);
}
let charts = [];
async function pollLog() {
  const me = cur;
  while (cur === me) {
    const r = await api('/neo/log');
    if (r && r.ok) {
      const txt = await r.text(), lines = txt.trim().split('\n');
      logCols = lines[0].split(',');
      logRows = lines.slice(1).map(l => l.split(',').map(Number));
      charts = charts.filter(c => document.body.contains(c));
      charts.forEach(c => c._draw());
    }
    await new Promise(res => setTimeout(res, 1500));
  }
}

function polar() {
  const c = canvas(600); c.style.maxWidth = '420px'; c.style.margin = '0 auto';
  c._draw = () => {
    const ctx = c.getContext('2d'), W = c.width, H = c.height, cx = W / 2, cy = H / 2, R = W / 2 - 20, MAX = 2000;
    frame(ctx, W, H);
    ctx.strokeStyle = '#ddd'; ctx.fillStyle = '#888';
    for (let m = 500; m <= MAX; m += 500) { ctx.beginPath(); ctx.arc(cx, cy, R * m / MAX, 0, 7); ctx.stroke(); ctx.fillText(m / 10 + ' cm', cx + 4, cy - R * m / MAX + 22); }
    ctx.fillStyle = '#ffd400'; ctx.fillRect(cx - 10, cy - 12, 20, 24); ctx.fillStyle = '#000'; ctx.fillText('▲', cx - 6, cy + 5);
    ctx.fillStyle = '#d92128';
    const pts = [];
    for (const r of logRows) {
      if (!(r[1] > 0)) continue;
      const a = r[0] * Math.PI / 180, d = Math.min(r[1], MAX) / MAX * R;   // 0° = front (up), + = to the left
      const px = cx - Math.sin(a) * d, py = cy - Math.cos(a) * d; pts.push([px, py]);
      ctx.beginPath(); ctx.arc(px, py, 5, 0, 7); ctx.fill();
    }
    if (pts.length > 2) { ctx.strokeStyle = '#d9212866'; ctx.beginPath(); pts.forEach((p, i) => i ? ctx.lineTo(...p) : ctx.moveTo(...p)); ctx.closePath(); ctx.stroke(); }
  };
  charts.push(c);
  return c;
}

function wifiGrid() {
  const g = el('div', {cls: 'wgrid'}), cells = [];
  for (let i = 0; i < 36; i++) { const d = el('div', {on: {click: () => { cmd('mark', i); d.style.outline = '3px solid #000'; setTimeout(() => d.style.outline = '', 600); }}}, ''); cells.push(d); g.append(d); }
  g._draw = () => {
    const last = {};
    for (const r of logRows) last[r[0]] = r[1];
    cells.forEach((d, i) => {
      if (last[i] === undefined) { d.style.background = '#ddd'; d.textContent = ''; return; }
      const q = Math.max(0, Math.min(1, (last[i] + 90) / 60));
      d.style.background = `hsl(${q * 120},70%,55%)`; d.textContent = last[i];
    });
  };
  charts.push(g);
  return g;
}

function bubble() {
  const c = canvas(300); c.style.maxWidth = '300px'; c.style.margin = '0 auto'; c.width = 300;
  updaters.push(s => {
    const ctx = c.getContext('2d'), W = 300, H = 300, cx = 150, cy = 150;
    frame(ctx, W, H);
    ctx.strokeStyle = '#999'; ctx.lineWidth = 2;
    for (const r of [40, 90, 140]) { ctx.beginPath(); ctx.arc(cx, cy, r, 0, 7); ctx.stroke(); }
    // The bubble goes to the high side: nose up (pitch +) -> bubble toward the front (up on screen).
    const k = 10, bx = cx + Math.max(-130, Math.min(130, (s.r || 0) * k)), by = cy - Math.max(-130, Math.min(130, (s.p || 0) * k));
    const level = Math.abs(s.p || 0) < .5 && Math.abs(s.r || 0) < .5;
    ctx.fillStyle = level ? '#178a43' : '#ffd400'; ctx.beginPath(); ctx.arc(bx, by, 22, 0, 7); ctx.fill();
  });
  return c;
}

function bars() {
  const c = canvas(220);
  updaters.push(s => {
    const n = (s.a && s.a.counts) || [0, 0, 0, 0], ctx = c.getContext('2d'), W = c.width, H = c.height;
    frame(ctx, W, H);
    const m = Math.max(1, ...n), names = ['w0', 'w1', 'w2', 'w3'];
    n.forEach((v, i) => {
      const bw = (W - 40) / 4, x = 20 + i * bw, h = v / m * (H - 60);
      ctx.fillStyle = i < 2 ? '#1f6fd1' : '#d92128'; ctx.fillRect(x + 8, H - 30 - h, bw - 16, h);
      ctx.fillStyle = '#000'; ctx.fillText(String(v), x + bw / 2 - 6, H - 36 - h); ctx.fillText(t(names[i]), x + 8, H - 10);
    });
  });
  return c;
}

function wheels() {
  const tb = el('table', {});
  const names = ['w0', 'w1', 'w2', 'w3'];
  tb.append(el('tr', {}, el('th', {}, t('wheel')), el('th', {}, t('invd')), el('th', {}, t('dead'))));
  const cells = names.map(n => { const a = el('td', {}), b = el('td', {}); tb.append(el('tr', {}, el('td', {}, t(n)), a, b)); return [a, b]; });
  updaters.push(s => { const a = s.a || {}; cells.forEach(([x, y], i) => { x.textContent = a.inv ? t('v_' + (a.inv[i] ? 'true' : 'false')) : '—'; y.textContent = a.min ? a.min[i] + ' %' : '—'; }); });
  return tb;
}

function gallery() {
  const g = el('div', {cls: 'gal'});
  let shown = -1;
  updaters.push(s => {
    const n = (s.a && s.a.photos) || 0;
    if (n === shown) return; shown = n; g.innerHTML = '';
    for (let i = n - 1; i >= 0; i--) {
      const u = `/neo/photo?i=${i}&n=${n}`;
      g.append(el('a', {href: u, target: '_blank'}, el('img', {src: DEMO ? '' : u, loading: 'lazy', alt: String(i + 1)})));
    }
  });
  return el('div', {}, el('p', {}, el('a', {href: `http://${location.hostname}:8081/`, target: '_blank'}, t('photonow'))), g);
}

function rulerTable() {
  const rows = [];
  const mat = el('input', {type: 'text', placeholder: t('material'), style: 'width:130px'});
  const rul = el('input', {type: 'number', placeholder: t('ruler'), style: 'width:100px'});
  const tb = el('table', {});
  const draw = () => {
    tb.innerHTML = '';
    tb.append(el('tr', {}, ...['material', 'ruler', 'mean', 'sd', 'rerr'].map(k => el('th', {}, t(k)))));
    rows.forEach(r => tb.append(el('tr', {}, el('td', {}, r[0]), el('td', {}, fmt(r[1], 1) + ' cm'), el('td', {}, fmt(r[2], 1) + ' mm'), el('td', {}, fmt(r[3], 1) + ' mm'), el('td', {}, fmt(r[4], 0) + ' mm'))));
  };
  const add = () => {
    const a = S.a || {}; if (!rul.value || a.mean == null) return;
    rows.push([mat.value || '?', +rul.value, a.mean, a.sd, a.mean - rul.value * 10]); draw();
  };
  const dl = el('a', {href: '#', on: {click: e => {
    e.preventDefault();
    const csv = 'material,ruler_cm,mean_mm,sd_mm,error_mm\n' + rows.map(r => r.join(',')).join('\n');
    const a = el('a', {href: URL.createObjectURL(new Blob([csv], {type: 'text/csv'})), download: 'neo-distance.csv'}); a.click();
  }}}, t('csv'));
  draw();
  return el('div', {}, el('h2', {}, el('span', {}, t('results'))), el('div', {cls: 'row'}, mat, rul, el('button', {cls: 'btn y', on: {click: add}}, t('add'))), tb, el('p', {}, dl));
}

function results(w) {
  const tb = el('table', {}), rows = [];
  let last;
  const head = () => { tb.innerHTML = ''; tb.append(el('tr', {}, el('th', {}, '#'), ...w.cols.map(c => el('th', {}, t(c[1]))))); };
  head();
  updaters.push(s => {
    const v = get(s, w.key);
    const hit = w.eq ? (v === w.eq && last !== w.eq) : (v !== null && v !== undefined && v !== last && !(typeof v === 'number' && isNaN(v)));
    last = v;
    if (!hit) return;
    rows.push(w.cols.map(c => { const x = get(s, c[0]); return typeof x === 'boolean' ? t('v_' + x) : fmt(x, 1) + (c[2] ? ' ' + c[2] : ''); }));
    head(); rows.forEach((r, i) => tb.append(el('tr', {}, el('td', {}, String(i + 1)), ...r.map(x => el('td', {}, x)))));
  });
  return el('div', {}, el('h2', {}, el('span', {}, t('results'))), tb);
}

function program() {
  const ta = el('textarea', {spellcheck: 'false'});
  ta.value = localStorage.getItem('neo-mission') || (lang === 'fr' ? 'VITESSE 50\nAVANCE 50\nGAUCHE 90\nAVANCE 30\nBIP\nATTENDS 1\nDROITE 90\nRECULE 20' : 'S 50\nF 50\nL 90\nF 30\nBEEP\nW 1\nR 90\nB 20');
  const send = async () => { localStorage.setItem('neo-mission', ta.value); await api('/neo/cmd?k=prog', {method: 'POST', body: ta.value}); };
  return el('div', {}, ta, el('div', {cls: 'row', style: 'margin:8px 0'},
    el('button', {cls: 'btn y', on: {click: send}}, t('send')),
    el('button', {cls: 'btn g', on: {click: async () => { await send(); cmd('run'); }}}, t('run')),
    el('button', {cls: 'btn r', on: {click: () => cmd('halt')}}, t('halt'))));
}

// ---------------------------------------------------------------- telemetry loop
async function poll() {
  while (true) {
    const r = await api('/neo/state');
    const conn = $('#conn');
    if (r && r.ok) {
      try { S = await r.json(); } catch (e) {}
      conn.textContent = DEMO ? t('demo') : (S.rssi ? S.rssi + ' dBm' : 'Wi-Fi'); conn.classList.toggle('bad', false);
      const b = $('#bat'); b.textContent = (S.usb ? '⚡ ' : '🔋 ') + fmt(S.pct, 0) + ' % · ' + fmt(S.bat, 2) + ' V'; b.classList.toggle('bad', !S.usb && S.pct < 15);
      const es = $('#es');
      es.style.display = S.es ? 'flex' : 'none';
      if (S.es) $('#estext').textContent = t('estop') + ' : ' + t('es_' + S.es);
      updaters.forEach(f => { try { f(S); } catch (e) { console.error(e); } });
    } else { conn.textContent = t('lost'); conn.classList.toggle('bad', true); }
    await new Promise(res => setTimeout(res, 250));
  }
}

// ---------------------------------------------------------------- language and start
function setLang(l) {
  lang = l; localStorage.setItem('neo-lang', l);
  document.documentElement.lang = l; document.documentElement.dir = l === 'ar' ? 'rtl' : 'ltr';
  document.querySelectorAll('.lang button').forEach(b => b.classList.toggle('on', b.dataset.l === l));
  $('#release').textContent = t('release');
  if (cur) openApp(cur.id); else showHome();
}
document.querySelectorAll('.lang button').forEach(b => b.addEventListener('click', () => setLang(b.dataset.l)));
$('#stop').addEventListener('click', () => { if (cur && cur.id === 'estop') cmd('phone'); else api('/neo/stop'); });
$('#release').addEventListener('click', () => { api('/neo/clear'); if (cur && cur.id === 'estop') cmd('reset'); });
$('#home').addEventListener('click', showHome);

// ---------------------------------------------------------------- demo mode (no robot: open the file, or add ?demo)
const demo = {app: 'home', es: '', t0: Date.now(), a: {}, log: []};
function demoApi(url, opt) {
  const u = new URL(url, 'http://neo/'), q = u.searchParams;
  if (u.pathname === '/neo/app') { demo.app = q.get('id'); demo.a = {}; demo.log = []; }
  if (u.pathname === '/neo/stop') demo.es = 'phone';
  if (u.pathname === '/neo/clear') demo.es = '';
  if (u.pathname === '/neo/cmd' && q.get('k') === 'mark') demo.log.push([+q.get('v'), -40 - Math.round(Math.random() * 45)]);
  let body = '{"ok":true}';
  const s = (Date.now() - demo.t0) / 1000;
  if (u.pathname === '/neo/state') {
    if (demo.app === 'radar' && demo.log.length < 24) demo.log.push([demo.log.length * 15, 600 + 900 * Math.abs(Math.sin(demo.log.length / 4))]);
    if (['telemetry', 'lightlog', 'lift', 'follow', 'straight', 'speed', 'battery', 'replay', 'motors'].includes(demo.app))
      demo.log.push([s, 400 + 200 * Math.sin(s), 3 * Math.sin(s / 2), 2 * Math.cos(s / 3)]);
    body = JSON.stringify({app: demo.app, bat: 3.86, pct: 58, usb: false, vsys: 3.84, mm: Math.round(420 + 80 * Math.sin(s)), rs: 'VL53L0X',
      p: +(2 * Math.sin(s / 2)).toFixed(1), r: +(1.5 * Math.cos(s / 3)).toFixed(1), h: +(10 * Math.sin(s / 5)).toFixed(1), gz: 0, g: 1.0, lux: 45, bump: 0, btn: 0,
      rssi: -52, sta: 1, up: Math.round(s), es: demo.es, ml: 0, mr: 0, cam: 1, note: '', logn: demo.log.length,
      a: {st: 'idle', mean: 421.4, sd: 3.2, min: 415, max: 428, n: 40, lost: 0, sensor: 'VL53L0X', counts: [3, 1, 0, 2], photos: 0, inv: [0, 1, 0, 1], min: [25, 25, 28, 25],
          col: 'green', r: 40, g: 170, b: 60, h: 128, s: 76, v: 67, avg: -55, ax: 0.01, ay: -0.02, az: 1.0, cal: 60}});
  }
  if (u.pathname === '/neo/log') body = 'a,b,c,d\n' + demo.log.map(r => r.join(',')).join('\n');
  return Promise.resolve(new Response(body, {status: 200}));
}

const start = location.hash.slice(1);   // read before setLang() shows the home page
setLang(lang);
if (start && APPS.find(a => a.id === start)) openApp(start);
poll();
</script>
</body>
</html>
)NEOHTML";
