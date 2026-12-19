"""Build 4wd_camera_robot_neo.kicad_pcb: footprints placed (not routed), nets assigned, two board outlines.
Run with KiCad's python."""
import json, math, os, sys
import pcbnew

HERE = os.path.dirname(os.path.abspath(__file__))
PRJ = r'D:/work/dev/16_workshop/1000_share/01_new_design/kicad'
KFP = r'C:/Program Files/KiCad/9.0/share/kicad/footprints'
OX, OY = 100.0, 100.0          # board front-left corner in KiCad coords
BW, BH = 84.0, 130.0
BAR = (12.0, -48.0, 72.0, -16.0)  # front sensor bar outline (drawn in front of the main board)

parts = json.load(open(HERE + '/parts.json'))
P = {p['ref']: p for p in parts}

# ---------------------------------------------------------------- fixed positions (x, y, rot, side)
FIX = {
    'U1': (42, 42.4, 180, 'F'),
    # OLED right-angle sockets open forward (29 mm apart for 27.3 mm modules); front bumpers turned so the lever is forward
    'J6': (27.5, 5, 270, 'F'), 'J7': (56.5, 5, 270, 'F'),
    'J13': (42, 4.5, 90, 'F'),
    'U8': (42, 14.0, 90, 'F'),
    'SW7': (5, 4, 180, 'F'), 'SW8': (79, 4, 180, 'F'), 'SW9': (5, 126, 0, 'F'), 'SW10': (79, 126, 0, 'F'),
    # left column
    'U12': (6.5, 38, 0, 'F'), 'J9': (1.7, 51.5, 0, 'F'),
    'U7': (42, 52, 90, 'F'),       # PCA #1 starts under the ESP32-CAM (between its header rows): central to the 4 motor drivers and the PWM header
    'J5': (11, 62, 0, 'F'),
    'U10': (21, 62, 0, 'F'),
    'U14': (7, 76.6, 90, 'F'), 'J11': (1.7, 71, 0, 'F'),
    # right column
    'U11': (63.5, 37.5, 0, 'F'), 'U13': (77.5, 38, 0, 'F'), 'J10': (82.3, 50.0, 0, 'F'),
    'SW1': (62, 49.5, 0, 'F'), 'SW2': (73.5, 49.5, 0, 'F'),
    'J8': (67.5, 58.5, 0, 'F'),
    # U2 (CH340C) starts by the USB-C data port, so USB D+/D- stay short (the optimiser moves it from there)
    'SW3': (62, 65.5, 0, 'F'), 'SW4': (73.5, 65.5, 0, 'F'), 'U2': (48, 112, 90, 'F'), 'U21': (53.3, 16.75, 0, 'F'),
    'J4': (66.5, 71, 90, 'F'),
    'U15': (77, 76.6, 90, 'F'), 'J12': (82.3, 71, 0, 'F'),
    # middle
    
    'BZ1': (34, 70.5, 0, 'F'),
    'U6': (44, 67, 0, 'F'), 'L1': (51.6, 65.5, 0, 'F'),
    'U9': (42, 87, 0, 'F'),
    # rear, between the rings
    'U4': (30, 99.5, 0, 'F'),
    'U5': (40.5, 98.5, 0, 'F'),
    'J2': (40.5, 125.5, 0, 'F'),
    'J18': (29.0, 125.5, 0, 'F'),   # charge-only USB-C: rear edge, next to J2
    'U3': (37, 117, 0, 'F'),
    'SW5': (54.9, 122.5, 0, 'F'),
    'SW6': (68.7, 127, 0, 'F'),     # power slide switch: right of the power button
    'J3': (19.1, 125.2, 0, 'F'),   # plug from the rear edge
    'BT1': (42, 82.5, 0, 'B'),
    'J1': (31.5, 62, 0, 'F'),
    # ESP32-CAM decoupling right at its 3V3 pin (header pin 9 at x 30.6, y 57.8), just inside the header rows
    'C2': (33.6, 57.8, 90, 'F'), 'C1': (33.6, 53.4, 90, 'F'),
    # sensor bar
    'J14': (42, -36, 90, 'F'),
    'J15': (24, -44, 90, 'F'), 'J16': (42, -44, 90, 'F'), 'J17': (60, -44, 90, 'F'),
}
for i in range(5):
    FIX['U%d' % (16 + i)] = (18 + 12 * i, -19.5, 0, 'F')
