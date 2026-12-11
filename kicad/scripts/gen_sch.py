"""Generate 4wd_camera_robot_neo.kicad_sch (+ project files, symbol library) from circuit.py."""
import copy, json, os, uuid
from sexp import parse, dump, find, findall, Sym
import symlib
from circuit import parts

PRJ = r'D:/work/dev/16_workshop/1000_share/01_new_design/kicad'
NAME = '4wd_camera_robot_neo'
U = lambda: str(uuid.uuid4())

# ---------------------------------------------------------------- project symbol library
RENAME = {'esp32_cam:ESP32-CAM': 'ESP32-CAM', 'l9110s:L9110': 'L9110S', '02_SK12D07VG4:SK12D07VG4': 'SK12D07VG4',
          'claude_micro_switch:DS037-01C-30-C': 'DS037-01C-30-C'}


def make_custom():
    out = {}
    for src, nm in RENAME.items():
        s = symlib.load(src)
        for sub in findall(s, 'symbol'):
            for p in findall(sub, 'pin'):
                pname = find(p, 'name')[1]
                if nm == 'ESP32-CAM' and (pname.startswith('GND') or pname == '3V3'):
                    p[1] = Sym('power_in')
                elif nm == 'SK12D07VG4':
                    p[1] = Sym('passive')
        out[nm] = s
    # NeoPixel: from haksys led, pin types fixed
    s = symlib.load('haksys:led_tx1812db_3528')
    types = {'1': 'power_in', '2': 'output', '3': 'power_in', '4': 'input'}
    for sub in findall(s, 'symbol'):
        for p in findall(sub, 'pin'):
            p[1] = Sym(types[find(p, 'number')[1]])
    out['NeoPixel_5050'] = s
    # TCRT5000: CNY70 graphics, pin numbers of the TCRT5000 (1 C, 2 E, 3 A, 4 K)
    s = symlib.load('Sensor_Proximity:CNY70')
    ren = {'1': '3', '2': '4', '3': '1', '4': '2'}
    for sub in findall(s, 'symbol'):
        for p in findall(sub, 'pin'):
            p[1] = Sym('passive')
            find(p, 'number')[1] = ren[find(p, 'number')[1]]
    out['TCRT5000'] = s
    # PCA9546A 4-channel I2C switch (no symbol in the KiCad library)
    F = '(effects (font (size 1.27 1.27)))'
    def pin(t, x, y, a, name, num):
        return '(pin %s line (at %s %s %s) (length 2.54) (name "%s" %s) (number "%s" %s))' % (t, x, y, a, name, F, num, F)
    L = [('bidirectional', 'SDA', '15', 10.16), ('input', 'SCL', '14', 7.62), ('input', '~{RESET}', '3', 2.54),
         ('input', 'A0', '1', -2.54), ('input', 'A1', '2', -5.08), ('input', 'A2', '13', -7.62)]
    Rr = [('SD0', '4', 10.16), ('SC0', '5', 7.62), ('SD1', '6', 5.08), ('SC1', '7', 2.54),
          ('SD2', '9', -2.54), ('SC2', '10', -5.08), ('SD3', '11', -7.62), ('SC3', '12', -10.16)]
    pins = [pin(t, -10.16, y, 0, n, k) for t, n, k, y in L] + [pin('bidirectional', 10.16, y, 180, n, k) for n, k, y in Rr]
    pins += [pin('power_in', 0, 15.24, 270, 'VDD', '16'), pin('power_in', 0, -15.24, 90, 'VSS', '8')]
    txt = ('(symbol "PCA9546APW" (pin_names (offset 1.016)) (exclude_from_sim no) (in_bom yes) (on_board yes)'
           '(property "Reference" "U" (at -7.62 13.97 0) %s)(property "Value" "PCA9546APW" (at 7.62 -13.97 0) %s)'
           '(property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) (hide yes)))'
           '(property "Datasheet" "https://www.nxp.com/docs/en/data-sheet/PCA9546A.pdf" (at 0 0 0) (effects (font (size 1.27 1.27)) (hide yes)))'
           '(property "Description" "4-channel I2C-bus switch with reset, TSSOP-16" (at 0 0 0) (effects (font (size 1.27 1.27)) (hide yes)))'
           '(symbol "PCA9546APW_0_1" (rectangle (start -7.62 12.7) (end 7.62 -12.7) (stroke (width 0.254) (type default)) (fill (type background))))'
           '(symbol "PCA9546APW_1_1" %s))') % (F, F, ' '.join(pins))
    m = parse(txt)
    m[1] = '4wd_camera_robot:PCA9546APW'
    out['PCA9546APW'] = m
    lib = [Sym('kicad_symbol_lib'), [Sym('version'), Sym('20241209')], [Sym('generator'), 'kicad_symbol_editor'],
           [Sym('generator_version'), '9.0']]
    for nm, s in out.items():
        s = copy.deepcopy(s)
        old = s[1].split(':', 1)[1]
        s[1] = nm
        for sub in findall(s, 'symbol'):
            sub[1] = nm + sub[1][len(old):]
        for pr in findall(s, 'property'):
            if pr[1] == 'Footprint':
                pr[2] = ''
        lib.append(s)
    os.makedirs(PRJ + '/kicad_parts/symbols', exist_ok=True)
    open(PRJ + '/kicad_parts/symbols/4wd_camera_robot.kicad_sym', 'w', encoding='utf-8').write(dump(lib) + '\n')
    symlib.PROJ_EXTRA = PRJ + '/kicad_parts/symbols/4wd_camera_robot.kicad_sym'


