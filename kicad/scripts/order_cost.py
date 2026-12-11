"""Build docs/ordering/order_and_cost.html: JLCPCB order steps and cost estimate for the v1 board.

Reads the production BOM (kicad/production/bom.csv, from the Fabrication Toolkit) and the board (side, SMD/THT,
pad count, DNP flags),
looks up live stock and prices on the JLCPCB parts API and LCSC, and writes one HTML page.

    python3 kicad/scripts/order_cost.py            # from the repo root

Assumptions (edit the constants below):
  - 5 bare boards, 2 assembled by JLCPCB Economic PCBA, top side only.
  - JLC places every top-side SMD part with an LCSC number that is not DNP.
  - Bottom SMD parts, all through-hole parts and the off-board modules are bought separately and hand-soldered.
  - Either/or footprints count once: the alternative in ALTERNATIVES below is left out, like a DNP part.
"""
import csv, datetime, html, json, math, os, re, time, urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
K = os.path.join(ROOT, 'kicad')
BOM = os.path.join(K, 'production', 'bom.csv')
PCB = os.path.join(K, '4wd_camera_robot_neo.kicad_pcb')
OUT = os.path.join(ROOT, 'docs', 'ordering', 'order_and_cost.html')

PCBS, ASSEMBLED = 5, 5   # detail tables are for this order
QTYS = [5, 10, 20, 30, 100]   # quantity table: every board assembled
# JLCPCB Economic PCBA fees, from https://jlcpcb.com/help/article/pcb-assembly-price (updated 22 Oct 2026)
SETUP, STENCIL, JOINT, EXT_FEE, CONFIRM = 8.18, 1.53, 0.0016, 3.07, 0.45
# Not on a page we could read: estimates, check in the JLCPCB quote tool
# bare PCB (2-layer, about 135 x 158 mm outline with cut-outs, 1.6 mm, HASL, green) and shipping to France,
# low-high, by quantity
BOARD_MM = (135, 158)
PCB_Q = {5: (12, 22), 10: (18, 32), 20: (30, 50), 30: (40, 65), 100: (110, 170)}
SHIP_Q = {5: (15, 25), 10: (18, 30), 20: (22, 35), 30: (28, 45), 100: (55, 95)}
PCB_EST, SHIP_EST = PCB_Q[PCBS], SHIP_Q[PCBS]
VAT = 0.20                 # French VAT, collected at checkout (IOSS)

OFFBOARD = [  # (item, qty per robot, typical unit price USD, note): estimates, not live prices
    ('ESP32-CAM module with OV2640 camera (AI-Thinker)', 1, 6.0, 'U1, plugs into two 1x8 sockets'),
    ('1x8 female headers for the ESP32-CAM (2 per robot)', 2, 0.15, 'the U1 footprint is the socket pair'),
    ('0.96" OLED, I²C, SSD1306, 4 pins (GND VCC SCL SDA)', 2, 2.5, 'J10, J11 (or flat on J13, J14): check the pin order'),
    ('GY-521 MPU-6050 IMU module', 1, 1.5, 'J12'),
    ('VL53L0X time-of-flight module, 6 pins', 1, 3.0, 'J23 (or a 3.3 V HC-SR04P on J24 instead, about the same price)'),
    ('N20 gear motor (3 V, 300 rpm) with bracket', 4, 3.0, 'M3-M6'),
    ('43 mm rubber wheel for N20 (3 mm D-shaft)', 4, 1.0, 'plain wheels; price is an estimate'),
    ('SG90 micro servo', 2, 2.0, 'M1, M2'),
    ('Ball caster W420 with 2 x M3 6.5 mm standoffs', 1, 1.0, 'CST1, front'),
    ('18650 Li-ion cell', 1, 4.0, 'unprotected is fine: the board has DW01A protection'),
]
# Either/or footprints: the second one of each pair is not bought (default build)
ALTERNATIVES = {
    'J13': 'flat OLED socket, alternative to J10', 'J14': 'flat OLED socket, alternative to J11',
    'J24': 'HC-SR04P socket, alternative to the VL53L0X on J23',
    'J1': 'LiPo connector, alternative to the 18650 holder BT1', 'J3': 'screw terminal, alternative to BT1',
    'SW2': 'push-button power switch, alternative to the slide switch SW3',
}

