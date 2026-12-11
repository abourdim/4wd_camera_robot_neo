"""Switch the 3D wheels on M3-M6 between mecanum and plain.

    python scripts/set_mecanum.py mecanum   # show mecanum, hide plain (default)
    python scripts/set_mecanum.py plain     # show plain, hide mecanum

Run from the kicad/ folder with KiCad closed. M3 (FL) and M6 (RR) use hand A,
M4 (FR) and M5 (RL) use hand B, so the top rollers form an X seen from above.
Swap A and B in HAND for the opposite (O seen from above) layout.
Plain text edit of the board file; no pcbnew needed.
"""
import io
import re
import sys

F = '4wd_camera_robot_neo.kicad_pcb'
HAND = {'M3': 'A', 'M4': 'B', 'M5': 'B', 'M6': 'A'}
D = '${KIPRJMOD}/kicad_parts/3dmodels/WHEEL.3dshapes/'
PLAIN = D + 'Wheel_N20_43x19mm_D3.step'

mode = sys.argv[1] if len(sys.argv) > 1 else 'mecanum'
s = io.open(F, encoding='utf-8', newline='').read()
nl = '\r\n' if '\r\n' in s else '\n'


def block_end(t, i):
    d = 0
    for k in range(i, len(t)):
        if t[k] == '(':
            d += 1
        elif t[k] == ')':
            d -= 1
            if d == 0:
                return k + 1


def model(path, hide):
    h = '\t\t\t(hide yes)' + nl if hide else ''
    return ('(model "%s"%s%s\t\t\t(offset%s\t\t\t\t(xyz -19.9 0 0)%s\t\t\t)%s\t\t\t(scale%s\t\t\t\t(xyz 1 1 1)%s\t\t\t)%s'
            '\t\t\t(rotate%s\t\t\t\t(xyz 0 0 0)%s\t\t\t)%s\t\t)') % ((path, nl, h) + (nl,) * 9)


out, pos = [], 0
for m in re.finditer(r'\(footprint "[^"]*N20_Bracket_Motor_Wheel43"', s):
    start = m.start()
    end = block_end(s, start)
    fp = s[start:end]
    ref = re.search(r'\(property "Reference" "([^"]+)"', fp).group(1)
    if ref not in HAND:
        continue
    # drop existing wheel models, then add both back with the wanted visibility
    for mm in list(re.finditer(r'\(model "[^"]*(Wheel_N20_43x19mm_D3\.step|Mecanum_N20_43x19mm_[AB]\.wrl)"', fp))[::-1]:
        a = fp.rfind(nl, 0, mm.start()) + len(nl)
        b = block_end(fp, mm.start())
        fp = fp[:a] + fp[b + len(nl):]
    last = fp.rstrip().rfind(')')
    ins = ('\t\t' + model(PLAIN, mode != 'plain') + nl + '\t\t'
           + model(D + 'Mecanum_N20_43x19mm_%s.wrl' % HAND[ref], mode == 'plain') + nl + '\t')
    fp = fp[:last].rstrip('\t') + ins + fp[last:]
    out.append(s[pos:start] + fp)
    pos = end
    print(ref, 'mecanum' if mode != 'plain' else 'plain', HAND[ref])
out.append(s[pos:])
io.open(F, 'w', encoding='utf-8', newline='').write(''.join(out))