make_custom()
_lib_cache = {}


def libsym(libid):
    if libid in RENAME:
        libid = '4wd_camera_robot:' + RENAME[libid]
    if libid not in _lib_cache:
        if libid.startswith('4wd_camera_robot:'):
            tree = parse(open(PRJ + '/kicad_parts/symbols/4wd_camera_robot.kicad_sym', encoding='utf-8').read())
            nm = libid.split(':')[1]
            s = copy.deepcopy([x for x in findall(tree, 'symbol') if x[1] == nm][0])
            s[1] = libid
        else:
            s = symlib.load(libid)
        _lib_cache[libid] = s
    return libid, _lib_cache[libid]


for p in parts:
    p['lib'], sym = libsym(p['lib'])
    p['_pins'] = [x for x in symlib.pins(sym) if x['unit'] in (0, 1)]

# ---------------------------------------------------------------- nets / checks
nets = {}
for p in parts:
    nums = {x['number'] for x in p['_pins']}
    for n, net in p['pins'].items():
        assert n in nums, (p['ref'], n, sorted(nums))
        nets.setdefault(net, []).append((p['ref'], n))
single = [n for n, v in nets.items() if len(v) < 2]
print('nets:', len(nets), 'single-pin nets:', single)
refs = [p['ref'] for p in parts]
dups = {r for r in refs if refs.count(r) > 1}
assert not dups, dups

# power flags: nets with a power_in pin and no power_out pin
ptype = {}
for p in parts:
    for x in p['_pins']:
        net = p['pins'].get(x['number'])
        if net:
            ptype.setdefault(net, set()).add(x['type'])
flags = sorted(n for n, t in ptype.items() if 'power_in' in t and 'power_out' not in t)
print('PWR_FLAG on:', flags)

# ---------------------------------------------------------------- layout
SECTIONS = [
    ('Brain: ESP32-CAM, I²C pull-ups, buttons', ['esp', 'btn', 'btn2', 'buzz']),
    ('USB-C (data + charge-only), USB-serial and auto-boot', ['usbc', 'usbc2', 'usb']),
    ('Battery, charger, protection, load sharing', ['bat', 'bat2', 'chg', 'prot', 'ls']),
    ('Soft power (option A button / option B slide switch) and 3.3 V LDO', ['pwr', 'pwrsw', 'pwrsw2', 'bb', 'bulk']),
    ('I²C: I/O expander, ADC, I²C switch for the 2 OLEDs, IMU, OLEDs, Qwiic, sensor-bar link', ['tca', 'adc', 'mux', 'muxr', 'imu', 'oledl', 'oledr', 'qwiic', 'idc']),
    ('Motors: PCA9685 #1 (0x40) and 4 x L9110S', ['pca1', 'pwmhdr', 'drvFL', 'drvFR', 'drvRL', 'drvRR']),
    ('Bumpers', ['bumpFL', 'bumpFR', 'bumpRL', 'bumpRR']),
    ('LED rings: PCA9685 #2 (0x41) FL/FR, #3 (0x42) RL/RR, ring-centre NeoPixels', ['pca2', 'pca3', 'ringFL', 'ringFR', 'ringRL', 'ringRR', 'rresFL', 'rresFR', 'rresRL', 'rresRR']),
    ('FRONT SENSOR BAR (separate board): 3 x VL53L0X, 5 x TCRT5000', ['bar_idc', 'tof', 'bar_ir', 'floor', 'floor0', 'floor1', 'floor2', 'floor3', 'floor4']),
]
G = 2.54
snap = lambda v: round(v / G) * G
CH = 1.05   # label char width, mm