for p in parts:
    if p['grp'] == 'bulk':
        FIX[p['ref']] = (61, 89.5, 0, 'F')

RINGS = {'FL': (13, 22), 'FR': (71, 22), 'RL': (13, 108), 'RR': (71, 108)}
RING_R = 9.0
MX = 3.9   # motor bracket centre from the side edge (5.5 mm further out than first drawn, as on v5.2): the
           # bracket's M2 screws then pass beside the LED rings; wheel inner face 6.5 mm outside the board
MY_F, MY_R = 22.25, 107.75   # motor y: bracket screws (+-9 mm) clear the ring LEDs and the bumpers
HOLES = [(17.5, 4.5), (66.5, 4.5), (28.5, 114.0), (55.6, 110.8)]

# zones for the small parts of each group (x0, y0, x1, y1)
UNDER = (32, 40.8, 52, 62.6)   # under the ESP32-CAM, between its header rows
ZONES = {
    'usb': UNDER, 'esp': UNDER, 'muxr': UNDER, 'mux': UNDER, 'usbc': [(39.8, 114.8, 46.3, 119.6), (44.5, 112.2, 50.2, 114.9)], 'usbc2': [(32.1, 107.6, 34.5, 117.4), (22.8, 117.6, 34.4, 120.2)],
    'chg': (24.5, 103.2, 38.2, 110), 'prot': (38.6, 101.5, 48, 109), 'ls': (17, 76.3, 31, 82.4),
    'bat2': UNDER, 'pwr': (48.5, 95, 59, 117), 'bb': (40, 73, 52.5, 80),
    'tca': (14, 67.5, 28, 76), 'adc': (57, 42, 70, 45.5), 'pca1': (13, 45.9, 28, 52.5),
    'drvFL': (0.5, 42.5, 12.7, 46.5), 'drvFR': (71.3, 42.5, 83.5, 46.5), 'drvRL': (1, 89, 12, 95.5), 'drvRR': (72, 89, 83, 95.5),
    'bumpFL': (10.2, 8, 15.2, 10.5), 'bumpFR': (69.0, 8, 74.0, 10.5), 'bumpRL': (11, 120.5, 16, 124), 'bumpRR': (68, 119.5, 73, 121.5),
    'pca2': (36, 19.5, 48, 21.5), 'pca3': (37, 93.2, 47, 95.5),
    'rresFL': [(24.6, 12.9, 35.9, 21.6), UNDER], 'rresFR': [(48.4, 20.5, 60, 22.2), UNDER], 'rresRL': (24.5, 82.9, 37.3, 95.5), 'rresRR': (47.2, 79.5, 55, 92),
    'bar_idc': (48, -38.5, 58, -33.5), 'bar_ir': (26, -38.5, 36, -33.5),
    'floor0': (13, -31, 23, -25), 'floor1': (25, -31, 35, -25), 'floor2': (37, -31, 47, -25),
    'floor3': (49, -31, 59, -25), 'floor4': (61, -31, 71, -25),
}

board = pcbnew.CreateEmptyBoard() if hasattr(pcbnew, 'CreateEmptyBoard') else pcbnew.BOARD()
mm = pcbnew.FromMM
V = lambda x, y: pcbnew.VECTOR2I(mm(OX + x), mm(OY + y))

netinfo = {}


def net(name):
    if name not in netinfo:
        ni = pcbnew.NETINFO_ITEM(board, name if name in ('GND', '+3V3', 'VBUS', 'VSYS') else '/' + name)   # power symbols: global NAME; local labels: /NAME
        board.Add(ni)
        netinfo[name] = ni
    return netinfo[name]


