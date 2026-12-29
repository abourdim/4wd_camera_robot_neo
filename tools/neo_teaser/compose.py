"""NEO teaser, 43.5 s, 9 scenes: frames for one language and one format.

python3 compose.py <fr|en|ar> <4x5|9x16> <work_dir> [scene numbers...]
<work_dir> must hold logo.png, spin/*.png and r/{top,front2,hero}.png (made by render.sh), and, for Arabic,
NotoSansArabicLatin-{Bold,Regular}.ttf (made by make.sh). Frames go to <work_dir>/frames_<lang>_<format>/.
Rebuilt on 29 December 2026 from the session that made media/teaser_neo_fr_4x5.mp4 on 11 December 2026.
"""
import math, os, sys, colorsys
import numpy as np
import json, subprocess
from PIL import Image, ImageDraw, ImageFont, ImageFilter
from texts import TEXTS

LANG, FMT, D = sys.argv[1], sys.argv[2], os.path.abspath(sys.argv[3])
TX = TEXTS[LANG]
W, H, FPS = 1080, 1350, 24          # every scene is drawn at 4:5; 9:16 centres it on a taller canvas
HO = 1920 if FMT == '9x16' else H
OUT = os.path.join(D, 'frames_%s_%s' % (LANG, FMT)); os.makedirs(OUT, exist_ok=True)
if LANG == 'ar':  # Noto Sans Arabic merged with Noto Sans, so Latin names (VL53L0X, USB-C) render in the same line
    BOLD, REG = os.path.join(D, 'NotoSansArabicLatin-Bold.ttf'), os.path.join(D, 'NotoSansArabicLatin-Regular.ttf')
    _text, _len, _ml = ImageDraw.ImageDraw.text, ImageDraw.ImageDraw.textlength, ImageDraw.ImageDraw.multiline_text
    import re
    _ar = re.compile('[\u0600-\u06FF]')   # right to left only for text with Arabic letters ("120 mm" stays as it is)
    def _t(self, xy, text, *a, **k):
        if not _ar.search(text): return _text(self, xy, text, *a, **k)
        if '\n' in text: return _ml(self, xy, text, *a, **dict(k, direction='rtl', align='right'))
        return _text(self, xy, text, *a, **dict(k, direction='rtl'))
    ImageDraw.ImageDraw.text = _t
    ImageDraw.ImageDraw.textlength = lambda self, text, *a, **k: _len(self, text, *a, **(dict(k, direction='rtl') if _ar.search(text) else k))
else:
    BOLD = '/usr/share/fonts/truetype/noto/NotoSans-Bold.ttf'
    REG = '/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf'
ORANGE = (231, 115, 41); INK = (25, 25, 25); GREY = (110, 106, 100)
URL = 'github.com/abourdim/4wd_camera_robot_neo'

def font(p, s): return ImageFont.truetype(p, s)

grad = np.zeros((H, W, 3), np.float32)
top, bot = np.array([235, 235, 235], np.float32), np.array([235, 235, 235], np.float32)
for y in range(H): grad[y] = top + (bot - top) * (y / (H - 1))
BG = Image.fromarray(grad.astype(np.uint8))
LOGO = Image.open(os.path.join(D, 'logo.png'))

def ease(t): t = min(max(t, 0), 1); return t * t * (3 - 2 * t)

def text_c(d, y, s, f, fill, alpha=1.0):
    w = d.textlength(s, font=f)
    c = tuple(int(BG.getpixel((540, max(0, min(H - 1, y))))[i] * (1 - alpha) + fill[i] * alpha) for i in range(3))
    d.text(((W - w) / 2, y), s, font=f, fill=c)

def base(): 
    im = BG.copy()
    lg = LOGO.resize((150, int(150 * LOGO.height / LOGO.width)), Image.LANCZOS)
    im.paste((40, 40, 40), (W - 150 - 40, 30), lg)
    return im

def paste_render(im, r, cx, cy, scale=1.0, alpha=1.0):
    if scale != 1.0: r = r.resize((int(r.width * scale), int(r.height * scale)), Image.LANCZOS)
    if alpha < 1: 
        a = r.getchannel('A').point(lambda v: int(v * alpha)); r = r.copy(); r.putalpha(a)
    im.paste(r, (int(cx - r.width / 2), int(cy - r.height / 2)), r)