def extents(p):
    """bbox of pins + labels relative to symbol origin, in schematic coords (y down)."""
    xs, ys = [], []
    for x in p['_pins']:
        px, py = x['x'], -x['y']
        net = p['pins'].get(x['number'])
        L = (len(net) * CH + 1.5) if net else 1.0
        a = x['angle']
        dx, dy = {0: (-L, 0), 180: (L, 0), 90: (0, L), 270: (0, -L)}[a]
        xs += [px, px + dx]; ys += [py, py + dy]
    # body: assume between pins
    return min(xs) - 1, min(ys) - 3, max(xs) + 1, max(ys) + 3


# One sheet per section, joined by global labels. Each section is laid out in rows on the
# smallest landscape paper (A4, A3, A2) that holds it; the root sheet carries the sheet
# symbols and the power flags.
FILES = ['brain', 'usb', 'battery', 'power', 'i2c', 'motors', 'bumpers', 'led_rings', 'sensor_bar']
PAPERS = (('A4', 297, 210), ('A3', 420, 297), ('A2', 594, 420))


def layout(sec_parts, BW):
    out, x, y, rowh, w = [], 0.0, 0.0, 0, 0
    for p in sec_parts:
        l, t, r, b = extents(p)
        pw, ph = r - l, b - t
        if x + pw > BW and x > 0:
            x = 0; y += rowh + 6; rowh = 0
        out.append((p, x - l + 1, y - t + 1))
        x += pw + 5; w = max(w, x); rowh = max(rowh, ph + 6)
    return out, w, y + rowh


root = U()
date_ = '2026-12-03'


def font(size=1.27, hide=False, justify=None):
    e = [Sym('effects'), [Sym('font'), [Sym('size'), size, size]]]
    if justify:
        e.append([Sym('justify')] + [Sym(j) for j in justify])
    if hide:
        e.append([Sym('hide'), Sym('yes')])
    return e


def prop(name, val, x, y, hide=False, ang=0, justify=None):
    return [Sym('property'), name, val, [Sym('at'), x, y, ang], font(hide=hide, justify=justify)]


def title_block(title, comment=None):
    tb = [Sym('title_block'), [Sym('title'), title], [Sym('date'), date_], [Sym('rev'), 'draft 0.26'],
          [Sym('company'), 'New 4WD camera robot']]
    if comment:
        tb.append([Sym('comment'), 1, comment])
    return tb


LANG = {0: 180, 180: 0, 90: 270, 270: 90}


def symbol_items(p, path):
    ox, oy = p['_at']
    p['_uuid'] = U()
    p['_path'] = path + '/' + p['_uuid']
    l, t, r, b = extents(p)
    fields = [prop('Reference', p['ref'], ox, oy + t - 1.5),
              prop('Value', p['value'], ox, oy + b + 1.5),
              prop('Footprint', p['fp'], ox, oy, hide=True),
              prop('Datasheet', '', ox, oy, hide=True),
              prop('Description', p.get('note', ''), ox, oy, hide=True),
              prop('LCSC', p['lcsc'], ox, oy, hide=True),
              prop('LCSC_status', p['lcsc_status'], ox, oy, hide=True),
              prop('MPN', p['mpn'], ox, oy, hide=True)]
    if p.get('board') == 'bar':
        fields.append(prop('Board', 'front sensor bar', ox, oy, hide=True))
    sym = [Sym('symbol'), [Sym('lib_id'), p['lib']], [Sym('at'), ox, oy, 0], [Sym('unit'), 1],
           [Sym('exclude_from_sim'), Sym('no')], [Sym('in_bom'), Sym('yes')], [Sym('on_board'), Sym('yes')],
           [Sym('dnp'), Sym('no')], [Sym('uuid'), p['_uuid']]] + fields
    for x in p['_pins']:
        sym.append([Sym('pin'), x['number'], [Sym('uuid'), U()]])
    sym.append([Sym('instances'), [Sym('project'), NAME, [Sym('path'), path, [Sym('reference'), p['ref']], [Sym('unit'), 1]]]])
    out = [sym]
    done = {}
    for x in p['_pins']:
        px, py = round(ox + x['x'], 3), round(oy - x['y'], 3)
        net = p['pins'].get(x['number'])
        k = (px, py)
        if net:
            if done.get(k) is True:
                continue
            done[k] = True
            out.append(label(net, px, py, LANG[x['angle']]))
        else:
            done.setdefault(k, False)
    for k, v in done.items():
        if v is False:
            out.append([Sym('no_connect'), [Sym('at'), k[0], k[1]], [Sym('uuid'), U()]])
    return out


def header(uid, paper, tb, libs):
    return [Sym('kicad_sch'), [Sym('version'), Sym('20250114')], [Sym('generator'), 'eeschema'],
            [Sym('generator_version'), '9.0'], [Sym('uuid'), uid], [Sym('paper'), paper], tb,
            [Sym('lib_symbols')] + [libsym(l)[1] for l in sorted(libs)]]


