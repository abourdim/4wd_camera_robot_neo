"""Place every footprint reference at 0.6 mm where it overlaps no pad, no silk line, no other label
and stays on the board. Greedy: big parts first, candidates around the courtyard, nearest first."""
import pcbnew

REF_H, REF_T = 0.6, 0.1
GAP = 0.15


def mm(v): return int(round(v * 1e6))
def tomm(v): return v / 1e6


def box(b, grow=0.0):
    return (tomm(b.GetLeft()) - grow, tomm(b.GetTop()) - grow, tomm(b.GetRight()) + grow, tomm(b.GetBottom()) + grow)


def inter(a, b):
    return max(0.0, min(a[2], b[2]) - max(a[0], b[0])) * max(0.0, min(a[3], b[3]) - max(a[1], b[1]))


def seg_boxes(sh):
    """Silk shape -> list of thin boxes (outlines as edges, not filled areas)."""
    w = tomm(sh.GetWidth()) / 2 + 0.05
    t = sh.GetShape()
    if t == pcbnew.SHAPE_T_SEGMENT:
        s, e = sh.GetStart(), sh.GetEnd()
        if s.x != e.x and s.y != e.y:          # diagonal: cut into small pieces
            out = []
            n = 6
            for i in range(n):
                x0 = s.x + (e.x - s.x) * i / n; y0 = s.y + (e.y - s.y) * i / n
                x1 = s.x + (e.x - s.x) * (i + 1) / n; y1 = s.y + (e.y - s.y) * (i + 1) / n
                out.append((tomm(min(x0, x1)) - w, tomm(min(y0, y1)) - w, tomm(max(x0, x1)) + w, tomm(max(y0, y1)) + w))
            return out
        return [(tomm(min(s.x, e.x)) - w, tomm(min(s.y, e.y)) - w, tomm(max(s.x, e.x)) + w, tomm(max(s.y, e.y)) + w)]
    if t == pcbnew.SHAPE_T_RECT:
        l, tp, r, b = box(sh.GetBoundingBox())
        return [(l, tp, r, tp + 2 * w), (l, b - 2 * w, r, b), (l, tp, l + 2 * w, b), (r - 2 * w, tp, r, b)]
    return [box(sh.GetBoundingBox(), 0.05)]


def place_refs(board, outlines):
    """outlines: list of (x0, y0, x1, y1) board rectangles (board units mm, absolute)."""
    fps = list(board.GetFootprints())
    for fp in fps:                      # values belong on the fab layer, not the silkscreen
        v = fp.Value()
        if v.GetLayer() in (pcbnew.F_SilkS, pcbnew.B_SilkS):
            v.SetLayer(pcbnew.B_Fab if fp.IsFlipped() else pcbnew.F_Fab)
    hard = {pcbnew.F_SilkS: [], pcbnew.B_SilkS: []}
    soft = {pcbnew.F_SilkS: [], pcbnew.B_SilkS: []}
    crt = {}
    for fp in fps:
        side = pcbnew.B_SilkS if fp.IsFlipped() else pcbnew.F_SilkS
        for p in fp.Pads():
            b = box(p.GetBoundingBox(), 0.15)
            if p.IsOnLayer(pcbnew.F_Cu) or p.GetAttribute() in (pcbnew.PAD_ATTRIB_PTH, pcbnew.PAD_ATTRIB_NPTH):
                hard[pcbnew.F_SilkS].append((fp, b))
            if p.IsOnLayer(pcbnew.B_Cu) or p.GetAttribute() in (pcbnew.PAD_ATTRIB_PTH, pcbnew.PAD_ATTRIB_NPTH):
                hard[pcbnew.B_SilkS].append((fp, b))
        for g in fp.GraphicalItems():
            if g.GetClass() in ('PCB_SHAPE', 'FP_SHAPE') and g.GetLayer() in hard:
                for b in seg_boxes(g):
                    hard[g.GetLayer()].append((fp, b))
            elif g.GetClass() in ('PCB_TEXT', 'FP_TEXT') and g.GetLayer() in hard and g.IsVisible():
                hard[g.GetLayer()].append((fp, box(g.GetBoundingBox(), 0.1)))
        c = fp.GetCourtyard(pcbnew.B_CrtYd if fp.IsFlipped() else pcbnew.F_CrtYd)
        cb = box(c.BBox()) if c.OutlineCount() else box(fp.GetBoundingBox(False, False))
        crt[fp.GetReference()] = cb
        soft[side].append((fp, cb))

    def on_board(b):
        return any(b[0] >= o[0] + 0.3 and b[1] >= o[1] + 0.3 and b[2] <= o[2] - 0.3 and b[3] <= o[3] - 0.3 for o in outlines)

    order = sorted(fps, key=lambda f: -(crt[f.GetReference()][2] - crt[f.GetReference()][0]) * (crt[f.GetReference()][3] - crt[f.GetReference()][1]))
    bad = []
    for fp in order:
        ref = fp.Reference()
        if not ref.IsVisible() or fp.GetReference()[:1] == 'M' and fp.GetReference()[1:].isdigit():
            continue
        side = pcbnew.B_SilkS if fp.IsFlipped() else pcbnew.F_SilkS
        if ref.GetLayer() not in (pcbnew.F_SilkS, pcbnew.B_SilkS):
            continue
        ref.SetTextSize(pcbnew.VECTOR2I(mm(REF_H), mm(REF_H)))
        ref.SetTextThickness(mm(REF_T))
        best = None
        for ang in (0, 90):
            ref.SetTextAngleDegrees(ang)
            ref.SetPosition(pcbnew.VECTOR2I(0, 0))
            b0 = box(ref.GetBoundingBox())
            tw, th = b0[2] - b0[0], b0[3] - b0[1]
            dx0, dy0 = -(b0[0] + b0[2]) / 2, -(b0[1] + b0[3]) / 2     # bbox centre -> anchor offset
            l, t, r, b = crt[fp.GetReference()]
            cx, cy = (l + r) / 2, (t + b) / 2
            cands = []
            for k in range(0, 20):
                d = GAP + k * 0.35
                cands += [(cx, t - d - th / 2), (cx, b + d + th / 2), (l - d - tw / 2, cy), (r + d + tw / 2, cy),
                          (l + tw / 2, t - d - th / 2), (r - tw / 2, t - d - th / 2), (l + tw / 2, b + d + th / 2), (r - tw / 2, b + d + th / 2),
                          (l - d - tw / 2, t + th / 2), (r + d + tw / 2, t + th / 2), (l - d - tw / 2, b - th / 2), (r + d + tw / 2, b - th / 2)]
            if len(fp.Pads()) >= 8:
                cands.insert(4, (cx, cy))        # inside a chip body, between its pad rows
            for i, (x, y) in enumerate(cands):
                tb = (x - tw / 2, y - th / 2, x + tw / 2, y + th / 2)
                if not on_board(tb):
                    continue
                h = sum(1 for _, o in hard[side] if inter(tb, o) > 0)
                s = sum(inter(tb, o) for f2, o in soft[side] if f2 is not fp)
                score = h * 1000 + s * 20 + i * 0.01 + ang * 0.05     # horizontal preferred
                if best is None or score < best[0]:
                    best = (score, tb, x + dx0, y + dy0, h, ang)
                if score < 1:
                    break
            if best is not None and best[0] < 1:
                break
        if best is None:
            bad.append(fp.GetReference()); continue
        _, tb, x, y, h, ang = best
        ref.SetTextAngleDegrees(ang)
        if h:
            bad.append(fp.GetReference())
        ref.SetPosition(pcbnew.VECTOR2I(mm(x), mm(y)))
        hard[side].append((fp, (tb[0] - 0.1, tb[1] - 0.1, tb[2] + 0.1, tb[3] + 0.1)))
    return bad




