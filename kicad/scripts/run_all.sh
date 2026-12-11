#!/bin/bash
# full rebuild: pin-swap search, schematic, board, exports
set -e
KP="C:/Program Files/KiCad/9.0/bin/python.exe"; K="C:/Program Files/KiCad/9.0/bin/kicad-cli.exe"
D="D:/work/dev/16_workshop/1000_share/01_new_design/kicad"
export PYTHONIOENCODING=utf-8 PYTHONUNBUFFERED=1
if [ "$1" = "swap" ]; then
  rm -f pinswap.json
  python gen_sch.py | tail -1
  OPT_SWAP=1 "$KP" -u gen_pcb.py 2>&1 | grep --line-buffered -av "^field\|duplicate image"
fi
python gen_sch.py | tail -1
"$KP" -u gen_pcb.py 2>&1 | grep --line-buffered -av "^field\|duplicate image"
cd "$D"
"$K" sch erc --severity-all -o outputs/erc.rpt 4wd_camera_robot_neo.kicad_sch >/dev/null 2>&1 || true
echo "ERC: $(grep -c '^\[' outputs/erc.rpt) items"
"$K" sch export netlist -o outputs/4wd_camera_robot_neo.net 4wd_camera_robot_neo.kicad_sch >/dev/null
"$K" sch export pdf -o outputs/4wd_camera_robot_neo_schematic.pdf 4wd_camera_robot_neo.kicad_sch >/dev/null
"$K" pcb drc --severity-all --schematic-parity -o outputs/drc.rpt 4wd_camera_robot_neo.kicad_pcb >/dev/null 2>&1 || true
echo "DRC:"; grep -o "^\[[a-z_]*\]" outputs/drc.rpt | sort | uniq -c
grep -i "parity\|Found" outputs/drc.rpt | head -5
for v in top bottom; do "$K" pcb render --side $v -w 1600 -h 2000 -o outputs/renders/render_$v.png 4wd_camera_robot_neo.kicad_pcb >/dev/null 2>&1; done
"$K" pcb render --rotate "-45,0,45" -w 1600 -h 1200 -o outputs/renders/render_iso.png 4wd_camera_robot_neo.kicad_pcb >/dev/null 2>&1
echo DONE
