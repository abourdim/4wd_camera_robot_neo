#!/bin/bash
# Pictures of the NEO teaser, rendered from the KiCad board: ./render.sh <work_dir>
# 96 turntable frames (spin/), the board from above, from the front and in three-quarter view (r/). About 10 minutes.
set -eo pipefail
cd "$(dirname "$0")"; P=$(realpath ../../kicad/4wd_camera_robot_neo.kicad_pcb); V=$(realpath -m "$1")
mkdir -p "$V/spin" "$V/r"; cp logo.png "$V/"
kicad-cli pcb render --rotate "-62,0,180" -w 1080 -h 900 --zoom 0.85 -o "$V/r/hero.png" "$P" >/dev/null 2>&1
kicad-cli pcb render --rotate "-82,0,180" -w 1080 -h 1080 --zoom 1.45 -o "$V/r/front2.png" "$P" >/dev/null 2>&1
kicad-cli pcb render --side top -w 1080 -h 1080 --zoom 0.9 -o "$V/r/top.png" "$P" >/dev/null 2>&1
seq 0 95 | xargs -P 4 -I{} sh -c 'z=$(python3 -c "print(round(180+{}*3.75,2))"); kicad-cli pcb render --rotate "-62,0,$z" -w 1080 -h 1000 --zoom 0.8 -o "'"$V"'/spin/f$(printf %03d {}).png" "'"$P"'" >/dev/null 2>&1'
echo "pictures: $(ls "$V/spin" | wc -l) turntable frames, $(ls "$V/r" | wc -l) views in $V"
