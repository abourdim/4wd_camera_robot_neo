"""Assembly aid for the 3D viewer: every top-side part gets its value as a small flat label model
lying on top of its own 3D model, centred, 0.6 mm text (white strokes on a black plate).

One VRML file per part in kicad_parts/3dmodels/VALUES.3dshapes/<REF>.wrl, added to the footprint as an
extra 3D model. The top of the part comes from its own STEP / WRL models (highest point, after the
model's offset / rotation / scale), so the label sits just above the body, whatever the part.
Nothing here is plotted or sent to the fab. Re-running replaces the previous labels.

    python value_labels.py [board.kicad_pcb]
"""
import math
import os
import re
import sys

import pcbnew

TXT_H, TXT_T = 0.6, 0.1          # mm, as the user asked
PLATE_PAD = 0.15                 # black plate margin around the text, mm
LIFT = 0.02                      # gap above the body top, mm
DIR = 'kicad_parts/3dmodels/VALUES.3dshapes'
NO_VALUE = ('G', 'H', 'M', 'CST')    # logos, holes, motors / servos, caster: nothing to solder
WRL_UNIT = 2.54                  # KiCad VRML unit: 0.1 inch

_PT_STEP = re.compile(r"CARTESIAN_POINT\s*\(\s*'[^']*'\s*,\s*\(\s*([-\d.Ee+]+)\s*,\s*([-\d.Ee+]+)\s*,\s*([-\d.Ee+]+)\s*\)")
_PT_WRL = re.compile(r'(-?[\d.]+(?:[Ee][-+]?\d+)?)\s+(-?[\d.]+(?:[Ee][-+]?\d+)?)\s+(-?[\d.]+(?:[Ee][-+]?\d+)?)\s*[,\]]')
_cache = {}


def model_points(path):
    """Points of a STEP (mm) or VRML (0.1 inch -> mm) model; [] if unreadable."""
    if path in _cache:
        return _cache[path]
    pts = []
    try:
        s = open(path, encoding='utf-8', errors='ignore').read()
        if path.lower().endswith(('.step', '.stp')):
            pts = [tuple(map(float, m)) for m in _PT_STEP.findall(s)]
        elif path.lower().endswith('.wrl'):
            for block in re.findall(r'point\s*\[(.*?)\]', s, re.S):
                pts += [tuple(float(v) * WRL_UNIT for v in m) for m in _PT_WRL.findall(block + ',')]
    except OSError:
        pass
    _cache[path] = pts
    return pts


def resolve(fn, prj):
    fn = fn.replace('${KIPRJMOD}', prj)
    for var in ('KICAD9_3DMODEL_DIR', 'KICAD8_3DMODEL_DIR', 'KICAD7_3DMODEL_DIR', 'KICAD6_3DMODEL_DIR'):
        fn = fn.replace('${%s}' % var, os.environ.get(var, '/usr/share/kicad/3dmodels'))
    if not os.path.isabs(fn):
        fn = os.path.join(prj, fn)
    if not os.path.exists(fn):                       # the viewer falls back from .wrl to .step and back
        alt = os.path.splitext(fn)[0] + ('.step' if fn.endswith('.wrl') else '.wrl')
        if os.path.exists(alt):
            return alt
    return fn


def transform(p, m):
    """KiCad 3D viewer order: scale, rotate X, Y, Z (negative angles), then offset (mm)."""
    x, y, z = p[0] * m.m_Scale.x, p[1] * m.m_Scale.y, p[2] * m.m_Scale.z
    for ax, a in (('x', m.m_Rotation.x), ('y', m.m_Rotation.y), ('z', m.m_Rotation.z)):
        if not a:
            continue
        c, s = math.cos(math.radians(-a)), math.sin(math.radians(-a))
        if ax == 'x':
            y, z = y * c - z * s, y * s + z * c
        elif ax == 'y':
            x, z = x * c + z * s, -x * s + z * c
        else:
            x, y = x * c - y * s, x * s + y * c
    return x + m.m_Offset.x, y + m.m_Offset.y, z + m.m_Offset.z


def part_top(fp, prj):
    """(cx, cy, top_z, w, h) of the part's shown models in the footprint's 3D frame (mm, y up)."""
    pts = []
    for m in fp.Models():
        if not m.m_Show or DIR.split('/')[-1] in m.m_Filename:
            continue
        pts += [transform(p, m) for p in model_points(resolve(m.m_Filename, prj))]
    if not pts:
        return None
    xs, ys, zs = zip(*pts)
    zt = max(zs)
    # centre on the top part of the body (the highest 1 mm), so pins / leads do not pull it aside
    top = [(x, y) for x, y, z in pts if z >= zt - 1.0] or list(zip(xs, ys))
    tx, ty = zip(*top)
    return (min(tx) + max(tx)) / 2, (min(ty) + max(ty)) / 2, zt, max(tx) - min(tx), max(ty) - min(ty)