# boxes inside each sheet: (title, groups); every group of a section must appear once
BOXES = {
    'brain': [('ESP32-CAM module, I²C pull-ups', ['esp']), ('Reset and boot buttons', ['btn']), ('User buttons', ['btn2']), ('Buzzer', ['buzz'])],
    'usb': [('USB-C data port + ESD + ORing diode', ['usbc']), ('USB-C charge-only port + ORing diode', ['usbc2']),
            ('USB-serial CH340C + auto reset/boot', ['usb'])],
    'battery': [('18650 cell', ['bat']), ('LiPo socket, cell reverse block, battery divider', ['bat2']), ('TP4056 charger', ['chg']),
                ('DW01A protection', ['prot']), ('USB / battery load sharing', ['ls'])],
    'power': [('Soft-power latch (option A)', ['pwr']), ('Power button (option A)', ['pwrsw']), ('Slide switch (option B)', ['pwrsw2']),
              ('3.3 V LDO AP2112K-3.3 (600 mA, ~0.2 V dropout at 0.5 A)', ['bb']), ('Bulk capacitor', ['bulk'])],
    'i2c': [('I/O expander TCA9535 (bumpers, buttons, ToF XSHUT)', ['tca']), ('ADC ADS7830 (battery, rails)', ['adc']),
            ('I²C switch PCA9546A for the 2 OLEDs', ['mux', 'muxr']), ('IMU GY-521', ['imu']), ('OLED eyes', ['oledl', 'oledr']),
            ('Qwiic', ['qwiic']), ('Sensor-bar link', ['idc'])],
    'motors': [('PCA9685 #1 (0x40) motor PWM', ['pca1']), ('PWM 8-15 header', ['pwmhdr']), ('Motor FL driver', ['drvFL']),
               ('Motor FR driver', ['drvFR']), ('Motor RL driver', ['drvRL']), ('Motor RR driver', ['drvRR'])],
    'bumpers': [('Bumper FL', ['bumpFL']), ('Bumper FR', ['bumpFR']), ('Bumper RL', ['bumpRL']), ('Bumper RR', ['bumpRR'])],
    'led_rings': [('PCA9685 #2 (0x41) rings FL/FR', ['pca2']), ('PCA9685 #3 (0x42) rings RL/RR', ['pca3']),
                  ('Ring FL: 8 LEDs, NeoPixels top + bottom', ['ringFL', 'rresFL']), ('Ring FR: 8 LEDs, NeoPixels top + bottom', ['ringFR', 'rresFR']),
                  ('Ring RL: 8 LEDs, NeoPixels top + bottom', ['ringRL', 'rresRL']), ('Ring RR: 8 LEDs, NeoPixels top + bottom', ['ringRR', 'rresRR'])],
    'sensor_bar': [('Link to main board', ['bar_idc']), ('ToF sensors VL53L0X', ['tof']), ('IR LED switch', ['bar_ir']),
                   ('Floor sensors TCRT5000', ['floor']), ('Floor sensor filters', ['floor0', 'floor1', 'floor2', 'floor3', 'floor4'])],
}
BOXW, PAD, TTL = 120, 3.0, 7.0


def box_layout(fname, SW):
    """Lay out each box's parts in rows, then pack the boxes in rows across width SW.
    Returns ([(title, x0, y0, x1, y1)], [(part, x, y)], height)."""
    bl = []
    for title, grps in BOXES[fname]:
        lay, w, h = layout([p for p in parts if p['grp'] in grps], BOXW)
        bl.append((title, max(w, len(title) * 1.9 + 2) + 2 * PAD, h + TTL + PAD, lay))
    SW = SECW_OF.get(fname, SW)
    rects, pos, x, y, rowh = [], [], 0.0, 0.0, 0
    for title, w, h, lay in bl:
        if x + w > SW and x > 0:
            x = 0; y += rowh + 6; rowh = 0
        rects.append((title, x, y, x + w, y + h))
        pos += [(p, x + PAD + dx, y + TTL + dy) for p, dx, dy in lay]
        x += w + 6; rowh = max(rowh, h)
    return rects, pos, y + rowh


for fname, (title, grps) in zip(FILES, SECTIONS):
    inbox = {g for _, gs in BOXES[fname] for g in gs}
    assert inbox == set(grps), (fname, inbox ^ set(grps))

# One sheet. Each section is a solid frame with a title; inside it, each group of parts sits in
# a dashed box with its own title. Sections are packed in rows on the smallest of A2/A1/A0.
SECW = 255                                    # max width of a section's content
SECW_OF = {'led_rings': 330}