def load(fpid):
    lib, name = fpid.split(':', 1)
    path = (PRJ + '/kicad_parts/footprints/4wd_camera_robot.pretty') if lib == '4wd_camera_robot' else f'{KFP}/{lib}.pretty'
    fp = pcbnew.FootprintLoad(path, name)
    if fp is None:
        raise RuntimeError('footprint not found: ' + fpid)
    fp.SetFPID(pcbnew.LIB_ID(lib, name))          # keep the library nickname, as the schematic gives it
    return fp


def flip(fp):
    pos = fp.GetPosition()
    try:
        fp.Flip(pos, pcbnew.FLIP_DIRECTION_TOP_BOTTOM)
    except Exception:
        fp.Flip(pos, False)


def bbox_mm(fp):
    bb = fp.GetBoundingBox(False)
    return (pcbnew.ToMM(bb.GetLeft()), pcbnew.ToMM(bb.GetTop()), pcbnew.ToMM(bb.GetRight()), pcbnew.ToMM(bb.GetBottom()))


def place_center(fp, x, y, rot, side):
    """put the footprint so the centre of its bounding box lands on (x, y)."""
    fp.SetOrientationDegrees(rot)
    if side == 'B':
        flip(fp)
    fp.SetPosition(V(x, y))
    l, t, r, b = bbox_mm(fp)
    cx, cy = (l + r) / 2 - OX, (t + b) / 2 - OY
    fp.SetPosition(V(x + (x - cx), y + (y - cy)))


fps = {}
for p in parts:
    fp = load(p['fp'])
    fp.SetReference(p['ref'])
    fp.SetValue(p['value'])
    fp.SetPath(pcbnew.KIID_PATH(p['_path']))
    try:
        fp.SetField('LCSC', p['lcsc'])
        f = fp.GetFieldByName('LCSC') if hasattr(fp, 'GetFieldByName') else fp.GetField('LCSC')
        f.SetVisible(False)
        f.SetLayer(pcbnew.F_Fab)
    except Exception as e:
        print('field', e)
    for pad in fp.Pads():
        n = pad.GetNumber()
        if n in p['pins']:
            pad.SetNet(net(p['pins'][n]))
    board.Add(fp)
    fps[p['ref']] = fp
    fp.SetExcludedFromBOM(False)                   # every symbol is in the BOM; keep the board the same

# unconnected pins: KiCad gives each its own net (unconnected-(REF-PIN-PadN)); take the names from the netlist
import subprocess
from sexp import parse as sparse, find as sfind, findall as sfindall
NETF = os.path.join(os.path.dirname(os.path.abspath(__file__)), '_parity.net')
subprocess.run([r'C:/Program Files/KiCad/9.0/bin/kicad-cli.exe', 'sch', 'export', 'netlist', '-o', NETF, PRJ + '/4wd_camera_robot_neo.kicad_sch'],
               check=True, capture_output=True)
nl = sparse(open(NETF, encoding='utf-8').read())
nc = 0
for n in sfindall(sfind(nl, 'nets'), 'net'):
    name = str(sfind(n, 'name')[1])
    if not name.startswith('unconnected-'):
        continue
    for node in sfindall(n, 'node'):
        ref, pin = str(sfind(node, 'ref')[1]), str(sfind(node, 'pin')[1])
        if ref in fps:
            for pad in fps[ref].Pads():
                if pad.GetNumber() == pin and pad.GetNetCode() == 0:
                    if name not in netinfo:
                        ni = pcbnew.NETINFO_ITEM(board, name); board.Add(ni); netinfo[name] = ni
                    pad.SetNet(netinfo[name]); nc += 1