def text_segments(fp, value):
    """Stroke segments of the value in KiCad's font, centred on (0, 0), mm, y up."""
    t = pcbnew.PCB_TEXT(fp)
    t.SetText(value)
    t.SetTextSize(pcbnew.VECTOR2I(int(TXT_H * 1e6), int(TXT_H * 1e6)))
    t.SetTextThickness(int(TXT_T * 1e6))
    t.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_CENTER)
    t.SetVertJustify(pcbnew.GR_TEXT_V_ALIGN_CENTER)
    t.SetPosition(pcbnew.VECTOR2I(0, 0))
    segs = []
    shape = t.GetEffectiveTextShape()             # keep it alive: the sub-shapes point into it
    subs = shape.GetSubshapes()
    for i in range(len(subs)):                     # by index: iterating would Cast() each one
        sub = subs[i]
        if sub.Type() == pcbnew.SH_SEGMENT:
            s = pcbnew.Cast_to_SHAPE_SEGMENT(sub).GetSeg()
            segs.append(((s.A.x / 1e6, -s.A.y / 1e6), (s.B.x / 1e6, -s.B.y / 1e6)))
    return segs


def label_wrl(segs, ang, cx, cy, z):
    """VRML: black plate + white strokes (quads and round joints, all convex faces)."""
    c, s = math.cos(math.radians(ang)), math.sin(math.radians(ang))

    def place(x, y, zz):
        return ((cx + x * c - y * s) / WRL_UNIT, (cy + x * s + y * c) / WRL_UNIT, zz / WRL_UNIT)

    xs = [v[0] for sg in segs for v in sg]; ys = [v[1] for sg in segs for v in sg]
    r = TXT_T / 2
    x0, x1 = min(xs) - r - PLATE_PAD, max(xs) + r + PLATE_PAD
    y0, y1 = min(ys) - r - PLATE_PAD, max(ys) + r + PLATE_PAD
    plate = [place(x, y, z + 0.01) for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1))]

    zt = z + 0.03
    faces, pts = [], []

    def poly(vs):
        faces.append(list(range(len(pts), len(pts) + len(vs))))
        pts.extend(place(x, y, zt) for x, y in vs)

    for (ax, ay), (bx, by) in segs:
        dx, dy = bx - ax, by - ay
        ln = math.hypot(dx, dy)
        if ln > 1e-6:
            nx, ny = -dy / ln * r, dx / ln * r
            poly([(ax - nx, ay - ny), (bx - nx, by - ny), (bx + nx, by + ny), (ax + nx, ay + ny)])   # counter-clockwise: faces up
        for px, py in ((ax, ay), (bx, by)):
            poly([(px + r * math.cos(k * math.pi / 4), py + r * math.sin(k * math.pi / 4)) for k in range(8)])

    def shape(color, emis, p, f):
        return ('Shape {\n  appearance Appearance { material Material { diffuseColor %s emissiveColor %s '
                'specularColor 0 0 0 shininess 0 } }\n  geometry IndexedFaceSet { solid FALSE\n'
                '    coord Coordinate { point [\n%s\n    ] }\n    coordIndex [\n%s\n    ] } }\n') % (
            color, emis, ',\n'.join('%.5f %.5f %.5f' % q for q in p), ',\n'.join(' '.join(map(str, fi)) + ' -1' for fi in f))

    return ('#VRML V2.0 utf8\n# value label, generated by scripts/value_labels.py\n'
            + shape('0.05 0.05 0.05', '0.02 0.02 0.02', plate, [[0, 1, 2, 3]])
            + shape('1 1 1', '0.6 0.6 0.6', pts, faces))


def add_value_labels(board, prj):
    """Returns (labelled, refs with no 3D model to sit on)."""
    out = os.path.join(prj, DIR)
    os.makedirs(out, exist_ok=True)
    for f in os.listdir(out):
        if f.endswith('.wrl'):
            os.remove(os.path.join(out, f))
    done, skipped = 0, []
    for fp in board.GetFootprints():
        ms = fp.Models()
        for i in reversed(range(len(ms))):           # drop labels from an earlier run
            if DIR.split('/')[-1] in ms[i].m_Filename:
                ms.erase(ms.begin() + i)
        ref = fp.GetReference()
        if fp.IsFlipped() or ref.rstrip('0123456789') in NO_VALUE or not fp.GetValue().strip():
            continue
        top = part_top(fp, prj)
        if top is None:
            skipped.append(ref); continue
        cx, cy, zt, w, h = top
        segs = text_segments(fp, fp.GetValue().strip())
        if not segs:
            skipped.append(ref); continue
        ang = 0 if w >= h else 90                    # along the body's long side ...
        world = (ang + fp.GetOrientationDegrees()) % 360
        if 90 < world <= 270:                        # ... and readable from the board's front edge
            ang += 180
        open(os.path.join(out, ref + '.wrl'), 'w').write(label_wrl(segs, ang, cx, cy, zt + LIFT))
        m = pcbnew.FP_3DMODEL()
        m.m_Filename = '${KIPRJMOD}/%s/%s.wrl' % (DIR, ref)
        m.m_Show = True
        ms.push_back(m)
        done += 1
    return done, skipped


if __name__ == '__main__':
    here = os.path.dirname(os.path.abspath(__file__))
    pcb = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, '..', '4wd_camera_robot_neo.kicad_pcb')
    pcb = os.path.abspath(pcb)
    b = pcbnew.LoadBoard(pcb)
    n, skipped = add_value_labels(b, os.path.dirname(pcb))
    b.Save(pcb)
    print('value labels:', n, '| no 3D model:', skipped)