def titles(im, t, title, sub, y=95, badge=None):
    d = ImageDraw.Draw(im); a = ease(t / 0.35)
    f1 = font(BOLD, 66); text_c(d, y, title, f1, INK, a)
    if sub: text_c(d, y + 92, sub, font(REG, 36), GREY, a)
    if badge:
        fb = font(BOLD, 54); tw = d.textlength(badge, font=fb)
        bw, bh = tw + 60, 84; x0 = (W - bw) / 2; y0 = y + 160
        s = ease((t - 0.25) / 0.3)
        if s > 0:
            col = tuple(int(BG.getpixel((540, int(y0)))[i] * (1 - s) + ORANGE[i] * s) for i in range(3))
            d.rounded_rectangle((x0, y0, x0 + bw, y0 + bh), radius=42, fill=col)
            d.text((x0 + 30, y0 + 4), badge, font=fb, fill=(255, 255, 255) if s > 0.5 else col)

# ---------- scene 1: turntable ----------
SPIN = sorted(f for f in os.listdir(os.path.join(D, 'spin')) if f.endswith('.png'))
def s1(i, n):
    t = i / FPS; im = base()
    r = Image.open(os.path.join(D, 'spin', SPIN[min(i, len(SPIN) - 1)])).convert('RGBA')
    paste_render(im, r, W / 2, 820, 1.0, ease(t / 0.4))
    titles(im, t, *TX['s1'], badge='NEO')
    return im

# ---------- scene 2: NeoPixel rings ----------
TOP = Image.open(os.path.join(D, 'r', 'top.png')).convert('RGBA')
RINGS = [(278, 286), (776, 286), (278, 798), (776, 798)]
OFF = [(0, -46), (46, 0), (0, 46), (-46, 0)]  # ring LEDs, clockwise from front
yy, xx = np.mgrid[-70:71, -70:71]
K = np.exp(-(xx ** 2 + yy ** 2) / (2 * 30.0 ** 2)).astype(np.float32)
K2 = np.exp(-(xx ** 2 + yy ** 2) / (2 * 7.0 ** 2)).astype(np.float32)
def s2(i, n):
    t = i / FPS
    r = TOP.copy(); arr = np.asarray(r).astype(np.float32)
    glow = np.zeros(arr.shape[:2] + (3,), np.float32)
    on = ease((t - 0.4) / 0.5)
    for k, (cx, cy) in enumerate(RINGS):
        pts = [(cx + dx, cy + dy, j) for j, (dx, dy) in enumerate(OFF)] + [(cx, cy, 4)]
        for x, y, j in pts:
            if j < 4: h = (t * 0.45 + j / 4 + k * 0.125) % 1.0; br = 0.55 + 0.45 * math.sin(t * 6 - j * 1.57) ** 2
            else: h = (t * 0.45 + k * 0.25) % 1.0; br = 1.0
            c = np.array(colorsys.hsv_to_rgb(h, 0.85, 1.0), np.float32) * 255 * on * br
            y0, x0 = y - 70, x - 70
            glow[y0:y0 + 141, x0:x0 + 141] += K[..., None] * c * 1.5 + K2[..., None] * 255 * on * br * 0.8
    a = arr[..., 3:4] / 255.0
    rgb = arr[..., :3] * a + np.asarray(BG.crop((0, 0, arr.shape[1], arr.shape[0]))).astype(np.float32)[..., :3] * (1 - a)
    out = 255 - (255 - rgb) * (255 - np.clip(glow, 0, 255)) / 255
    im = base(); s = 1.0
    tile = Image.fromarray(out.astype(np.uint8))
    m = Image.fromarray(np.clip(a[..., 0] * 255 + np.clip(glow.max(2), 0, 255), 0, 255).astype(np.uint8))
    tile.putalpha(m)
    paste_render(im, tile, W / 2, 800, 0.86, ease(t / 0.3))
    titles(im, t, *TX['rings'])
    return im

