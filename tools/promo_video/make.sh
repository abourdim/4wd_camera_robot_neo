#!/bin/bash
# Promo video: ./make.sh <fr|en|ar> <work_dir> <out.mp4>   (run ./render_layers.sh <work_dir>/layers first)
# All three voices are made on this computer with Piper. The kit's venv was built for Python 3.10, which Ubuntu 24.04 no longer has,
# so it runs with the Python 3.10 inside the core22 snap.
set -eo pipefail
cd "$(dirname "$0")"; G=$1; V=$(realpath "$2"); OUT=$(realpath -m "$3")
S=~/.claude/skills/skill-kit-atelier/scripts; SNAP=/snap/core22/current/usr
M=~/Desktop/00_khedma/teasers/tools/voix-piper
case $G in fr) VOICE=fr_FR-tom-medium; SPEED=1.0;; en) VOICE=en_US-ryan-medium; SPEED=1.0;; ar) VOICE=ar_JO-kareem-medium; SPEED=0.88;; esac
piper(){ PYTHONHOME=$SNAP PYTHONPATH=~/.local/share/skill-kit-atelier/venv/lib/python3.10/site-packages $SNAP/bin/python3.10 -s -m piper_tts "$@"; }
mkdir -p "$V/vo"
[ -f "$V/music.wav" ] || python3 $S/music.py doux "$V/music.wav"
k=0
while IFS= read -r line; do
  k=$((k+1)); r="$V/vo/raw_${G}_$k"
  printf '%s' "$line" | piper -m $M/$VOICE.onnx -f "$r.wav" --length-scale $SPEED --sentence-silence 0.18 2>/dev/null
  ffmpeg -nostdin -y -loglevel error -i "$r.wav" -ac 1 -ar 48000 "$V/vo/${G}_neo_$k.wav"
  echo "voice $k: $(ffprobe -v error -show_entries format=duration -of csv=p=0 "$V/vo/${G}_neo_$k.wav") s"
done < "voice_$G.txt"
lufs(){ ffmpeg -nostdin -hide_banner -i "$1" -af ebur128 -f null - 2>&1 | grep -E '^\s+I:' | tail -1 | awk '{print $2}'; }
python3 $S/mixvo.py "$V/music.wav" $G neo "$V/mix0_$G.wav" 0 "$V/vo" >/dev/null
python3 $S/mixvo.py "$V/music.wav" $G neo "$V/mix_$G.wav" "$(python3 -c "print(round(-14-($(lufs "$V/mix0_$G.wav")),2))")" "$V/vo"
python3 frames.py $G "$V/layers" | ffmpeg -nostdin -y -loglevel error -f rawvideo -pix_fmt rgb24 -s 1080x1920 -r 30 -i - -i "$V/mix_$G.wav" \
  -map 0:v -map 1:a -c:v libx264 -preset medium -crf 19 -pix_fmt yuv420p -c:a aac -b:a 192k -shortest -movflags +faststart "$V/out_$G.mp4"
mv "$V/out_$G.mp4" "$OUT"
echo "$OUT: $(ffprobe -v error -show_entries format=duration,size -of csv=p=0 "$OUT"), $(lufs "$OUT") LUFS"
