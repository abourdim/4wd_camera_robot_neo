#!/bin/bash
# Board layers and logo as transparent PNGs, with headless Chrome. Usage: ./render_layers.sh <layers_dir>
set -e
cd "$(dirname "$0")"; mkdir -p "$1"; L=$(realpath "$1")
node layers.js "$L"
cp ~/Desktop/00_khedma/teasers/assets/logo_wdiy.svg "$L/logo.svg"
H=$(grep -o 'height="[0-9]*"' "$L/base.svg" | head -1 | tr -dc 0-9)
for f in base m{0..15} h{0..15} logo; do   # window taller than the picture: headless Chrome's page area is shorter than its window
  timeout 60 google-chrome --headless=new --disable-gpu --hide-scrollbars --force-device-scale-factor=1 \
    --default-background-color=00000000 --window-size=2000,$((H + 300)) --screenshot="$L/$f.png" "file://$L/$f.svg" >/dev/null 2>&1
done
python3 - "$L" "$H" <<'PY'
import sys
from PIL import Image
L, H = sys.argv[1], int(sys.argv[2])
for n in ['base'] + [f'm{k}' for k in range(16)] + [f'h{k}' for k in range(16)]:
    Image.open(f'{L}/{n}.png').convert('RGBA').crop((0, 0, 2000, H)).save(f'{L}/{n}.png')
im = Image.open(f'{L}/logo.png').convert('RGBA'); im.crop(im.getchannel('A').getbbox()).save(f'{L}/logo.png')
PY