print('unconnected-pin nets:', nc)
# nets without a label (a part drawn against an IC pin) get an automatic name in the schematic:
# use the netlist's name, after checking the netlist joins exactly the pins circuit.py joins
renamed, bad = 0, []
for n in sfindall(sfind(nl, 'nets'), 'net'):
    name = str(sfind(n, 'name')[1])
    if name.startswith('unconnected-'):
        continue
    pads = []
    for node in sfindall(n, 'node'):
        ref, pin = str(sfind(node, 'ref')[1]), str(sfind(node, 'pin')[1])
        if ref in fps:
            pads += [pad for pad in fps[ref].Pads() if pad.GetNumber() == pin]
    if len({pad.GetNetname() for pad in pads}) > 1:
        bad.append(name)
    if pads and pads[0].GetNetname() != name:
        if name not in netinfo:
            ni = pcbnew.NETINFO_ITEM(board, name); board.Add(ni); netinfo[name] = ni
        for pad in pads:
            pad.SetNet(netinfo[name])
        renamed += 1
print('nets named from the schematic:', renamed, 'netlist nets that join different circuit nets:', bad)

# fixed parts
for ref, (x, y, r, s) in FIX.items():
    place_center(fps[ref], x, y, r, s)
# charge-only USB-C: shell front level with J2's at the rear edge
c = fps['J18'].GetCourtyard(pcbnew.F_CrtYd).BBox(); c2 = fps['J2'].GetCourtyard(pcbnew.F_CrtYd).BBox()
fps['J18'].Move(pcbnew.VECTOR2I(mm(OX + 29.0) - (c.GetLeft() + c.GetRight()) // 2, c2.GetBottom() - c.GetBottom()))
# OLED sockets: socket mouth 0.25 mm inside the front edge, so the module stands just in front of the board
for ref in ('J6', 'J7'):
    c = fps[ref].GetCourtyard(pcbnew.F_CrtYd).BBox()
    fps[ref].Move(pcbnew.VECTOR2I(0, mm(OY + 0.25) - c.GetTop()))

# ring LEDs on a circle, NeoPixel in the centre
for p in parts:
    g = p['grp']
    if g.startswith('ring') and 'ringpos' in p:
        cx, cy = RINGS[g[4:]]
        k = p['ringpos']
        if k == 'c':
            place_center(fps[p['ref']], cx, cy, 0, 'F')
        elif k == 'cap':
            place_center(fps[p['ref']], cx, cy + 5.2, 0, 'F')
        elif k == 'bc':                      # bottom NeoPixel, centred under the top one (as on v5.2)
            place_center(fps[p['ref']], cx, cy, 180, 'B')
        elif k == 'bcap':
            place_center(fps[p['ref']], cx, cy + 5.2, 0, 'B')
        elif k == 'cap2':
            place_center(fps[p['ref']], cx, cy - 5.2, 0, 'F')
        elif isinstance(k, str) and k[:1] == 'r':    # ring NeoPixel k: left, top, right, bottom, 7.6 mm out
            dx, dy, rot = [(-7.6, 0, 90), (0, -7.6, 0), (7.6, 0, 90), (0, 7.6, 0)][int(k[1:])]
            place_center(fps[p['ref']], cx + dx, cy + dy, rot, 'F')
        elif isinstance(k, str) and k[:2] == 'dr':   # its 100 nF on a diagonal
            dx, dy, rot = [(-5.66, -5.66, 45), (5.66, -5.66, 135), (5.66, 5.66, 45), (-5.66, 5.66, 135)][int(k[2:])]
            place_center(fps[p['ref']], cx + dx, cy + dy, rot, 'F')
        else:
            a = math.radians(22.5 + 45 * k - 90)
            place_center(fps[p['ref']], cx + RING_R * math.cos(a), cy + RING_R * math.sin(a), -math.degrees(a) + 90, 'F')

# flow-pack the rest of each group into its zone
overflow = []
CURSOR = {}
groups = {}
for p in parts:
    if p['ref'] in FIX or 'ringpos' in p:
        continue
    groups.setdefault(p['grp'], []).append(p['ref'])
def fits(ref, z, x, y, rowh):
    """Return the placement (x, y, rowh, w, h, rot) for ref in rect z from cursor, or None if it does not fit."""
    x0, y0, x1, y1 = z
    fp = fps[ref]
    fp.SetOrientationDegrees(0)
    fp.SetPosition(V(0, 0))
    l, t, r, b = bbox_mm(fp)
    w, h = r - l, b - t
    rot = 0
    if w > h * 1.3 and (x1 - x0) < (y1 - y0):   # narrow tall zone: stand parts up
        w, h, rot = h, w, 90
    if x + w > x1 + 0.01 and x > x0:
        x = x0; y += rowh + 0.3; rowh = 0
    if y + h > y1 + 0.5:
        return None
    return x, y, rowh, w, h, rot


for g, refs in groups.items():
    zs = ZONES.get(g)
    if not zs:
        overflow += refs
        continue
    if isinstance(zs, tuple):
        zs = [zs]
    zi = 0
    for ref in refs:
        while True:
            z = zs[zi]
            cx, cy, rowh = CURSOR.get(z, (z[0], z[1], 0))
            res = fits(ref, z, cx, cy, rowh)
            if res or zi == len(zs) - 1:
                break
            zi += 1
        if not res:                       # last rect full: place anyway, report it
            overflow.append(ref)
            cx, cy, rowh = CURSOR.get(z, (z[0], z[1], 0))
            fp = fps[ref]; fp.SetOrientationDegrees(0); fp.SetPosition(V(0, 0))
            l, t, r, b = bbox_mm(fp); w, h, rot = r - l, b - t, 0
            if cx + w > z[2] + 0.01 and cx > z[0]:
                cx = z[0]; cy += rowh + 0.3; rowh = 0
            res = (cx, cy, rowh, w, h, rot)
        x, y, rowh, w, h, rot = res
        place_center(fps[ref], x + w / 2, y + h / 2, rot, 'F')
        CURSOR[z] = (x + w + 0.3, y, max(rowh, h))
print('outside zone / unplaced:', overflow)

# mechanical: 4 N20 motors + wheels (board-only footprints, as on v8)
for i, (m, x, y, rot) in enumerate([('FL', MX, MY_F, 0), ('FR', BW - MX, MY_F, 180), ('RL', MX, MY_R, 0), ('RR', BW - MX, MY_R, 180)]):
    fp = load('4wd_camera_robot:N20_Bracket_Motor_Wheel43')
    fp.SetReference('M%d' % (i + 1)); fp.SetValue('N20 3V 300rpm ' + m)
    fp.SetOrientationDegrees(rot)
    fp.SetPosition(V(x, y))
    fp.SetBoardOnly(True) if hasattr(fp, 'SetBoardOnly') else None
    board.Add(fp)

# mounting holes (positions to be fixed during layout)
for i, (x, y) in enumerate(HOLES):
    fp = load('MountingHole:MountingHole_3.2mm_M3')
    fp.SetReference('H%d' % (i + 1)); fp.SetPosition(V(x, y)); fp.SetBoardOnly(True); board.Add(fp)


# ---------------------------------------------------------------- placement optimiser (shorter ratsnest)
import place_opt
SMALL = [r for refs in groups.values() for r in refs]
# the SMD ICs move freely on the main board (with their own group's small parts as a block, or alone)
ICS = {r: 200 for r in ('U2', 'U3', 'U4', 'U5', 'U6', 'L1', 'U7', 'U8', 'U9', 'U10', 'U11', 'U12', 'U13', 'U14', 'U15', 'U21')}
MAIN_R, BAR_R = (0.5, 0.5, BW - 0.5, BH - 0.5), (BAR[0] + 0.5, BAR[1] + 0.5, BAR[2] - 0.5, BAR[3] - 0.5)
REGION = {r: (BAR_R if r in P and (P[r]['grp'].startswith('floor') or P[r]['grp'].startswith('bar_')) else MAIN_R)
          for r in SMALL + list(ICS)}
# the 8-channel PWM header moves too, but stays in front of the 18650 holder under the board (its pins go through)
ICS = {'J4': 200, **ICS}                  # placed first, so the ICs settle around it
REGION['J4'] = (0.5, 0.5, BW - 0.5, 73.5)
FORBID = [(28.5, 22, 55.5, UNDER[1]), (28.5, UNDER[1], UNDER[0], UNDER[3]), (UNDER[2], UNDER[1], 55.5, UNDER[3])]
m0 = place_opt.board_metrics(board, pcbnew, OX, OY)
print('ratsnest before: %.0f mm, %d crossings' % m0)
# pin swaps (OPT_SWAP=1): equivalent pins whose nets the optimiser may exchange. The result goes to pinswap.json,
# which circuit.py applies; then the schematic and this board are generated again with the new pins.
PCA_OUT = ['6', '7', '8', '9', '10', '11', '12', '13', '15', '16', '17', '18', '19', '20', '21', '22']   # LED0..LED15
SWAPS = [
    [[('U7', n)] for n in PCA_OUT[:8]],               # PCA #1 ch 0-7: motor inputs
    [[('U7', n)] for n in PCA_OUT[8:]],               # PCA #1 ch 8-15: PWM header
    [[('U8', n)] for n in PCA_OUT],                   # PCA #2: rings FL, FR
    [[('U9', n)] for n in PCA_OUT],                   # PCA #3: rings RL, RR
    [[('U10', str(n))] for n in list(range(4, 12)) + list(range(13, 21))],   # TCA9535 P00-P07, P10-P17
    [[('U11', str(n))] for n in range(1, 9)],         # ADS7830 CH0-CH7
    [[('J13', str(n)), ('J14', str(n))] for n in range(5, 14)],   # sensor-bar cable, both ends alike
]
DO_SWAP = os.environ.get('OPT_SWAP') == '1'
cost, assign = place_opt.optimise(board, pcbnew, fps, parts, SMALL, ICS, REGION, FORBID, OX, OY,
                                  iters=int(os.environ.get('OPT_ITERS', 3000000)), swaps=SWAPS if DO_SWAP else None)
if DO_SWAP:
    old = {(r, n): P[r]['pins'].get(n) for g in SWAPS for slot in g for r, n in slot}
    out = {}
    for r, pins in assign.items():
        for n, net in pins.items():
            net = net[1:] if net.startswith('/') else net
            if (old[(r, n)] or '') != net:
                out.setdefault(r, {})[n] = net or None
    prev = json.load(open(HERE + '/pinswap.json')) if os.path.exists(HERE + '/pinswap.json') else {}
    for r, pins in out.items():
        prev.setdefault(r, {}).update(pins)
    json.dump(prev, open(HERE + '/pinswap.json', 'w'), indent=1, sort_keys=True)
    print('pin swaps written to pinswap.json:', sum(len(v) for v in out.values()), 'pins changed')
    sys.exit(0)
m1 = place_opt.board_metrics(board, pcbnew, OX, OY)
print('ratsnest after: %.0f mm, %d crossings' % m1)


def rect(x0, y0, x1, y1, layer=pcbnew.Edge_Cuts, w=0.1):
    s = pcbnew.PCB_SHAPE(board)
    s.SetShape(pcbnew.SHAPE_T_RECT)
    s.SetStart(V(x0, y0)); s.SetEnd(V(x1, y1))
    s.SetLayer(layer); s.SetWidth(mm(w))
    board.Add(s)


def text(t, x, y, size=1.5, layer=pcbnew.Cmts_User):
    s = pcbnew.PCB_TEXT(board)
    s.SetText(t); s.SetPosition(V(x, y)); s.SetLayer(layer)
    s.SetTextSize(pcbnew.VECTOR2I(mm(size), mm(size)))
    board.Add(s)


rect(0, 0, BW, BH)
rect(*BAR)
# antenna keep-out marker (ESP32-CAM antenna end)
rect(28.5, 22, 55.5, 29, pcbnew.Cmts_User)
text('ANTENNA KEEP-OUT', 42, 25.5, 1.2)
text('FRONT SENSOR BAR (separate board, 2x7 IDC cable)', 42, -44, 1.5)
text('MAIN BOARD 84 x 130 - placement only, not routed', 42, 133, 1.5)

# GND planes: a copper pour on both layers of each board, kept out of the ESP32-CAM antenna end
def zone(x0, y0, x1, y1, layer):
    z = pcbnew.ZONE(board)
    z.SetLayer(layer)
    z.SetNetCode(netinfo['GND'].GetNetCode())
    o = z.Outline(); o.NewOutline()
    for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1)):
        o.Append(mm(OX + x), mm(OY + y))
    z.SetLocalClearance(mm(0.3))
    z.SetMinThickness(mm(0.25))
    z.SetPadConnection(pcbnew.ZONE_CONNECTION_THERMAL)
    z.SetThermalReliefGap(mm(0.5))
    z.SetThermalReliefSpokeWidth(mm(0.5))
    z.SetZoneName('GND_' + ('F' if layer == pcbnew.F_Cu else 'B'))
    board.Add(z)
    return z