def rect(x0, y0, x1, y1, width, dash, color):
    return [Sym('rectangle'), [Sym('start'), round(x0, 2), round(y0, 2)], [Sym('end'), round(x1, 2), round(y1, 2)],
            [Sym('stroke'), [Sym('width'), width], [Sym('type'), Sym('dash' if dash else 'solid')], [Sym('color')] + color + [1]],
            [Sym('fill'), [Sym('type'), Sym('none')]], [Sym('uuid'), U()]]


def text(t, x, y, size):
    return [Sym('text'), t, [Sym('exclude_from_sim'), Sym('no')], [Sym('at'), round(x, 2), round(y, 2), 0],
            font(size, justify=['left', 'bottom']), [Sym('uuid'), U()]]


def label(net, x, y, ang):
    j = ['left', 'bottom'] if ang in (0, 90) else ['right', 'bottom']
    return [Sym('label'), net, [Sym('at'), x, y, ang], font(justify=j), [Sym('uuid'), U()]]


# ---------------------------------------------------------------- fewer labels
# Power nets are drawn with power symbols. A 2-pin part whose net goes only to one pin of an IC or
# connector in the same group is drawn against that pin (pin ends touching), so that net needs no label.
POWER = {'GND': ('power:GND', 'GND'), '+3V3': ('power:+3V3', '+3V3'), 'VBUS': ('power:VBUS', 'VBUS'),
         'VSYS': ('power:VCC', 'VSYS')}
OUT = {0: (-1, 0), 180: (1, 0), 90: (0, 1), 270: (0, -1)}       # pin angle -> outward direction (sheet, y down)


def pins_sch(p):
    """Pins as (number, dx, dy, angle) in sheet offsets from the symbol origin, with the symbol's rotation."""
    r = p.get('_rot', 0)
    c, s_ = {0: (1, 0), 90: (0, 1), 180: (-1, 0), 270: (0, -1)}[r]
    out = []
    for x in p['_pins']:
        xr = x['x'] * c - x['y'] * s_
        yr = x['x'] * s_ + x['y'] * c
        out.append((x['number'], round(xr, 3), round(-yr, 3), (x['angle'] + r) % 360))
    return out


def stub_len(net):
    if net in POWER:
        return 5.0
    return len(net) * CH + 1.5


def extents(p):
    xs, ys = [], []
    skip = p.get('_skip', set())
    for num, px, py, a in pins_sch(p):
        net = p['pins'].get(num)
        L = stub_len(net) if (net and num not in skip) else 1.0
        dx, dy = OUT[a]
        xs += [px, px + dx * L]; ys += [py, py + dy * L]
    return min(xs) - 1, min(ys) - 3, max(xs) + 1, max(ys) + 3


def attach_plan(sec_parts):
    """{hub ref: [(hub pin, part, part pin)]} for 2-pin parts that hang on a single hub pin."""
    in_grp = {p['ref']: p for p in sec_parts}
    plan, used = {}, set()
    for hub in sorted(sec_parts, key=lambda q: -len(q['_pins'])):   # ICs first, then 2-pin parts (LED + resistor)
        if hub['ref'] in used:
            continue
        for x in hub['_pins']:
            n = hub['pins'].get(x['number'])
            if not n or n in POWER:
                continue
            mem = nets[n]
            if len(mem) != 2:
                continue
            other = [m for m in mem if m[0] != hub['ref']]
            if not other or other[0][0] not in in_grp or other[0][0] in used:
                continue
            q = in_grp[other[0][0]]
            if len(q['_pins']) != 2 or q['ref'] in plan:
                continue
            plan.setdefault(hub['ref'], []).append((x['number'], q, other[0][1]))
            used.add(q['ref'])
    return plan, used


def place_attached(hub, hub_pin, q, q_pin):
    """Rotate q so its q_pin end sits on the hub pin end and its body points outward; offsets relative to hub."""
    hp = {n: (x, y, a) for n, x, y, a in pins_sch(hub)}
    ex, ey, ha = hp[hub_pin]
    d = OUT[ha]
    for r in (0, 90, 180, 270):
        q['_rot'] = r
        qp = {n: (x, y) for n, x, y, a in pins_sch(q)}
        far = [n for n in qp if n != q_pin][0]
        vx, vy = qp[far][0] - qp[q_pin][0], qp[far][1] - qp[q_pin][1]
        L = (vx * vx + vy * vy) ** 0.5
        if L and abs(vx / L - d[0]) < 1e-6 and abs(vy / L - d[1]) < 1e-6:
            return ex - qp[q_pin][0], ey - qp[q_pin][1]
    q['_rot'] = 0
    return None