JLC_URL = 'https://jlcpcb.com/api/overseas-pcb-order/v1/shoppingCart/smtGood/selectSmtComponentList'
LCSC_URL = 'https://wmsc.lcsc.com/ftps/wm/product/detail?productCode='
UA = {'User-Agent': 'Mozilla/5.0', 'Content-Type': 'application/json'}


def jlc(code):
    body = json.dumps({'keyword': code, 'currentPage': 1, 'pageSize': 10}).encode()
    d = json.load(urllib.request.urlopen(urllib.request.Request(JLC_URL, data=body, headers=UA), timeout=30))
    for c in ((d.get('data') or {}).get('componentPageInfo') or {}).get('list') or []:
        if c.get('componentCode') == code:
            return dict(lib=c.get('componentLibraryType'), pref=bool(c.get('preferredComponentFlag')),
                        stock=c.get('stockCount') or 0,
                        ladder=[(x['startNumber'], x['productPrice']) for x in c.get('componentPrices') or []])
    return None


def lcsc(code):
    d = json.load(urllib.request.urlopen(urllib.request.Request(LCSC_URL + code, headers=UA), timeout=30))
    r = d.get('result') or {}
    if not r:
        return None
    return dict(stock=r.get('stockNumber') or 0, min=r.get('minBuyNumber') or 1, step=r.get('split') or 1,
                ladder=[(x['ladder'], x['usdPrice']) for x in r.get('productPriceList') or []])


def price_at(ladder, n):
    p = None
    for start, price in sorted(ladder):
        if n >= start or p is None:
            p = price
    return p or 0.0


def board_info():
    s = open(PCB, encoding='utf-8').read()
    info = {}
    for f in re.split(r'\n\t\(footprint ', s)[1:]:
        ref = re.search(r'\(property "Reference" "([^"]+)"', f).group(1)
        attr = re.search(r'\(attr ([^)]*)\)', f)
        info[ref] = dict(bottom=re.search(r'\(layer "([^"]+)"\)', f).group(1) == 'B.Cu', dnp=bool(attr and 'dnp' in attr.group(1)) or '(dnp yes)' in f,
                         smd=bool(attr and 'smd' in attr.group(1)),
                         pads=len(re.findall(r'\n\t\t\(pad "[^"]*" (?:smd|thru_hole)', f)))
    return info


def money(x):
    return '$%.2f' % x


