"""Build an LCSC cart for N hand-assembled robots: CSV files for the LCSC BOM tool and a formatted HTML page.

Reads kicad/production/bom.csv (Fabrication Toolkit), adds the parts that are not in it (the VL53L0X riser,
the ESP32-CAM sockets), subtracts what earlier LCSC orders bought (CSV exports in 00_inventory/csvs),
and looks up live stock, minimum order and price on LCSC.

    python kicad/scripts/lcsc_cart.py [robots] [inventory_csv_folder]      # from the repo root

Writes docs/ordering/lcsc_cart_<N>_robots.csv (what is still missing), docs/ordering/lcsc_cart_<N>_robots_full.csv (everything,
ignoring past orders) and docs/ordering/lcsc_cart_<N>_robots.html.

Default build: every part soldered by hand (no JLCPCB assembly), OLEDs upright, VL53L0X on its riser,
slide switch, 4700 uF bulk capacitors. Past orders count as stock: parts already used are not known.
"""
import csv, datetime, glob, html, json, math, os, re, sys, time, urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
BOM = os.path.join(ROOT, 'kicad', 'production', 'bom.csv')
N = int(sys.argv[1]) if len(sys.argv) > 1 else 5
INV = sys.argv[2] if len(sys.argv) > 2 else os.path.normpath(os.path.join(ROOT, '..', '..', '..', '00_inventory', 'csvs'))
OUT = os.path.join(ROOT, 'docs', 'ordering', 'lcsc_cart_%d_robots' % N)

# Either/or footprints left out of the default build (DNP C15/C16 too)
ALTERNATIVES = {'J13', 'J14', 'J24', 'J1', 'J3', 'SW2', 'C15', 'C16'}
# Not bought at LCSC
ELSEWHERE = {'BT1': 'out of stock at LCSC; buy the MPD BH-18650-PC at Mouser or Digikey. '
                    'LCSC C2988620 is an SMT holder and does not fit the through-hole footprint'}
# Pin headers sold as 40-pin strips: count pins, not lines
STRIPS = {'C2337': 40}
PINS = {'J5': 10, 'J19': 3, 'J20': 3, 'J21': 3, 'J22': 3}
# Parts not in the main board BOM, per robot: (LCSC, refs, value, qty, pins for strips)
EXTRA = [
    ('C27438', 'U1 sockets', 'ESP32-CAM 1x8 female header', 2, 0),
    ('C314285', 'riser C1', '100nF (VL53L0X riser)', 1, 0),
    ('C7496834', 'riser D1', 'red PWR LED (VL53L0X riser)', 1, 0),
    ('C95781', 'riser R1', '1k (VL53L0X riser)', 1, 0),
    ('C40877', 'riser J2', '1x6 female header, straight (VL53L0X riser socket)', 1, 0),
    ('C2337', 'riser J1', '1x6 pins cut from a 40-pin strip (VL53L0X riser)', 0, 6),
]
# Buy at least this many (price break or spares): PCA9685 at 10 costs $2.73 each instead of $3.20 (11 Dec 2026)
BUY_AT_LEAST = {'C2678753': 10}
# Parts that count as the same for stock (BOM code -> codes bought earlier)
SAME = {'C16581': ['C725790']}
# Groups for the page, by footprint/value
GROUPS = [('Chips', r'^U'), ('Transistors and diodes', r'^(Q|D[12347]\b)'), ('LEDs', r'^D'),
          ('Resistors', r'^R'), ('Capacitors and inductor', r'^(C|L)'), ('Switches and buzzer', r'^(SW|BZ)'),
          ('Connectors and headers', r'^(J|U1 |riser J)'), ('Riser parts', r'^riser')]

UA = {'User-Agent': 'Mozilla/5.0'}


def lcsc(code):
    try:
        d = json.load(urllib.request.urlopen(urllib.request.Request(
            'https://wmsc.lcsc.com/ftps/wm/product/detail?productCode=' + code, headers=UA), timeout=30))
    except Exception:
        return None
    r = d.get('result') or {}
    if not r:
        return None
    return dict(stock=r.get('stockNumber') or 0, min=r.get('minBuyNumber') or 1, step=r.get('split') or 1,
                mpn=r.get('productModel') or '', brand=r.get('brandNameEn') or '',
                desc=(r.get('productIntroEn') or '').replace(' RoHS', ''), pkg=r.get('encapStandard') or '',
                ladder=[(x['ladder'], x['usdPrice']) for x in r.get('productPriceList') or []])