def layout(sec_parts, BW):
    plan, used = attach_plan(sec_parts)
    out, x, y, rowh, w = [], 0.0, 0.0, 0, 0
    for p in sec_parts:
        if p['ref'] in used:
            continue
        members = [(p, 0.0, 0.0)]
        for hub_pin, q, q_pin in plan.get(p['ref'], []):
            off = place_attached(p, hub_pin, q, q_pin)
            if off is None:
                plan_fail.append(q['ref']); members.append((q, None, None)); continue
            p.setdefault('_skip', set()).add(hub_pin)
            q.setdefault('_skip', set()).add(q_pin)
            members.append((q, off[0], off[1]))
            q['_off'] = (p, off[0], off[1])
        boxes = []
        for m, ox, oy in members:
            if ox is None:
                continue
            l, t, r, b = extents(m)
            boxes.append((l + ox, t + oy, r + ox, b + oy))
        l = min(b_[0] for b_ in boxes); t = min(b_[1] for b_ in boxes)
        r = max(b_[2] for b_ in boxes); b = max(b_[3] for b_ in boxes)
        pw, ph = r - l, b - t
        if x + pw > BW and x > 0:
            x = 0; y += rowh + 9; rowh = 0
        for m, ox, oy in members:
            if ox is not None:
                out.append((m, x - l + 1 + ox, y - t + 1 + oy))
        x += pw + 8; w = max(w, x); rowh = max(rowh, ph + 9)
        for m, ox, oy in members:             # an attachment that failed is laid out on its own
            if ox is None:
                l2, t2, r2, b2 = extents(m)
                if x + (r2 - l2) > BW and x > 0:
                    x = 0; y += rowh + 9; rowh = 0
                out.append((m, x - l2 + 1, y - t2 + 1)); x += r2 - l2 + 5; w = max(w, x); rowh = max(rowh, b2 - t2 + 6)
    return out, w, y + rowh


plan_fail = []
PWR_N = [0]
POWER_ROT = {'power:GND': {(0, 1): 0, (1, 0): 90, (0, -1): 180, (-1, 0): 270}}
VCC_ROT = {(0, -1): 0, (-1, 0): 90, (0, 1): 180, (1, 0): 270}


def power_symbol(net, x, y, d):
    lib, val = POWER[net]
    rot = POWER_ROT.get(lib, VCC_ROT)[d] if lib == 'power:GND' else VCC_ROT[d]
    PWR_N[0] += 1
    ref = '#PWR%03d' % PWR_N[0]
    return [Sym('symbol'), [Sym('lib_id'), lib], [Sym('at'), x, y, rot], [Sym('unit'), 1],
            [Sym('exclude_from_sim'), Sym('no')], [Sym('in_bom'), Sym('yes')], [Sym('on_board'), Sym('yes')],
            [Sym('dnp'), Sym('no')], [Sym('uuid'), U()],
            prop('Reference', ref, x, y, hide=True),
            prop('Value', val, x + d[0] * 4.5, y + d[1] * 4.5),
            prop('Footprint', '', x, y, hide=True), prop('Datasheet', '', x, y, hide=True),
            [Sym('pin'), '1', [Sym('uuid'), U()]],
            [Sym('instances'), [Sym('project'), NAME, [Sym('path'), '/' + root, [Sym('reference'), ref], [Sym('unit'), 1]]]]]


def symbol_items(p, path):
    ox, oy = p['_at']
    p['_uuid'] = U()
    l, t, r, b = extents(p)
    rot = p.get('_rot', 0)
    fields = [prop('Reference', p['ref'], ox + (r + 0.5 if rot in (90, 270) else 0), oy + (0 if rot in (90, 270) else t - 1.5),
                   justify=['left'] if rot in (90, 270) else None),
              prop('Value', p['value'], ox + (r + 0.5 if rot in (90, 270) else 0), oy + (2.5 if rot in (90, 270) else b + 1.5),
                   justify=['left'] if rot in (90, 270) else None),
              prop('Footprint', p['fp'], ox, oy, hide=True),
              prop('Datasheet', '', ox, oy, hide=True),
              prop('Description', p.get('note', ''), ox, oy, hide=True),
              prop('LCSC', p['lcsc'], ox, oy, hide=True),
              prop('LCSC_status', p['lcsc_status'], ox, oy, hide=True),
              prop('MPN', p['mpn'], ox, oy, hide=True)]
    if p.get('board') == 'bar':
        fields.append(prop('Board', 'front sensor bar', ox, oy, hide=True))
    sym = [Sym('symbol'), [Sym('lib_id'), p['lib']], [Sym('at'), ox, oy, rot], [Sym('unit'), 1],
           [Sym('exclude_from_sim'), Sym('no')], [Sym('in_bom'), Sym('yes')], [Sym('on_board'), Sym('yes')],
           [Sym('dnp'), Sym('no')], [Sym('uuid'), p['_uuid']]] + fields
    for x in p['_pins']:
        sym.append([Sym('pin'), x['number'], [Sym('uuid'), U()]])
    sym.append([Sym('instances'), [Sym('project'), NAME, [Sym('path'), path, [Sym('reference'), p['ref']], [Sym('unit'), 1]]]])
    out = [sym]
    done = {}
    skip = p.get('_skip', set())
    for num, dx, dy, a in pins_sch(p):
        px, py = round(ox + dx, 3), round(oy + dy, 3)
        net = p['pins'].get(num)
        k = (px, py)
        if num in skip or num in p.get('_nolabel', ()):
            done[k] = True
            continue
        if net:
            if done.get(k) is True:
                continue
            done[k] = True
            if net in POWER:
                out.append(power_symbol(net, px, py, OUT[a]))
            else:
                out.append(label(net, px, py, LANG[a]))
        else:
            done.setdefault(k, False)
    for k, v in done.items():
        if v is False:
            out.append([Sym('no_connect'), [Sym('at'), k[0], k[1]], [Sym('uuid'), U()]])
    return out



