"""Export the board for the assembly web app (docs/assembly/board.js).

The data is a script (window.BOARD = {...}) rather than JSON, so the page also works
when index.html is opened straight from disk (browsers block fetch() on file://).

Board outline, tracks, vias, silkscreen strokes, and for every footprint its value, side,
body outline (F.Fab, else courtyard), pads and pin-1 position.  Coordinates in mm, board frame.

    python3 scripts/export_assembly.py        (from the kicad/ folder)
"""
import json, math, os, sys
import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
PCB = os.path.join(HERE, '..', '4wd_camera_robot_neo.kicad_pcb')
OUT = os.path.join(HERE, '..', '..', 'docs', 'assembly', 'board.js')
mm = lambda v: round(v / 1e6, 2)


def poly_points(sps):
    """Outer outlines of a SHAPE_POLY_SET as lists of [x, y]."""
    out = []
    for i in range(sps.OutlineCount()):
        o = sps.Outline(i)
        out.append([[mm(o.CPoint(k).x), mm(o.CPoint(k).y)] for k in range(o.PointCount())])
    return out


def strokes(shape, segs, polys):
    """Flatten a KiCad SHAPE (compound, segment, arc, circle, poly...) into segments/polygons."""
    t = shape.Type()
    if t == pcbnew.SH_COMPOUND:
        shape = pcbnew.Cast_to_SHAPE_COMPOUND(shape)
        subs = shape.GetSubshapes()
        for i in range(len(subs)):                     # by index: iterating would Cast() each one
            strokes(subs[i], segs, polys)
    elif t == pcbnew.SH_SEGMENT:
        sh = pcbnew.Cast_to_SHAPE_SEGMENT(shape)
        s = sh.GetSeg()
        segs.append([mm(s.A.x), mm(s.A.y), mm(s.B.x), mm(s.B.y), mm(sh.GetWidth())])
    elif t == pcbnew.SH_ARC:
        sh = pcbnew.Cast_to_SHAPE_ARC(shape)
        ch = sh.ConvertToPolyline(5000)
        for k in range(ch.PointCount() - 1):
            a, b = ch.CPoint(k), ch.CPoint(k + 1)
            segs.append([mm(a.x), mm(a.y), mm(b.x), mm(b.y), mm(sh.GetWidth())])
    elif t == pcbnew.SH_CIRCLE:
        sh = pcbnew.Cast_to_SHAPE_CIRCLE(shape)
        c, r = sh.GetCenter(), sh.GetRadius()
        n = 24
        for k in range(n):
            a1, a2 = 2 * math.pi * k / n, 2 * math.pi * (k + 1) / n
            segs.append([mm(c.x + r * math.cos(a1)), mm(c.y + r * math.sin(a1)),
                         mm(c.x + r * math.cos(a2)), mm(c.y + r * math.sin(a2)), 0.12])
    elif t == pcbnew.SH_LINE_CHAIN:
        sh = pcbnew.Cast_to_SHAPE_LINE_CHAIN(shape)
        for k in range(sh.PointCount() - 1):
            a, b = sh.CPoint(k), sh.CPoint(k + 1)
            segs.append([mm(a.x), mm(a.y), mm(b.x), mm(b.y), 0.12])
    elif t == pcbnew.SH_RECT:
        sh = pcbnew.Cast_to_SHAPE_RECT(shape)
        p, s = sh.GetPosition(), sh.GetSize()
        x0, y0, x1, y1 = p.x, p.y, p.x + s.x, p.y + s.y
        for a, b in (((x0, y0), (x1, y0)), ((x1, y0), (x1, y1)), ((x1, y1), (x0, y1)), ((x0, y1), (x0, y0))):
            segs.append([mm(a[0]), mm(a[1]), mm(b[0]), mm(b[1]), mm(sh.GetWidth())])
    elif t == pcbnew.SH_POLY_SET:
        polys.extend(poly_points(pcbnew.Cast_to_SHAPE_POLY_SET(shape)))
    elif t == pcbnew.SH_SIMPLE:
        sh = pcbnew.Cast_to_SHAPE_SIMPLE(shape)
        polys.append([[mm(sh.CPoint(k).x), mm(sh.CPoint(k).y)] for k in range(sh.PointCount())])