# ---------- scene 3: OLED eyes ----------
FRONT = Image.open(os.path.join(D, 'r', 'front2.png')).convert('RGBA')
SCREENS = [(268, 393, 523, 577), (540, 393, 795, 577)]
def s3(i, n):
    t = i / FPS; r = FRONT.copy(); d = ImageDraw.Draw(r)
    look = 0
    if 1.2 < t < 2.0: look = -ease((t - 1.2) / 0.25) * 34
    elif 2.0 <= t < 2.9: look = -34 + ease((t - 2.0) / 0.35) * 68
    elif t >= 2.9: look = 34 - ease((t - 2.9) / 0.3) * 34
    blink = 1.0
    for bt in (0.8, 3.6):
        if bt <= t < bt + 0.25: blink = abs((t - bt) / 0.125 - 1) ** 1.5
    for (x0, y0, x1, y1) in SCREENS:
        cx, cy = (x0 + x1) / 2 + look, (y0 + y1) / 2
        ew, eh = 92, max(8, 118 * blink)
        d.rounded_rectangle((cx - ew / 2, cy - eh / 2, cx + ew / 2, cy + eh / 2), radius=min(26, eh / 2), fill=(120, 225, 255))
    im = base(); paste_render(im, r, W / 2, 800, 0.92, ease(t / 0.3))
    titles(im, t, *TX['eyes'])
    return im

# ---------- scene 4: features ----------
HERO = Image.open(os.path.join(D, 'r', 'hero.png')).convert('RGBA')
CHIPS = [['ESP32-CAM', 'Wi-Fi', '4 moteurs'], ['IMU 6 axes', 'Laser VL53L0X'], ['USB-C', 'Open source']]
def s4(i, n):
    t = i / FPS; im = base()
    paste_render(im, HERO, W / 2, 610, 1.0 + 0.05 * t / (n / FPS), ease(t / 0.3))
    titles(im, t, 'Une seule carte', 'Tout est intégré')
    d = ImageDraw.Draw(im); f = font(BOLD, 40); k = 0
    for row, chips in enumerate(CHIPS):
        ws = [d.textlength(c, font=f) + 56 for c in chips]; total = sum(ws) + 22 * (len(ws) - 1)
        x = (W - total) / 2; y = 1010 + row * 92
        for c, w in zip(chips, ws):
            s = ease((t - 0.3 - k * 0.12) / 0.25); k += 1
            if s > 0:
                yo = (1 - s) * 30
                d.rounded_rectangle((x, y + yo, x + w, y + 70 + yo), radius=35, fill=ORANGE)
                d.text((x + 28, y + 6 + yo), c, font=f, fill=(255, 255, 255))
            x += w + 22
    return im

# ---------- scene 5: end card ----------
# QR code from the generator bundled with npm (../promo_video/qr.js), 2 modules of white border
_m = json.loads(subprocess.check_output(['node', os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'promo_video', 'qr.js'), 'https://' + URL]))
_n = len(_m) + 4; _q = Image.new('L', (_n, _n), 255)
for _r, _row in enumerate(_m):
    for _c, _v in enumerate(_row):
        if _v: _q.putpixel((_c + 2, _r + 2), 0)