secs = []
for fname, (title, grps) in zip(FILES, SECTIONS):
    rects, lay, h = box_layout(fname, SECW)
    w = max([r[3] for r in rects] + [len(title) * 2.8])
    secs.append((title, w + 8, h + 14, rects, lay))
FLAGW = sum(max(20, len(n) * CH + 12) for n in flags)
secs.append(('Power flags', FLAGW + 8, 30, [], []))


def pack(SW):
    out, x, y, rowh = [], 15.0, 15.0, 0
    for sec in secs:
        if x + sec[1] > SW - 15 and x > 15:
            x = 15.0; y += rowh + 10; rowh = 0
        out.append((sec, x, y))
        x += sec[1] + 10; rowh = max(rowh, sec[2])
    return out, y + rowh


for PAPER, PW, PH in (('A2', 594, 420), ('A1', 841, 594), ('A0', 1189, 841)):
    placed, hneed = pack(PW)
    if hneed < PH - 45:
        break

items = []
BOXABS = []
for (title, sw, sh, rects, lay), sx, sy in placed:
    items.append(rect(sx, sy, sx + sw, sy + sh, 0.35, False, [0, 0, 132]))
    items.append(text(title, sx + 2, sy + 6.5, 3))
    bx, by = sx + 4, sy + 10                  # content origin inside the frame
    for t, x0, y0, x1, y1 in rects:
        items.append(rect(bx + x0, by + y0, bx + x1, by + y1, 0.2, True, [72, 72, 72]))
        items.append(text(t, bx + x0 + 2, by + y0 + 4.5, 2))
        BOXABS.append((t, (bx + x0, by + y0 + 5.5, bx + x1, by + y1)))
    for p, dx, dy in lay:
        p['_at'] = (snap(bx + dx), snap(by + dy))
        if '_off' not in p:                   # half-step shift that puts most pin ends on the 2.54 mm grid
            ps = pins_sch(p)
            on = lambda v: abs(v / 2.54 - round(v / 2.54)) < 1e-3
            best = max(((sx, sy) for sx in (0, 1.27) for sy in (0, 1.27)),
                       key=lambda s_: (sum(on(p['_at'][0] + s_[0] + x) and on(p['_at'][1] + s_[1] + y) for _, x, y, _a in ps), -s_[0] - s_[1]))
            p['_at'] = (round(p['_at'][0] + best[0], 3), round(p['_at'][1] + best[1], 3))
    for p, dx, dy in lay:                     # parts hanging on a pin: exact offset from the snapped hub
        if '_off' in p:
            hub, ox_, oy_ = p['_off']
            p['_at'] = (round(hub['_at'][0] + ox_, 3), round(hub['_at'][1] + oy_, 3))
    if title == 'Power flags':
        flag_xy = (bx, by)

# wires inside each box
from route import route_box
GRPS_OF = {t: g for bl in BOXES.values() for t, g in bl}
nw = nj = 0
for t, r in BOXABS:
    bparts = [p for p in parts if p['grp'] in GRPS_OF[t]]
    wires, juncs, nolabel = route_box(r, bparts, pins_sch, OUT, POWER, nets, CH, 1.5, also_out=set(flags))
    for ref, num in nolabel:
        next(p for p in bparts if p['ref'] == ref).setdefault('_nolabel', set()).add(num)
    for x0, y0, x1, y1 in wires:
        items.append([Sym('wire'), [Sym('pts'), [Sym('xy'), round(x0, 3), round(y0, 3)], [Sym('xy'), round(x1, 3), round(y1, 3)]],
                      [Sym('stroke'), [Sym('width'), 0], [Sym('type'), Sym('default')]], [Sym('uuid'), U()]])
    for x, y in juncs:
        items.append([Sym('junction'), [Sym('at'), round(x, 3), round(y, 3)], [Sym('diameter'), 0], [Sym('color'), 0, 0, 0, 0],
                      [Sym('uuid'), U()]])
    nw += len(wires); nj += len(juncs)