def item_strokes(item, layer, segs, polys):
    if isinstance(item, (pcbnew.PCB_TEXT, pcbnew.PCB_FIELD)) or item.GetClass() in ('PCB_TEXT', 'PCB_FIELD'):
        if not item.IsVisible():
            return
        sh = item.GetEffectiveTextShape()
    else:
        sh = item.GetEffectiveShape(layer)
    strokes(sh, segs, polys)
    del sh


def body_rect(fp, side):
    """Body rectangle (4 corners) from F.Fab / B.Fab, else the courtyard, in the footprint's own frame."""
    fab = pcbnew.F_Fab if side == 'F' else pcbnew.B_Fab
    crt = pcbnew.F_CrtYd if side == 'F' else pcbnew.B_CrtYd
    th = math.radians(fp.GetOrientationDegrees())
    u = (math.cos(th), -math.sin(th))     # footprint +x, in board coordinates
    v = (math.sin(th), math.cos(th))      # footprint +y
    pos = fp.GetPosition()
    pts = []
    for layer in (fab, crt):
        for it in fp.GraphicalItems():
            if it.GetLayer() != layer or it.GetClass() in ('PCB_TEXT', 'PCB_FIELD'):
                continue
            segs, polys = [], []
            sh = it.GetEffectiveShape(layer)
            strokes(sh, segs, polys)
            for s in segs:
                pts += [(s[0], s[1]), (s[2], s[3])]
            for p in polys:
                pts += [tuple(q) for q in p]
        if pts:
            shrink = 0.0 if layer == fab else 0.25
            break
    if not pts:
        bb = fp.GetBoundingBox(False)
        pts = [(mm(bb.GetLeft()), mm(bb.GetTop())), (mm(bb.GetRight()), mm(bb.GetBottom()))]
        shrink = 0.0
    px, py = pos.x / 1e6, pos.y / 1e6
    us = [(x - px) * u[0] + (y - py) * u[1] for x, y in pts]
    vs = [(x - px) * v[0] + (y - py) * v[1] for x, y in pts]
    u0, u1, v0, v1 = min(us) + shrink, max(us) - shrink, min(vs) + shrink, max(vs) - shrink
    corners = []
    for a, b in ((u0, v0), (u1, v0), (u1, v1), (u0, v1)):
        corners.append([round(px + a * u[0] + b * v[0], 2), round(py + a * u[1] + b * v[1], 2)])
    return corners, round(u1 - u0, 2), round(v1 - v0, 2)


SHAPES = {pcbnew.PAD_SHAPE_RECT: 'r', pcbnew.PAD_SHAPE_CIRCLE: 'c', pcbnew.PAD_SHAPE_OVAL: 'o',
          pcbnew.PAD_SHAPE_ROUNDRECT: 'rr', pcbnew.PAD_SHAPE_TRAPEZOID: 'r', pcbnew.PAD_SHAPE_CHAMFERED_RECT: 'rr',
          pcbnew.PAD_SHAPE_CUSTOM: 'cu'}


def lcsc_numbers():
    """Designator -> LCSC part number (or note) from production/bom.csv."""
    import csv
    out = {}
    with open(os.path.join(HERE, '..', 'production', 'bom.csv'), encoding='utf-8-sig', newline='') as f:
        for row in csv.DictReader(f):
            for ref in row['Designator'].split(','):
                out[ref.strip()] = row['LCSC Part #'].strip()
    return out


