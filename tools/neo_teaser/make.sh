#!/bin/bash
# One NEO teaser video: ./make.sh <fr|en|ar> <4x5|9x16> <work_dir> <out.mp4>   (run ./render.sh <work_dir> first)
# Music only, no voice: the track is media/teaser_neo_music.wav (music.py makes it again), at -14 LUFS.
set -eo pipefail
cd "$(dirname "$0")"; G=$1; F=$2; V=$(realpath "$3"); OUT=$(realpath -m "$4")
if [ "$G" = ar ] && [ ! -f "$V/NotoSansArabicLatin-Bold.ttf" ]; then
  python3 - "$V" <<'PY'
import sys
from fontTools.merge import Merger, Options
N = '/usr/share/fonts/truetype/noto/'
for w in ('Bold', 'Regular'):
    Merger(options=Options(drop_tables=['vmtx', 'vhea', 'MATH'])).merge(
        [N + 'NotoSansArabic-%s.ttf' % w, N + 'NotoSans-%s.ttf' % w]).save(sys.argv[1] + '/NotoSansArabicLatin-%s.ttf' % w)
PY
fi
rm -rf "$V/frames_${G}_$F"; python3 compose.py "$G" "$F" "$V"
ffmpeg -nostdin -v error -y -framerate 24 -i "$V/frames_${G}_$F/%04d.png" -i ../../media/teaser_neo_music.wav -map 0:v -map 1:a \
  -c:v libx264 -pix_fmt yuv420p -crf 18 -preset slow -af "loudnorm=I=-14:TP=-1.5:LRA=9" -ar 48000 -c:a aac -b:a 192k \
  -shortest -movflags +faststart "$OUT"
echo "$OUT: $(ffprobe -v error -show_entries format=duration,size -of csv=p=0 "$OUT")"
