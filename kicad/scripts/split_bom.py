"""Split production/bom.csv (Fabrication Toolkit output) into
production/bom_cms.csv (surface-mount parts) and production/bom_tht.csv
(through-hole parts), using each footprint's SMD / through-hole attribute
from the board. Board-only and exclude-from-BOM footprints are skipped.

Run with KiCad's Python from the kicad/ folder after the Fabrication Toolkit:
    "C:/Program Files/KiCad/9.0/bin/python.exe" scripts/split_bom.py
"""
import csv
import io
import sys

import pcbnew

BOARD = '4wd_camera_robot_neo.kicad_pcb'
SRC = 'production/bom.csv'

b = pcbnew.LoadBoard(BOARD)
kind = {}
for f in b.GetFootprints():
    a = f.GetAttributes()
    if a & (pcbnew.FP_EXCLUDE_FROM_BOM | pcbnew.FP_BOARD_ONLY):
        continue
    if a & pcbnew.FP_SMD:
        kind[f.GetReference()] = 'cms'
    elif a & pcbnew.FP_THROUGH_HOLE:
        kind[f.GetReference()] = 'tht'

rows = list(csv.reader(io.open(SRC, encoding='utf-8-sig')))
header, body = rows[0], rows[1:]
seen = set()
for k in ('cms', 'tht'):
    out, n = [], 0
    for r in body:
        refs = [x.strip() for x in r[0].split(',')]
        seen.update(refs)
        keep = [x for x in refs if kind.get(x) == k]
        if keep:
            r = list(r)
            r[0], r[2] = ', '.join(keep), str(len(keep))
            out.append(r)
            n += len(keep)
    with io.open('production/bom_%s.csv' % k, 'w', encoding='utf-8-sig', newline='') as fh:
        w = csv.writer(fh, lineterminator='\n')
        w.writerow(header)
        w.writerows(out)
    print('bom_%s.csv: %d lines, %d parts' % (k, len(out), n))

missing = sorted(set(kind) - seen)
if missing:
    print('not in bom.csv:', ', '.join(missing))
    sys.exit(1)