def keepout(x0, y0, x1, y1):
    z = pcbnew.ZONE(board)
    z.SetIsRuleArea(True)
    ls = pcbnew.LSET(); ls.AddLayer(pcbnew.F_Cu); ls.AddLayer(pcbnew.B_Cu)
    z.SetLayerSet(ls)
    for name in ('SetDoNotAllowZoneFills', 'SetDoNotAllowCopperPour'):
        if hasattr(z, name):
            getattr(z, name)(True)
    z.SetDoNotAllowTracks(False); z.SetDoNotAllowVias(False); z.SetDoNotAllowPads(False); z.SetDoNotAllowFootprints(False)
    o = z.Outline(); o.NewOutline()
    for x, y in ((x0, y0), (x1, y0), (x1, y1), (x0, y1)):
        o.Append(mm(OX + x), mm(OY + y))
    z.SetZoneName('ANTENNA_NO_COPPER')
    board.Add(z)


# exposed pads (TPS63001, TP4056) and their vias: solid to the plane for heat, not thermal spokes
for ref in ('U6', 'U4'):
    for pad in fps[ref].Pads():
        if pad.GetNetname() == 'GND' and (pad.GetAttribute() == pcbnew.PAD_ATTRIB_PTH or pad.GetSizeX() > mm(1.5)):
            pad.SetLocalZoneConnection(pcbnew.ZONE_CONNECTION_FULL)