def main():
    b = pcbnew.LoadBoard(PCB)
    lcsc = lcsc_numbers()
    bb = b.GetBoardEdgesBoundingBox()
    outline = pcbnew.SHAPE_POLY_SET()
    b.GetBoardPolygonOutlines(outline)
    data = {'box': [mm(bb.GetLeft()), mm(bb.GetTop()), mm(bb.GetWidth()), mm(bb.GetHeight())],
            'outline': poly_points(outline), 'holes': [],
            'tracks': {'F': [], 'B': []}, 'vias': [], 'silk': {'F': [], 'B': []}, 'silkpoly': {'F': [], 'B': []},
            'parts': []}
    for i in range(outline.OutlineCount()):
        for h in range(outline.HoleCount(i)):
            o = outline.CHole(i, h)
            data['holes'].append([[mm(o.CPoint(k).x), mm(o.CPoint(k).y)] for k in range(o.PointCount())])

    for t in b.GetTracks():
        if t.GetClass() == 'PCB_VIA':
            data['vias'].append([mm(t.GetPosition().x), mm(t.GetPosition().y), mm(t.GetWidth(pcbnew.F_Cu)), mm(t.GetDrillValue())])
            continue
        side = 'F' if t.GetLayer() == pcbnew.F_Cu else 'B' if t.GetLayer() == pcbnew.B_Cu else None
        if not side:
            continue
        if t.GetClass() == 'PCB_ARC':
            segs = []
            sh = t.GetEffectiveShape(t.GetLayer())
            strokes(sh, segs, [])
            data['tracks'][side] += [s[:4] + [mm(t.GetWidth())] for s in segs]
        else:
            data['tracks'][side].append([mm(t.GetStart().x), mm(t.GetStart().y), mm(t.GetEnd().x), mm(t.GetEnd().y), mm(t.GetWidth())])

    for side, layer in (('F', pcbnew.F_SilkS), ('B', pcbnew.B_SilkS)):
        items = [d for d in b.GetDrawings() if d.GetLayer() == layer]
        for fp in b.GetFootprints():
            if str(fp.GetReference()).startswith('G'):       # QR logos: drawn as a plain square
                continue
            items += [g for g in fp.GraphicalItems() if g.GetLayer() == layer]
            items += [f for f in (fp.Reference(),) if f.GetLayer() == layer]
        for it in items:
            item_strokes(it, layer, data['silk'][side], data['silkpoly'][side])

    for fp in b.GetFootprints():
        ref = str(fp.GetReference())
        side = 'B' if fp.IsFlipped() else 'F'
        corners, w, h = body_rect(fp, side)
        pads, pin1 = [], None
        for p in fp.Pads():
            if not p.IsOnCopperLayer():
                continue
            num = str(p.GetNumber())
            sz = p.GetSize(pcbnew.F_Cu) if hasattr(p, 'GetSize') else p.GetSize()
            shape = SHAPES.get(p.GetShape(pcbnew.F_Cu) if p.GetAttribute() != pcbnew.PAD_ATTRIB_SMD or True else p.GetShape(), 'r')
            pd = {'x': mm(p.GetPosition().x), 'y': mm(p.GetPosition().y), 'w': mm(sz.x), 'h': mm(sz.y),
                  'a': round(p.GetOrientationDegrees(), 1), 's': shape, 'n': num, 'net': str(p.GetNetname())}
            if p.GetAttribute() in (pcbnew.PAD_ATTRIB_PTH, pcbnew.PAD_ATTRIB_NPTH):
                pd['d'] = mm(p.GetDrillSize().x)
                pd['np'] = p.GetAttribute() == pcbnew.PAD_ATTRIB_NPTH
            if shape == 'cu':
                ps = pcbnew.SHAPE_POLY_SET()
                p.TransformShapeToPolygon(ps, pcbnew.F_Cu if side == 'F' else pcbnew.B_Cu, 0, 5000, pcbnew.ERROR_INSIDE)
                pd['poly'] = poly_points(ps)
            pads.append(pd)
            if pin1 is None and num in ('1', 'A1'):
                pin1 = [pd['x'], pd['y']]
        data['parts'].append({
            'ref': ref, 'val': str(fp.GetValue()), 'lcsc': lcsc.get(ref, ''), 'fp': str(fp.GetFPID().GetLibItemName()), 'side': side,
            'x': mm(fp.GetPosition().x), 'y': mm(fp.GetPosition().y), 'rot': round(fp.GetOrientationDegrees(), 1),
            'tht': bool(fp.GetAttributes() & pcbnew.FP_THROUGH_HOLE), 'dnp': fp.IsDNP(), 'nobom': fp.IsExcludedFromBOM(),
            'body': corners, 'bw': w, 'bh': h, 'pin1': pin1, 'pads': pads})

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, 'w') as f:
        f.write('window.BOARD = ')
        json.dump(data, f, separators=(',', ':'))
        f.write(';\n')
    print('parts', len(data['parts']), 'tracks', len(data['tracks']['F']) + len(data['tracks']['B']),
          'silk', len(data['silk']['F']) + len(data['silk']['B']), 'bytes', os.path.getsize(OUT))


if __name__ == '__main__':
    main()