VAL_H, VAL_T = 0.6, 0.1
VAL_LAYER = pcbnew.Cmts_User          # User.Comments: shown in the 3D viewer, not sent to the fab
NO_VALUE = ('G', 'H', 'M', 'CST')     # logos, holes, motors / servos, caster: nothing to solder


def body_box(fp):
    """Where the part's 3D model sits, seen from above: its F.Fab outline joined with its courtyard
    (less the courtyard margin). Parts without a courtyard (ESP32-CAM) still have a fab outline."""
    side_fab = pcbnew.B_Fab if fp.IsFlipped() else pcbnew.F_Fab
    side_crt = pcbnew.B_CrtYd if fp.IsFlipped() else pcbnew.F_CrtYd
    bs = [box(g.GetBoundingBox()) for g in fp.GraphicalItems() if g.GetClass() == 'PCB_SHAPE' and g.GetLayer() == side_fab]
    c = fp.GetCourtyard(side_crt)
    if c.OutlineCount():
        bs.append(box(c.BBox(), -0.25))
    if not bs:
        bs.append(box(fp.GetBoundingBox(False, False)))
    return (min(q[0] for q in bs), min(q[1] for q in bs), max(q[2] for q in bs), max(q[3] for q in bs))



def place_values(board):
    """Assembly aid: each top-side part's value at 0.6 mm on User.Comments, centred on the part body
    (see body_box). Shown in the 3D viewer with the 3D models hidden; value_labels.py puts the same
    values on top of the models. Uses ${VALUE}, so it follows the schematic. Re-running replaces them."""
    n = 0
    for fp in board.GetFootprints():
        for g in list(fp.GraphicalItems()):
            if g.GetClass() in ('PCB_TEXT', 'FP_TEXT') and g.GetLayer() == VAL_LAYER:
                fp.Remove(g)
        ref = fp.GetReference()
        if fp.IsFlipped() or ref.rstrip('0123456789') in NO_VALUE:
            continue
        l, t, r, b = body_box(fp)
        txt = pcbnew.PCB_TEXT(fp)
        txt.SetText('${VALUE}')
        txt.SetLayer(VAL_LAYER)
        txt.SetTextSize(pcbnew.VECTOR2I(mm(VAL_H), mm(VAL_H)))
        txt.SetTextThickness(mm(VAL_T))
        txt.SetHorizJustify(pcbnew.GR_TEXT_H_ALIGN_CENTER)
        txt.SetVertJustify(pcbnew.GR_TEXT_V_ALIGN_CENTER)
        txt.SetKeepUpright(True)
        fp.Add(txt)
        txt.SetTextAngleDegrees(90 if (b - t) > (r - l) else 0)   # along the part's long side
        txt.SetPosition(pcbnew.VECTOR2I(mm((l + r) / 2), mm((t + b) / 2)))
        n += 1
    return n