import route as _r
print('pins off the 2.54 grid:', len(_r.STATS['offgrid']), '| pins the router could not reach (kept labels):', len(_r.STATS['failed']))
print('wires:', nw, 'junctions:', nj, 'pins without label:', sum(len(p.get('_nolabel', ())) for p in parts))

for p in parts:
    items += symbol_items(p, '/' + root)
    p['_path'] = '/' + p['_uuid']             # footprint path on the PCB: root sheet + symbol

x, y = flag_xy
for i, n in enumerate(flags):
    fx, fy = snap(x + 5), snap(y + 8)
    items.append([Sym('symbol'), [Sym('lib_id'), 'power:PWR_FLAG'], [Sym('at'), fx, fy, 0], [Sym('unit'), 1],
                  [Sym('exclude_from_sim'), Sym('no')], [Sym('in_bom'), Sym('yes')], [Sym('on_board'), Sym('yes')],
                  [Sym('dnp'), Sym('no')], [Sym('uuid'), U()],
                  prop('Reference', '#FLG%02d' % (i + 1), fx, fy - 5, hide=True), prop('Value', 'PWR_FLAG', fx, fy - 4),
                  prop('Footprint', '', fx, fy, hide=True), prop('Datasheet', '', fx, fy, hide=True),
                  [Sym('pin'), '1', [Sym('uuid'), U()]],
                  [Sym('instances'), [Sym('project'), NAME, [Sym('path'), '/' + root, [Sym('reference'), '#FLG%02d' % (i + 1)], [Sym('unit'), 1]]]]])
    items.append(power_symbol(n, fx, fy, (0, 1)) if n in POWER else label(n, fx, fy, 270))
    x += max(20, len(n) * CH + 12)

# reference / value texts off wires, labels and other parts
from textfit import fit_texts
box_of_ref = {}
for t, r in BOXABS:
    for p in parts:
        if p['grp'] in GRPS_OF[t]:
            box_of_ref[p['ref']] = r
moved, kept = fit_texts(items, parts, pins_sch, box_of_ref, OUT)
import textfit as _tf
print('texts placed:', moved, '| texts with no clear spot (least overlap):', len(_tf.KEPT))

libs = {p['lib'] for p in parts} | {'power:PWR_FLAG'} | {v[0] for v in POWER.values()}
sch = header(root, PAPER, title_block('New 4WD camera robot - placement validation',
                                      'Generated from 4wd_camera_robot_spec.html - not routed; nets join by labels'), libs) + items + \
      [[Sym('sheet_instances'), [Sym('path'), '/', [Sym('page'), '1']]], [Sym('embedded_fonts'), Sym('no')]]
os.makedirs(PRJ, exist_ok=True)
open(f'{PRJ}/{NAME}.kicad_sch', 'w', encoding='utf-8').write(dump(sch) + chr(10))
for f in FILES:                               # sub-sheet files from the multi-sheet try
    if os.path.exists(f'{PRJ}/{f}.kicad_sch'):
        os.remove(f'{PRJ}/{f}.kicad_sch')
papers_used = PAPER
print('attach failed:', plan_fail, 'attached:', sum(len(p.get('_skip', ())) for p in parts) // 2)

# project files
pro = json.load(open(f'{PRJ}/{NAME}.kicad_pro')) if os.path.exists(f'{PRJ}/{NAME}.kicad_pro') else {'meta': {'filename': NAME + '.kicad_pro', 'version': 3}}
pro['sheets'] = [[root, 'Root']]
json.dump(pro, open(f'{PRJ}/{NAME}.kicad_pro', 'w'), indent=2)
open(f'{PRJ}/sym-lib-table', 'w').write(
    '(sym_lib_table\n  (version 7)\n  (lib (name "4wd_camera_robot")(type "KiCad")(uri "${KIPRJMOD}/kicad_parts/symbols/4wd_camera_robot.kicad_sym")(options "")(descr "Project symbols"))\n)\n')
open(f'{PRJ}/fp-lib-table', 'w').write(
    '(fp_lib_table\n  (version 7)\n  (lib (name "4wd_camera_robot")(type "KiCad")(uri "${KIPRJMOD}/kicad_parts/footprints/4wd_camera_robot.pretty")(options "")(descr "Copies from earlier boards + hand-solder variants"))\n)\n')

# save the placement data for the PCB step
json.dump([{k: v for k, v in p.items() if k not in ('_pins',)} for p in parts],
          open(os.path.dirname(os.path.abspath(__file__)) + '/parts.json', 'w'), indent=1, default=str)
print('parts:', len(parts), 'sheets:', papers_used)