# USB-C GND pads: small, between signal pads, so thermal spokes cannot all form; solid to the plane instead
for ref in ('J2', 'J18'):
    for pad in fps[ref].Pads():
        if pad.GetNetname() == 'GND':
            pad.SetLocalZoneConnection(pcbnew.ZONE_CONNECTION_FULL)
for lay in (pcbnew.F_Cu, pcbnew.B_Cu):
    zone(0, 0, BW, BH, lay)
    zone(*BAR, lay)
keepout(28.5, 22, 55.5, 29)                 # no ground under the module's PCB antenna

# silkscreen: 0.6 mm references (as on v5.1), each placed clear of pads, silk lines and other labels
from silk import place_refs
bad = place_refs(board, [(100 + 0, 100 + 0, 100 + BW, 100 + BH), (100 + BAR[0], 100 + BAR[1], 100 + BAR[2], 100 + BAR[3])])
print('references with no clean spot:', bad)
# assembly aid: values centred on each top-side part, 0.6 mm, on User.Comments (not fabricated)
from silk import place_values
print('values on User.Comments:', place_values(board))
# ... and the same values as small 3D labels lying on top of each part's 3D model
from value_labels import add_value_labels
print('value labels (3D), parts with no model:', add_value_labels(board, PRJ))
ds = board.GetDesignSettings()
ds.m_MinSilkTextHeight = mm(0.6)   # 0.6 mm references, as on v5.1
board.SetCopperLayerCount(2)
out = PRJ + '/4wd_camera_robot_neo.kicad_pcb'
board.Save(out)
print('saved', out, len(parts), 'parts')
# fill the GND zones in a fresh process (filling the board built here crashes pcbnew 9)
import sys
r = subprocess.run([sys.executable, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'fill_zones.py'), out],
                   capture_output=True, text=True)
print(r.stdout.strip() or r.stderr.strip())