def price_at(ladder, n):
    p = None
    for start, price in sorted(ladder):
        if n >= start or p is None:
            p = price
    return p or 0.0


def bought():
    have, orders = {}, []
    for f in sorted(glob.glob(os.path.join(INV, '*.csv'))):
        orders.append(os.path.basename(f))
        for r in csv.DictReader(open(f, encoding='utf-8-sig', errors='replace')):
            c = (r.get('LCSC Part Number') or '').strip()
            if c:
                have[c] = have.get(c, 0) + int(re.sub(r'\D', '', r.get('Quantity') or '0') or 0)
    return have, orders


def main():
    lines, elsewhere = {}, []

    def add(code, refs, value, qty, pins=0):
        x = lines.setdefault(code, dict(code=code, refs=[], values=[], qty=0, pins=0))
        x['refs'] += refs
        if value not in x['values']:
            x['values'].append(value)
        x['qty'] += qty
        x['pins'] += pins

    for r in csv.DictReader(open(BOM, encoding='utf-8-sig')):
        refs = [x for x in re.split(r'[,\s]+', r['Designator'].strip()) if x and x not in ALTERNATIVES]
        code = r['LCSC Part #'].strip()
        if not refs:
            continue
        for x in [x for x in refs if x in ELSEWHERE]:
            elsewhere.append((x, r['Value'], ELSEWHERE[x]))
        refs = [x for x in refs if x not in ELSEWHERE]
        if refs and re.fullmatch(r'C\d+', code):
            add(code, refs, r['Value'], len(refs), sum(PINS.get(x, 0) for x in refs))
    for code, ref, value, qty, pins in EXTRA:
        add(code, [ref], value, qty, pins)

    have, orders = bought()
    rows = []
    for x in lines.values():
        c = x['code']
        if c in STRIPS:
            x['qty'] = math.ceil(x['pins'] * N / STRIPS[c])  # strips for N robots
            need = x['qty']
            x['per'] = '%d pins' % x['pins']
        else:
            need = x['qty'] * N
            x['per'] = str(x['qty'])
        got = have.get(c, 0) + sum(have.get(s, 0) for s in SAME.get(c, []))
        info = lcsc(c)
        time.sleep(0.25)
        short = max(0, need - got)

        def round_buy(n):
            if not n:
                return 0
            if not info:
                return max(n, BUY_AT_LEAST.get(c, 0))
            n = max(n, BUY_AT_LEAST.get(c, 0))
            return int(math.ceil(max(n, info['min']) / info['step']) * info['step'])
        buy, full = round_buy(short), round_buy(need)
        unit = price_at(info['ladder'], buy) if info and buy else 0.0
        funit = price_at(info['ladder'], full) if info else 0.0
        rows.append(dict(x, need=need, got=got, short=short, buy=buy, full=full, unit=unit, cost=unit * buy,
                         fcost=funit * full, info=info or {}, refs_s=', '.join(sorted(x['refs'], key=natkey))))

    for r in rows:
        first = r['refs_s']
        r['group'] = next((g for g, rx in GROUPS if re.match(rx, first)), 'Other') \
            if not first.startswith('riser') else 'Riser parts'
        if first.startswith('U1 '):
            r['group'] = 'Connectors and headers'
    order = [g for g, _ in GROUPS] + ['Other']
    rows.sort(key=lambda r: (order.index(r['group']), natkey(r['refs_s'])))

    # CSV for the LCSC BOM tool (lcsc.com/bom): one line per part
    def write_csv(path, key):
        with open(path, 'w', newline='', encoding='utf-8') as f:
            w = csv.writer(f)
            w.writerow(['LCSC Part Number', 'Quantity', 'Manufacture Part Number', 'Manufacturer',
                        'Customer NO.', 'Description'])
            for r in rows:
                if r[key]:
                    w.writerow([r['code'], r[key], r['info'].get('mpn', ''), r['info'].get('brand', ''),
                                r['refs_s'][:60], ' / '.join(r['values'])])
    write_csv(OUT + '.csv', 'buy')
    write_csv(OUT + '_full.csv', 'full')

    E = html.escape
    money = lambda v: '$%.2f' % v
    d0 = datetime.date.today()
    today = '%d %s' % (d0.day, d0.strftime('%B %Y'))
    tot = sum(r['cost'] for r in rows)
    ftot = sum(r['fcost'] for r in rows)
    nbuy = sum(1 for r in rows if r['buy'])
    low = [r for r in rows if r['info'] and r['info']['stock'] < max(r['buy'], 1)]
    body = ''
    for g in order:
        gr = [r for r in rows if r['group'] == g]
        if not gr:
            continue
        body += '<tr class="grp"><td colspan="10">%s</td></tr>' % g
        for r in gr:
            cls = 'buy' if r['buy'] else 'ok'
            if r in low:
                cls += ' warn'
            body += ('<tr class="%s"><td>%s</td><td>%s<div class="mpn">%s %s</div></td>'
                     '<td><a href="https://www.lcsc.com/product-detail/%s.html">%s</a></td>'
                     '<td class="n">%s</td><td class="n">%d</td><td class="n">%d</td><td class="n strong">%s</td>'
                     '<td class="n">%s</td><td class="n">%s</td><td class="n">%s</td></tr>') % (
                cls, E(r['refs_s']), E(' / '.join(r['values'])), E(r['info'].get('brand', '')),
                E(r['info'].get('mpn', '')), r['code'], r['code'], r['per'], r['need'], r['got'],
                r['buy'] or '–', '{:,}'.format(r['info'].get('stock', 0)) if r['info'] else '?',
                money(r['unit']) if r['buy'] else '', money(r['cost']) if r['buy'] else '')
    else_rows = ''.join('<li><strong>%s</strong> %s: %s</li>' % (E(a), E(b), E(c)) for a, b, c in elsewhere)
    low_rows = ''.join('<li>%s %s: %d to buy, %d in stock</li>' % (r['code'], E(' / '.join(r['values'])),
                                                                 r['buy'], r['info']['stock']) for r in low) or '<li>none</li>'
    base = os.path.basename(OUT)
    page = f'''<!doctype html><html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>LCSC cart for {N} robots</title>
<style>
:root{{--ink:#1f2328;--muted:#5f6670;--line:#d9dce1;--bg:#fafaf7;--head:#eef0f3;--buy:#fff;--ok:#f4f6f4;--accent:#0b6e4f;--warn:#fdecea}}
*{{box-sizing:border-box}}body{{font-family:system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;max-width:1180px;margin:2em auto;padding:0 1.2em;line-height:1.5;color:var(--ink);background:var(--bg)}}
h1{{margin:.2em 0 .1em;font-size:1.9em}}h2{{margin-top:1.8em;border-bottom:2px solid var(--line);padding-bottom:.2em}}
.sub{{color:var(--muted);margin:0 0 1.2em}}
.cards{{display:grid;grid-template-columns:repeat(auto-fit,minmax(190px,1fr));gap:.8em;margin:1.2em 0}}
.card{{background:#fff;border:1px solid var(--line);border-radius:10px;padding:.8em 1em}}
.card .v{{font-size:1.6em;font-weight:700;color:var(--accent)}}.card .l{{color:var(--muted);font-size:.9em}}
table{{border-collapse:collapse;width:100%;font-size:.88em;background:#fff;border:1px solid var(--line)}}
th,td{{border-bottom:1px solid var(--line);padding:.35em .55em;text-align:left;vertical-align:top}}
th{{background:var(--head);position:sticky;top:0;font-weight:600}}
td.n,th.n{{text-align:right;white-space:nowrap}}td.strong{{font-weight:700}}
tr.grp td{{background:#e4efe9;font-weight:700;color:var(--accent);padding-top:.5em}}
tr.ok td{{color:var(--muted);background:var(--ok)}}tr.warn td{{background:var(--warn)}}
.mpn{{color:var(--muted);font-size:.85em}}a{{color:var(--accent)}}
tfoot td{{font-weight:700;background:var(--head)}}
.note{{border-left:4px solid #d4a106;background:#fff8e1;padding:.6em 1em;margin:1em 0;border-radius:0 6px 6px 0}}
code{{background:var(--head);padding:0 .25em;border-radius:3px}}ol li,ul li{{margin:.3em 0}}
@media print{{body{{max-width:none;margin:0}}th{{position:static}}.cards{{grid-template-columns:repeat(4,1fr)}}}}
</style></head><body>
<h1>LCSC cart for {N} robots</h1>
<p class="sub">4wd_camera_robot_neo main board plus the VL53L0X riser, every part soldered by hand. Prices and stock checked on
LCSC on {today}, in US dollars without VAT or shipping. Made by <code>kicad/scripts/lcsc_cart.py</code>.</p>

<div class="cards">
<div class="card"><div class="v">{nbuy}</div><div class="l">part lines to buy (of {len(rows)})</div></div>
<div class="card"><div class="v">{money(tot)}</div><div class="l">cart, after what you already bought</div></div>
<div class="card"><div class="v">{money(ftot)}</div><div class="l">everything for {N} robots, ignoring past orders</div></div>
<div class="card"><div class="v">{len(orders)}</div><div class="l">past LCSC orders counted as stock</div></div>
</div>

<h2>Upload to LCSC</h2>
<ol>
<li>Open the <a href="https://www.lcsc.com/bom">LCSC BOM tool</a> and upload <code>{base}.csv</code>
(only what is missing) or <code>{base}_full.csv</code> (everything for {N} robots).</li>
<li>Match the columns: <em>LCSC Part Number</em> and <em>Quantity</em>. Customer NO. holds the board references.</li>
<li>Check the quantities: LCSC may raise a line to its minimum order or to a price break that costs less.</li>
<li>Add to cart and check out.</li>
</ol>
<div class="note"><strong>Past orders count as stock.</strong> "Bought" is the total of your {len(orders)} LCSC order exports
in <code>00_inventory/csvs</code>; parts you have already used are not known. Count the grey lines in your drawers before
skipping them, especially the PCF8574AM, the 3 mm LEDs and the USB-C charge socket.</div>

<h2>Parts</h2>
<p>White lines are in the cart; grey lines are covered by earlier orders. "Per robot" for the pin header is the pin
count: each 40-pin strip is cut to length.</p>
<table><thead><tr><th>Refs</th><th>Part</th><th>LCSC</th><th class="n">Per robot</th><th class="n">Need ({N})</th>
<th class="n">Bought</th><th class="n">Buy</th><th class="n">LCSC stock</th><th class="n">Unit</th><th class="n">Cost</th></tr></thead>
<tbody>{body}</tbody>
<tfoot><tr><td colspan="9">Cart total ({nbuy} lines)</td><td class="n">{money(tot)}</td></tr></tfoot></table>

<h2>Not in this cart</h2>
<ul>{else_rows}
<li><strong>Modules and mechanics</strong> (AliExpress, already in your order history): ESP32-CAM with OV2640, 2 × 0.96" I²C
OLED (check the GND-VCC-SCL-SDA order), GY-521 MPU-6050, VL53L0X, 4 × N20 motors with brackets, 4 × 43 mm wheels,
2 × SG90, ball caster with M3 standoffs, 18650 cell.</li>
<li><strong>Bare PCBs</strong> from JLCPCB: main board and the VL53L0X riser.</li>
<li><strong>Alternatives left out:</strong> flat OLED sockets J13/J14, LiPo connector J1, screw terminal J3, push-button
SW2, 10000 µF C15/C16. For the HC-SR04P instead of the VL53L0X: its riser needs a 1x4 right-angle socket (C54876733) and
4 right-angle pins (C2334). For the ESP32-C3 SuperMini adapter: 2 × C492407 and 2 × C27438.</li>
</ul>
<p><strong>Low LCSC stock:</strong></p><ul>{low_rows}</ul>
</body></html>'''
    open(OUT + '.html', 'w', encoding='utf-8').write(page)
    print('wrote', OUT + '.csv / _full.csv / .html')
    print('lines', len(rows), 'to buy', nbuy, 'cart', money(tot), 'full', money(ftot), 'orders', len(orders))


def natkey(s):
    return [int(t) if t.isdigit() else t for t in re.split(r'(\d+)', s)]


if __name__ == '__main__':
    main()