def main():
    fp = board_info()
    rows = []
    for r in csv.DictReader(open(BOM, encoding='utf-8-sig')):
        refs = [x for x in re.split(r'[,\s]+', r['Designator'].strip()) if x]
        code = r['LCSC Part #'].strip()
        if not re.fullmatch(r'C\d+', code):
            code = ''
        keep = [x for x in refs if x not in ALTERNATIVES and not fp.get(x, {}).get('dnp')]
        for x in refs:
            if x not in keep:
                why = ('alternative: ' + ALTERNATIVES[x]) if x in ALTERNATIVES else 'not fitted (DNP)'
                rows.append(dict(Refs=x, Value=r['Value'], LCSC='', DNP=why))
        if keep:
            rows.append(dict(Refs=','.join(keep), Value=r['Value'], LCSC=code, DNP=''))
    jlc_lines, hand_lines, skipped = [], [], []
    cache = {}
    for r in rows:
        refs = re.split(r'[,\s]+', r['Refs'].strip())
        code = r['LCSC'].strip()
        if r['DNP'] or not code:
            skipped.append((r, r['DNP'] or 'no part to buy (pads only, or a module listed below)'))
            continue
        top_smd = [x for x in refs if x in fp and fp[x]['smd'] and not fp[x]['bottom']]
        other = [x for x in refs if x not in top_smd]
        if code not in cache:
            cache[code] = (jlc(code), lcsc(code))
            time.sleep(0.3)
        j, l = cache[code]
        if top_smd:
            jlc_lines.append(dict(r=r, refs=top_smd, code=code, j=j, joints=sum(fp[x]['pads'] for x in top_smd)))
        if other:
            hand_lines.append(dict(r=r, refs=other, code=code, l=l, j=j))

    def merge(lines):
        by = {}
        for x in lines:
            if x['code'] in by:
                y = by[x['code']]
                y['refs'] += x['refs']
                y['joints'] = y.get('joints', 0) + x.get('joints', 0)
                if x['r']['Value'] not in y['r']['Value'].split(' / '):
                    y['r'] = dict(y['r'], Value=y['r']['Value'] + ' / ' + x['r']['Value'])
            else:
                by[x['code']] = dict(x, refs=list(x['refs']), r=dict(x['r']))
        return list(by.values())
    jlc_lines, hand_lines = merge(jlc_lines), merge(hand_lines)

    # JLC assembly
    ext = [x for x in jlc_lines if x['j'] and x['j']['lib'] != 'base']
    ext_fee_lines = [x for x in ext if not x['j']['pref']]
    joints = sum(x['joints'] for x in jlc_lines)
    parts_jlc = 0.0
    for x in jlc_lines:
        n = len(x['refs']) * ASSEMBLED
        x['n'] = n
        x['unit'] = price_at(x['j']['ladder'], n) if x['j'] else 0.0
        x['cost'] = x['unit'] * n
        parts_jlc += x['cost']
    asm = SETUP + STENCIL + joints * ASSEMBLED * JOINT + EXT_FEE * len(ext_fee_lines) + CONFIRM

    # LCSC order for hand-soldered parts (enough for the assembled boards)
    parts_lcsc = 0.0
    for x in hand_lines:
        need = len(x['refs']) * ASSEMBLED
        l = x['l']
        if l:
            buy = max(need, l['min'])
            buy = int(math.ceil(buy / l['step']) * l['step'])
            x.update(need=need, buy=buy, unit=price_at(l['ladder'], buy), stock=l['stock'])
        else:
            x.update(need=need, buy=need, unit=0.0, stock=0)
        x['cost'] = x['unit'] * x['buy']
        parts_lcsc += x['cost']

    off_per_robot = sum(q * p for _, q, p, _ in OFFBOARD)
    off_total = off_per_robot * ASSEMBLED
    lo = PCB_EST[0] + asm + parts_jlc + SHIP_EST[0]
    hi = PCB_EST[1] + asm + parts_jlc + SHIP_EST[1]
    d0 = datetime.date.today(); today = '%d %s' % (d0.day, d0.strftime('%B %Y'))
    out_of_stock = [x for x in jlc_lines if not x['j'] or x['j']['stock'] < x['n']] + \
                   [x for x in hand_lines if x['stock'] < x['buy']]

    # cost by quantity, every board assembled
    def lcsc_buy(x, n):
        need = len(x['refs']) * n
        l = x['l']
        if not l:
            return need, 0.0
        buy = int(math.ceil(max(need, l['min']) / l['step']) * l['step'])
        return buy, price_at(l['ladder'], buy) * buy
    qrows = []
    for n in QTYS:
        a = SETUP + STENCIL + joints * n * JOINT + EXT_FEE * len(ext_fee_lines) + CONFIRM
        pj = sum(price_at(x['j']['ladder'], len(x['refs']) * n) * len(x['refs']) * n for x in jlc_lines if x['j'])
        pl = sum(lcsc_buy(x, n)[1] for x in hand_lines)
        mo = off_per_robot * n
        lo_n = PCB_Q[n][0] + a + pj + SHIP_Q[n][0] + pl + mo
        hi_n = PCB_Q[n][1] + a + pj + SHIP_Q[n][1] + pl + mo
        qrows.append(dict(n=n, pcb=PCB_Q[n], asm=a, pj=pj, ship=SHIP_Q[n], pl=pl, mo=mo, lo=lo_n, hi=hi_n,
                          jlc_lo=PCB_Q[n][0] + a + pj + SHIP_Q[n][0], jlc_hi=PCB_Q[n][1] + a + pj + SHIP_Q[n][1]))
    nmax = max(QTYS)
    short = [x for x in jlc_lines if x['j'] and x['j']['stock'] < len(x['refs']) * nmax] + \
            [x for x in hand_lines if x['l'] and x['l']['stock'] < len(x['refs']) * nmax]

    E = html.escape

    def tr(cells, cls=''):
        return '<tr%s>%s</tr>' % (' class="%s"' % cls if cls else '', ''.join('<td>%s</td>' % c for c in cells))

    def link(code):
        return '<a href="https://jlcpcb.com/partdetail/%s">%s</a>' % (code, code)

    jlc_rows = ''.join(tr([E(' '.join(x['refs'])), E(x['r']['Value']), link(x['code']),
                           ('Basic' if x['j'] and x['j']['lib'] == 'base' else
                            'Preferred ext.' if x['j'] and x['j']['pref'] else 'Extended') if x['j'] else 'not found',
                           x['n'], '%d' % (x['j']['stock'] if x['j'] else 0), money(x['unit']), money(x['cost'])],
                          'warn' if (not x['j'] or x['j']['stock'] < x['n']) else '')
                       for x in sorted(jlc_lines, key=lambda x: x['refs'][0]))
    hand_rows = ''.join(tr([E(' '.join(x['refs'])), E(x['r']['Value']),
                            '<a href="https://www.lcsc.com/product-detail/%s.html">%s</a>' % (x['code'], x['code']),
                            x['need'], x['buy'], x['stock'], money(x['unit']), money(x['cost'])],
                           'warn' if x['stock'] < x['buy'] else '')
                        for x in sorted(hand_lines, key=lambda x: x['refs'][0]))
    rng = lambda t: '%s – %s' % (money(t[0]), money(t[1]))
    qhead = '<tr><th>Per order</th>' + ''.join('<th>%d boards</th>' % q['n'] for q in qrows) + '</tr>'
    qtable = qhead + ''.join(tr(['<strong>%s</strong>' % lab if bold else lab] + [f(q) for q in qrows], 'total' if bold else '')
        for lab, f, bold in [
            ('Bare PCBs (estimate)', lambda q: rng(q['pcb']), 0),
            ('JLC assembly fees', lambda q: money(q['asm']), 0),
            ('JLC-placed parts', lambda q: money(q['pj']), 0),
            ('Shipping to France (estimate)', lambda q: rng(q['ship']), 0),
            ('JLCPCB order', lambda q: rng((q['jlc_lo'], q['jlc_hi'])), 1),
            ('Hand-solder parts (LCSC)', lambda q: money(q['pl']), 0),
            ('Modules, motors, battery (estimate)', lambda q: money(q['mo']), 0),
            ('Everything', lambda q: rng((q['lo'], q['hi'])), 1),
            ('Per robot, everything', lambda q: rng((q['lo'] / q['n'], q['hi'] / q['n'])), 1),
            ('Per board, JLCPCB order only', lambda q: rng((q['jlc_lo'] / q['n'], q['jlc_hi'] / q['n'])), 0),
        ])
    mid = lambda t: (t[0] + t[1]) / 2
    def unit_cells(q):
        n = q['n']
        board = mid((q['jlc_lo'], q['jlc_hi'])) / n
        tot = mid((q['lo'], q['hi'])) / n
        return [str(n), money(board), money(q['pl'] / n), money(q['mo'] / n),
                '<strong>%s</strong>' % money(tot), money(tot * (1 + VAT)),
                '%s – %s' % (money(q['lo'] / n), money(q['hi'] / n))]
    utable = ('<tr><th>Robots ordered</th><th>Board, assembled by JLCPCB<br>(PCB, assembly, parts, shipping)</th>'
              '<th>Parts you solder</th><th>Modules, motors, battery</th><th>Price of one robot</th>'
              '<th>With {:.0f} % VAT</th><th>Range (estimates)</th></tr>'.format(VAT * 100)
              + ''.join(tr(unit_cells(q)) for q in qrows))
    short_li = ''.join('<li>%s %s (%s): %d needed for %d boards, %d in stock</li>' % (
        E(' '.join(x['refs'])), E(x['r']['Value']), x['code'], len(x['refs']) * nmax, nmax,
        (x['j'] or {}).get('stock', 0) if x in jlc_lines else (x['l'] or {}).get('stock', 0)) for x in short) or '<li>none</li>'
    off_rows = ''.join(tr([E(i), q * ASSEMBLED, money(p), money(q * p * ASSEMBLED), E(n)]) for i, q, p, n in OFFBOARD)
    skip_rows = ''.join(tr([E(r['Refs']), E(r['Value']), E(why)]) for r, why in skipped)
    oos = ''.join('<li>%s %s (%s)</li>' % (E(' '.join(x['refs'])), E(x['r']['Value']), x['code']) for x in out_of_stock) \
        or '<li>none</li>'

    CSS = '''body{font-family:system-ui,sans-serif;max-width:1000px;margin:2em auto;padding:0 1em;line-height:1.55;color:#222;background:#fafaf7}
table{border-collapse:collapse;margin:.6em 0 1.2em;font-size:.9em}td,th{border:1px solid #ccc;padding:.25em .5em;text-align:left;vertical-align:top}
th{background:#f1efe8}tr.warn td{background:#fdecea}tr.total td{font-weight:600;background:#f1efe8}code{background:#f1efe8;padding:0 .2em}
.note{border-left:4px solid #d4a106;background:#fff8e1;padding:.5em .9em;margin:1em 0}h2{margin-top:1.8em}ol li{margin:.3em 0}'''
    H = '<th>%s</th>'
    page = f'''<!doctype html><html lang="en"><head><meta charset="utf-8"><title>4wd_camera_robot_neo v1: order and cost</title>
<style>{CSS}</style></head><body>
<h1>4wd_camera_robot_neo v1: order and cost</h1>
<p>Prices checked on {today} from the JLCPCB parts library and LCSC, in US dollars without VAT. Made by
<code>kicad/scripts/order_cost.py</code>; run it again for fresh prices. Plan: <strong>{PCBS} boards, {ASSEMBLED} assembled</strong>
by JLCPCB Economic PCBA (top side only); bottom-side SMD parts, through-hole parts and modules are hand-soldered.</p>

<h2>Price of one robot</h2>
<p>What a single robot costs, depending on how many you order. Every board is assembled by JLCPCB; you solder the
through-hole and bottom-side parts and plug in the modules. Prices in US dollars without VAT unless stated; the
"With VAT" column is what you pay in France.</p>
<table>{utable}</table>
<p>The bare PCB and shipping prices are estimates, so each price uses the middle of its range; the last column shows the
full range. Ordering more spreads JLCPCB's fixed fees (setup, stencil, {len(ext_fee_lines)} Extended part types,
{money(SETUP + STENCIL + EXT_FEE * len(ext_fee_lines) + CONFIRM)} per order) over more boards.</p>

<h2>Total per order</h2>
<p>Every board assembled by JLCPCB Economic PCBA (top side). Volume price breaks from JLCPCB and LCSC are applied per
quantity; the setup, stencil and Extended-part fees are paid once per order, so the cost per board falls quickly.
VAT (20 %) is not included.</p>
<table>{qtable}</table>
<p><strong>Stock for {nmax} boards:</strong></p><ul>{short_li}</ul>
<p>The modules line uses single-unit AliExpress prices; at 30 or 100 robots, buying in lots is usually 20–40 % cheaper.</p>

<h2>Detail for {PCBS} boards</h2>
<table><tr>{H % 'Item'}{H % 'Cost'}{H % 'Source'}</tr>
{tr(['{} bare PCBs, 2-layer, {} × {} mm'.format(PCBS, *BOARD_MM), '{} – {} (estimate)'.format(money(PCB_EST[0]), money(PCB_EST[1])), 'JLCPCB quote tool'])}
{tr(['Assembly fees: setup {}, stencil {}, {} joints × {} boards, {} Extended part types × {}, placement check {}'.format(money(SETUP), money(STENCIL), joints, ASSEMBLED, len(ext_fee_lines), money(EXT_FEE), money(CONFIRM)), money(asm), 'JLCPCB price page'])}
{tr(['JLC-placed parts for {} boards ({} lines)'.format(ASSEMBLED, len(jlc_lines)), money(parts_jlc), 'JLCPCB parts library'])}
{tr(['Shipping to France', '{} – {} (estimate)'.format(money(SHIP_EST[0]), money(SHIP_EST[1])), 'JLCPCB checkout'])}
{tr(['<strong>JLCPCB order total</strong>', '<strong>{} – {}</strong> + {:.0f} % VAT'.format(money(lo), money(hi), VAT * 100), ''], 'total')}
{tr(['Hand-solder parts from LCSC ({} lines, minimum order quantities included)'.format(len(hand_lines)), money(parts_lcsc), 'LCSC, plus LCSC shipping'])}
{tr(['Modules, motors, wheels, battery for {} robots'.format(ASSEMBLED), money(off_total) + ' (estimate)', 'AliExpress or similar'])}
{tr(['<strong>Everything for {} robots</strong>'.format(ASSEMBLED), '<strong>about {} – {}</strong> + VAT'.format(money(lo + parts_lcsc + off_total), money(hi + parts_lcsc + off_total)), ''], 'total')}
</table>
<div class="note">The PCB and shipping prices are estimates: JLCPCB's price pages for them did not load. The quote tool
gives the exact figure when you upload the Gerber zip. JLCPCB may also add a few spare parts (attrition) and
round part quantities up; the parts total above does not include that.</div>

<h2>Before ordering</h2>
<ol>
<li><strong>Choose the either/or parts.</strong> This page prices the default build: OLEDs upright (J10, J11), VL53L0X on J23,
18650 holder BT1, slide switch SW3, 4700 µF bulk capacitors C13/C14. Mark the alternatives you don't fit as DNP
(J13, J14, J24, J1, J3, SW2, C15, C16) and tick <em>Exclude DNP</em> in the Fabrication Toolkit, so JLCPCB doesn't buy them.</li>
<li><strong>Regenerate the production files</strong> with the JLCPCB Fabrication Toolkit button after any change. The files land in
<code>kicad/production/</code>: Gerber zip, <code>bom.csv</code>, <code>positions.csv</code>.</li>
<li><strong>Out of stock now</strong> (rows in red below):<ul>{oos}</ul></li>
</ol>

<h2>JLCPCB order, step by step</h2>
<ol>
<li>Go to <a href="https://cart.jlcpcb.com/quote">cart.jlcpcb.com/quote</a> and upload <code>kicad/production/4wd_camera_robot_neo_v1.zip</code>.</li>
<li>PCB options: 2 layers, about {BOARD_MM[0]} × {BOARD_MM[1]} mm (read from the Gerbers), quantity {PCBS}, thickness 1.6 mm, HASL lead-free or HASL,
any colour (green is cheapest and fastest), other options at their defaults.</li>
<li>Turn on <strong>PCB Assembly</strong>: <em>Economic</em>, <em>Top side</em>, quantity <strong>{ASSEMBLED}</strong>,
tooling holes "Added by JLCPCB", "Confirm parts placement" <em>Yes</em> (costs {money(CONFIRM)}, worth it for the rotation check).</li>
<li>Next: upload <code>bom.csv</code> and <code>positions.csv</code> from <code>kicad/production/</code>.</li>
<li>On the parts page, JLCPCB matches each line by its LCSC number. Through-hole and bottom-side lines show as
not placed; leave them unticked. Check that every top-side SMD line below is ticked and in stock.</li>
<li><strong>Check the placement preview</strong> part by part. The plugin corrects the rotation for standard KiCad footprints, but these
board footprints are custom and need a careful look: pin 1 or polarity must match the silkscreen.
<ul><li>L9110S (<code>so-8_HandSolder</code>), TP4056 (<code>ESOP-8_EP</code>)</li>
<li>XL-5050RGBC-2812B NeoPixels (5050), the two USB-C sockets, the B3FS buttons, the 470 µF capacitor</li>
<li>SOT-23 transistors and SOT-23-6 chips, SOIC-16 and TSSOP chips (usually right, but look at pin 1)</li>
<li>Diodes and LEDs: the cathode bar must match the silkscreen</li></ul>
If one is wrong, rotate it in the preview, or add a <code>JLCPCB Rotation Offset</code> field to that symbol and regenerate.</li>
<li>Pay and track. Economic PCBA usually ships in about a week after the parts are confirmed.</li>
</ol>

<h2>Parts JLCPCB places (top-side SMD, per {ASSEMBLED} boards)</h2>
<p>{len(jlc_lines)} lines, {joints} solder joints per board. Basic parts have no loading fee; each Extended part type costs
{money(EXT_FEE)}; Preferred Extended parts are counted here without the fee (JLCPCB waives it for Economic, check at checkout).</p>
<table><tr>{H % 'Refs'}{H % 'Value'}{H % 'LCSC'}{H % 'Type'}{H % 'Qty'}{H % 'JLC stock'}{H % 'Unit'}{H % 'Cost'}</tr>{jlc_rows}
{tr(['', '', '', '', '', '', 'Total', money(parts_jlc)], 'total')}</table>

<h2>Parts you solder by hand (LCSC order)</h2>
<p>Bottom-side SMD parts, all through-hole parts and BT1. "Buy" is the
need for {ASSEMBLED} boards rounded up to LCSC's minimum order. You can add these to the same JLCPCB order as
"parts only", or order them from <a href="https://www.lcsc.com">lcsc.com</a>.</p>
<table><tr>{H % 'Refs'}{H % 'Value'}{H % 'LCSC'}{H % 'Need'}{H % 'Buy'}{H % 'LCSC stock'}{H % 'Unit'}{H % 'Cost'}</tr>{hand_rows}
{tr(['', '', '', '', '', '', 'Total', money(parts_lcsc)], 'total')}</table>

<h2>Modules and mechanical parts (for {ASSEMBLED} robots)</h2>
<p>Typical AliExpress prices, not checked live.</p>
<table><tr>{H % 'Item'}{H % 'Qty'}{H % 'Unit'}{H % 'Cost'}{H % 'Note'}</tr>{off_rows}
{tr(['', '', 'Total', money(off_total), ''], 'total')}</table>

<h2>Not bought</h2>
<table><tr>{H % 'Refs'}{H % 'Value'}{H % 'Why'}</tr>{skip_rows}</table>
<p>Default build: OLEDs upright on J10/J11, VL53L0X on J23, 18650 holder BT1, slide switch SW3, 4700 µF capacitors
C13/C14. The alternatives above are left out of the cost. To price another build, edit <code>ALTERNATIVES</code> in the
script (C15/C16 are already DNP on the board) and run it again.</p>
</body></html>'''
    open(OUT, 'w', encoding='utf-8').write(page)
    print('wrote', OUT)
    print('JLC lines %d, joints/board %d, extended w/ fee %d, assembly %.2f, JLC parts %.2f, LCSC parts %.2f, modules %.2f'
          % (len(jlc_lines), joints, len(ext_fee_lines), asm, parts_jlc, parts_lcsc, off_total))
    print('JLC order %.2f-%.2f; everything %.2f-%.2f' % (lo, hi, lo + parts_lcsc + off_total, hi + parts_lcsc + off_total))
    print('out of stock:', [(' '.join(x['refs']), x['code']) for x in out_of_stock])


if __name__ == '__main__':
    main()