QR = _q.convert('RGB').resize((400, 400), Image.NEAREST)
def s5(i, n):
    t = i / FPS; im = BG.copy(); a = ease(t / 0.4)
    lg = LOGO.resize((600, int(600 * LOGO.height / LOGO.width)), Image.LANCZOS)
    la = lg.getchannel('A').point(lambda v: int(v * a))
    im.paste((25, 25, 25), ((W - 600) // 2, 90), la)
    qa = ease((t - 0.3) / 0.4)
    if qa > 0:
        qi = Image.blend(BG.crop((340, 520, 740, 920)), QR, qa); im.paste(qi, (340, 520))
    d = ImageDraw.Draw(im)
    text_c(d, 975, TX['github'], font(BOLD, 52), INK, ease((t - 0.5) / 0.4))
    text_c(d, 1050, URL, font(REG, 34), GREY, ease((t - 0.6) / 0.4))
    text_c(d, 1160, TX['endname'], font(BOLD, 40), ORANGE, ease((t - 0.8) / 0.4))
    return im

# ======================= extra scenes =======================
RED = (220, 50, 40); GREEN = (40, 160, 70)
def px(x, y):  # board mm -> pixel in top.png
    return 278 + (x - 89.67) * 5.927, 286 + (y - 44.52) * 5.957

def on_bg(rgba):
    out = Image.new('RGB', rgba.size, (235, 235, 235)); out.paste(rgba, (0, 0), rgba); return out

# ---------- camera + phone ----------
def phone_view(t, w, h):
    v = Image.new('RGB', (w, h), (0, 0, 0)); d = ImageDraw.Draw(v)
    hz = int(h * 0.42)
    for y in range(h):  # wall then floor
        if y < hz: c = (200 - y // 6, 190 - y // 6, 175 - y // 6)
        else: k = (y - hz) / (h - hz); c = (int(150 + 60 * k), int(120 + 50 * k), int(90 + 40 * k))
        d.line((0, y, w, y), fill=c)
    cx = w / 2; sp = (t * 1.6) % 1.0
    for j in range(12):  # floor boards rushing toward the viewer
        z = (j + sp) / 12; y = hz + (h - hz) * z ** 2
        d.line((0, y, w, y), fill=(120, 95, 70), width=2)
    for k in range(-6, 7):
        d.line((cx + k * 18, hz, cx + k * w / 3.2, h), fill=(130, 100, 75), width=2)
    bx = cx + 70 * math.sin(t * 0.8); bs = 60 + 25 * t  # a box getting closer
    d.rectangle((bx - bs / 2, hz + 30 - bs * 0.2, bx + bs / 2, hz + 30 + bs * 0.8), fill=(70, 120, 200), outline=(40, 70, 140), width=3)
    d.ellipse((cx - 120 - 22, hz + 70, cx - 120 + 22, hz + 114), fill=(230, 80, 60))
    f = font(BOLD, 22)
    if int(t * 2) % 2 == 0: d.ellipse((14, 16, 30, 32), fill=(255, 40, 40))
    d.text((38, 10), 'LIVE', font=f, fill=(255, 255, 255))
    d.text((w - 110, 10), '25 fps', font=font(REG, 20), fill=(255, 255, 255))
    return v

def s_cam(i, n):
    t = i / FPS; im = base(); a = ease(t / 0.3)
    paste_render(im, HERO, 300, 760, 0.52, a)
    # phone
    PX, PY, PW, PH = 600, 380, 400, 800
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((PX, PY, PX + PW, PY + PH), radius=54, fill=(30, 30, 34))
    sx, sy, sw, sh = PX + 22, PY + 70, PW - 44, PH - 140
    d.rounded_rectangle((sx, sy, sx + sw, sy + sh), radius=18, fill=(245, 245, 248))
    vw, vh = sw, 330; im.paste(phone_view(t, vw, vh), (sx, sy))
    # joystick
    jx, jy = sx + sw / 2, sy + vh + 170
    d.ellipse((jx - 120, jy - 120, jx + 120, jy + 120), fill=(225, 225, 230), outline=(200, 200, 205), width=4)
    kx, ky = jx + 55 * math.sin(t * 1.3), jy - 60 + 20 * math.cos(t * 2.1)
    d.ellipse((kx - 48, ky - 48, kx + 48, ky + 48), fill=ORANGE)
    # wifi arcs
    for k in range(3):
        ph = (t * 1.5 - k * 0.25) % 1.0
        r = 40 + 30 * k; c = tuple(int(235 + (ORANGE[j] - 235) * (1 - ph)) for j in range(3))
        d.arc((480 - r, 560 - r, 480 + r, 560 + r), -45, 45, fill=c, width=8)
    titles(im, t, *TX['cam'])
    return im

# ---------- laser ----------
TOPRGB = TOP.rotate(-90, expand=True)  # front of the robot now faces right
def s_laser(i, n):
    t = i / FPS; im = base(); a = ease(t / 0.3)
    sc = 0.5; r = TOPRGB.resize((int(TOPRGB.width * sc), int(TOPRGB.height * sc)), Image.LANCZOS)
    ox, oy = 40, 820 - r.height // 2
    if a < 1: al = r.getchannel('A').point(lambda v: int(v * a)); r = r.copy(); r.putalpha(al)
    im.paste(r, (ox, oy), r)
    jx, jy = px(138.75, 34.85)                      # sensor in top.png
    h0 = TOP.height
    sx, sy = ox + (h0 - 1 - jy) * sc + 12, oy + jx * sc  # after clockwise rotation
    dist = 420 - 300 * ease((t - 0.6) / 2.6)       # mm
    wx = sx + dist * 1.15
    d = ImageDraw.Draw(im, 'RGBA')
    d.rectangle((wx, 560, wx + 46, 1080), fill=(120, 116, 110, 255))
    near = dist < 160
    col = (230, 120, 30) if near else RED
    if t > 0.4:
        d.polygon([(sx, sy - 6), (wx, sy - 70), (wx, sy + 70), (sx, sy + 6)], fill=col + (90,))
        d.line((sx, sy, wx, sy), fill=col + (230,), width=4)
    f = font(BOLD, 64)
    txt = '%d mm' % round(dist); tw = d.textlength(txt, font=f)
    d.text((wx + 23 - tw / 2, 470), txt, font=f, fill=col)
    if near:
        fo = font(BOLD, 44); s2_ = TX['obstacle']; d.text((wx + 23 - d.textlength(s2_, font=fo) / 2, 1100), s2_, font=fo, fill=col)
    titles(im, t, *TX['laser'])
    return im

# ---------- IMU ----------
ICON = TOP.resize((150, 150), Image.LANCZOS)
def s_imu(i, n):
    t = i / FPS; im = base(); d = ImageDraw.Draw(im)
    X0, Y0 = 430, 1170
    # without IMU: drifting curve
    pts = [(X0 - 150 - 0.0009 * (y0) ** 2, Y0 - y0) for y0 in range(0, 600, 10)]
    d.line(pts, fill=(200, 80, 70), width=6)
    d.text((X0 - 230, Y0 + 30), TX['no_imu'], font=font(BOLD, 34), fill=(200, 80, 70))
    # with IMU: straight 520 px then exact 90 deg turn then right
    T1, T2 = 2.0, 2.8
    if t < T1: y = 520 * ease(t / T1); x = 0; hd = 0
    elif t < T2: y = 520; x = 0; hd = 90 * ease((t - T1) / (T2 - T1))
    else: y = 520; hd = 90; x = 300 * ease((t - T2) / 1.2)
    path = [(X0 + 150, Y0), (X0 + 150, Y0 - y)] + ([(X0 + 150 + x, Y0 - y)] if x > 0 else [])
    d.line(path, fill=GREEN, width=8)
    d.text((X0 + 60, Y0 + 30), TX['with_imu'], font=font(BOLD, 34), fill=GREEN)
    ic = ICON.rotate(-hd, expand=True, resample=Image.BICUBIC)
    im.paste(ic, (int(X0 + 150 + x - ic.width / 2), int(Y0 - y - ic.height / 2)), ic)
    if t >= T1:
        f = font(BOLD, 58); s_ = '%.1f°' % hd
        d.text((X0 + 260, Y0 - 700), s_.replace('.', TX['dec']), font=f, fill=GREEN)
    if t > 3.6:
        fa = ease((t - 3.6) / 0.4)
        c = tuple(int(235 + (ORANGE[j] - 235) * fa) for j in range(3))
        d.text((X0 + 230, Y0 - 300), TX['lift'], font=font(BOLD, 38), fill=c)
    titles(im, t, *TX['imu'])
    return im

# ---------- everything on the board, with labels ----------
POS_L = [(90.21, 15.3), (93.17, 69.36), (73.79, 87.31), (120.0, 105.04), (106.06, 148.72)]
POS_R = [(146.0, 35.0), (143.2, 52.0), (151.53, 56.47), (166.1, 71.0), (171.62, 80.56), (134.8, 86.48), (130.21, 148.57)]
LEFT = [(lab, x, y) for lab, (x, y) in zip(TX['left'], POS_L)]
RIGHT = [(lab, x, y) for lab, (x, y) in zip(TX['right'], POS_R)]
def s_parts(i, n):
    t = i / FPS; im = base(); sc = 0.70; cy = 800
    paste_render(im, TOP, W / 2, cy, sc, ease(t / 0.3))
    d = ImageDraw.Draw(im, 'RGBA'); f = font(BOLD, 26)
    ox, oy = W / 2 - TOP.width * sc / 2, cy - TOP.height * sc / 2
    order = []
    for side, lst in ((0, LEFT), (1, RIGHT)):
        last = 0
        for lab, x, y in lst:
            X, Y = px(x, y); X, Y = ox + X * sc, oy + Y * sc
            ly = max(Y, last + 54); last = ly
            order.append((side, lab, X, Y, ly))
    order.sort(key=lambda o: o[4])
    for k, (side, lab, X, Y, ly) in enumerate(order):
        a = ease((t - 0.4 - k * 0.3) / 0.25)
        if a <= 0: continue
        tw = d.textlength(lab, font=f); bw = tw + 28
        lx = 16 if side == 0 else W - 16 - bw
        ex = lx + bw if side == 0 else lx
        pulse = 14 + 10 * ((t * 2 - k * 0.3) % 1.0)
        d.ellipse((X - pulse, Y - pulse, X + pulse, Y + pulse), outline=ORANGE + (int(220 * a),), width=4)
        d.ellipse((X - 7, Y - 7, X + 7, Y + 7), fill=ORANGE + (int(255 * a),))
        d.line((X, Y, ex, ly), fill=ORANGE + (int(255 * a),), width=3)
        d.rounded_rectangle((lx, ly - 21, lx + bw, ly + 21), radius=21, fill=(255, 255, 255, int(245 * a)), outline=ORANGE + (int(255 * a),), width=3)
        d.text((lx + 14, ly - 18), lab, font=f, fill=INK + (int(255 * a),))
    titles(im, t, *TX['parts'])
    return im

# ---------- built to grow, hand soldered ----------
GROW = TX['chips']
def s_grow(i, n):
    t = i / FPS; im = base()
    paste_render(im, HERO, W / 2, 600, 0.95 + 0.04 * t / (n / FPS), ease(t / 0.3))
    titles(im, t, *TX['grow'])
    d = ImageDraw.Draw(im); f = font(BOLD, 38); k = 0
    for row, chips in enumerate(GROW):
        ws = [d.textlength(c, font=f) + 56 for c in chips]; total = sum(ws) + 22 * (len(ws) - 1)
        x = (W - total) / 2; y = 930 + row * 86
        for c, w in zip(chips, ws):
            s = ease((t - 0.3 - k * 0.15) / 0.25); k += 1
            if s > 0:
                yo = (1 - s) * 30
                d.rounded_rectangle((x, y + yo, x + w, y + 66 + yo), radius=33, fill=ORANGE)
                d.text((x + 28, y + 5 + yo), c, font=f, fill=(255, 255, 255))
            x += w + 22
    a = ease((t - 1.6) / 0.4)
    if a > 0:
        c = tuple(int(235 + (INK[j] - 235) * a) for j in range(3))
        text_c(d, 1205, TX['solder'], font(BOLD, 44), INK, a)
    return im

SCENES = [(s1, 96), (s_cam, 108), (s3, 108), (s2, 120), (s_laser, 108), (s_imu, 120), (s_parts, 156), (s_grow, 108), (s5, 120)]
if __name__ == '__main__':
    only = sys.argv[4:] and [int(x) for x in sys.argv[4:]]
    k = 0
    for si, (fn, n) in enumerate(SCENES):
        for i in range(n):
            if not only or si + 1 in only:
                im = fn(i, n)
                fade = min(1, i / 5, (n - 1 - i) / 5) if si < len(SCENES) - 1 else min(1, i / 5)
                if fade < 1: im = Image.blend(BG, im.convert('RGB'), max(0, fade))
                im = im.convert('RGB')
                if HO != H:
                    tall = Image.new('RGB', (W, HO), BG.getpixel((540, 0))); tall.paste(im, (0, (HO - H) // 2)); im = tall
                im.save(os.path.join(OUT, '%04d.png' % k))
            k += 1
    print('frames', k, '=', k / FPS, 's')
