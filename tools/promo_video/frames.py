"""20 s 9:16 promo video of the NEO board being assembled, mission by mission (French, English, Arabic).

python3 frames.py <lang> <layers_dir>              raw 1080x1920 RGB frames at 30 fps on stdout, for ffmpeg
python3 frames.py <lang> <layers_dir> 2.5 7 ...    stills, saved as still_<lang>_<t>.png in layers_dir
"""
import json, math, os, subprocess, sys
from PIL import Image, ImageDraw, ImageFont

LANG, L = sys.argv[1], sys.argv[2].rstrip('/') + '/'
RTL = LANG == 'ar'
W, H, FPS, DUR = 1080, 1920, 30, 20.0
BG, INK, YEL, RED = (236, 236, 236), (34, 34, 34), (255, 212, 0), (168, 23, 31)
CUTS = [0.0, 4.2, 8.2, 12.2, 16.2]
SHOWN = [2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 14]         # missions with top-side parts
TITLES = json.load(open(L + 'titles.json'))[LANG]
T = {
 'fr': dict(title='Construis le cerveau de NEO', sub='guide de soudure · dès 14 ans',
            hook=('Tu veux souder le cerveau', "d'un *vrai *robot ?"), mission='Mission {}/16',
            anim=('Des schémas *animés', 'pour chaque geste'), badges=('16 missions', '14 schémas animés'),
            free=('Le guide est', '*gratuit !'), info='16 missions · dès 14 ans', scan='Scanne le *QR *code'),
 'en': dict(title='Build NEO’s brain', sub='soldering guide · ages 14 and up',
            hook=('Want to solder the brain', 'of a *real *robot?'), mission='Mission {}/16',
            anim=('*Animated diagrams', 'for every move'), badges=('16 missions', '14 animated diagrams'),
            free=('The guide is', '*free!'), info='16 missions · ages 14+', scan='Scan the *QR *code'),
 'ar': dict(title='ابنِ دماغ NEO', sub='دليل اللحام · من 14 سنة',
            hook=('هل تريد أن تلحم دماغ', '*روبوت *حقيقي؟'), mission='المهمة {} من 16',
            anim=('مخططات *متحركة', 'توضّح كل خطوة'), badges=('16 مهمة', '14 مخططًا متحركًا'),
            free=('الدليل', '*مجاني!'), info='16 مهمة · من 14 سنة', scan='امسح رمز *QR'),
}[LANG]
UB, NA = '/usr/share/fonts/truetype/ubuntu/Ubuntu[wdth,wght].ttf', '/usr/share/fonts/truetype/noto/NotoSansArabic-{}.ttf'
_cache = {}


def font(size, bold=True, arabic=False):
    key = (size, bold, arabic)
    if key not in _cache:
        if arabic:
            f = ImageFont.truetype(NA.format('Bold' if bold else 'Regular'), size)
        else:
            f = ImageFont.truetype(UB, size)
            f.set_variation_by_name('Bold' if bold else 'Medium')
        _cache[key] = f
    return _cache[key]


def is_ar(w):
    return any('\u0600' <= c <= '\u06ff' for c in w)


def line(d, x, y, text, size, bold=True, fill=INK, align='center', rtl=RTL):
    """One line, word by word (so Latin words keep their own font in Arabic); y is the baseline. *word = highlighted."""
    words = []
    for w in text.split(' '):
        hl, w = w.startswith('*'), w.lstrip('*')
        f = font(size, bold, is_ar(w))
        words.append((w, hl, f, d.textlength(w, font=f)))
    sp = size * 0.27
    total = sum(w[3] for w in words) + sp * (len(words) - 1)
    x0 = {'center': x - total / 2, 'left': x, 'right': x - total}[align]
    pos, cur = [], x0 + total if rtl else x0
    for w, hl, f, ww in words:
        if rtl:
            cur -= ww
        pos.append(cur)
        cur += -sp if rtl else ww + sp
    hls = [(p, ww) for p, (w, hl, f, ww) in zip(pos, words) if hl]
    if hls:                                             # highlighted words are next to each other
        a, b = min(p for p, _ in hls), max(p + ww for p, ww in hls)
        up, dn = (1.05, .48) if RTL else (.86, .28)
        d.rounded_rectangle((a - 12, y - up * size, b + 12, y + dn * size), 12, fill=YEL)
    for p, (w, hl, f, ww) in zip(pos, words):
        d.text((p, y), w, font=f, fill=fill, anchor='ls')
    return total


BW = 900
names = ['base'] + [f'm{k}' for k in range(16)] + [f'h{k}' for k in range(16)]
src = {n: Image.open(f'{L}{n}.png').convert('RGBA') for n in names}
for im in src.values():                                  # parts that stick out past the board leave slivers at the edges
    im.paste((0, 0, 0, 0), (0, 0, 30, im.height))
    im.paste((0, 0, 0, 0), (im.width - 30, 0, im.width, im.height))
BH = round(src['base'].height * BW / src['base'].width)
sm = {n: im.resize((BW, BH), Image.LANCZOS) for n, im in src.items()}
full = src['base'].copy()
for k in range(16):
    full.alpha_composite(src[f'm{k}'])
full = full.resize((BW, BH), Image.LANCZOS)
state, acc = {}, sm['base'].copy()                       # board before mission k
for k in range(16):
    state[k] = acc.copy()
    acc.alpha_composite(sm[f'm{k}'])
logo = Image.open(L + 'logo.png').convert('RGBA')
logo = logo.resize((round(logo.width * 96 / logo.height), 96), Image.LANCZOS)
GUIDE = f'https://abourdim.github.io/4wd_camera_robot_neo/assembly/enfants.html?lang={LANG}'
_m = json.loads(subprocess.check_output(['node', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'qr.js'), GUIDE]))
_n, _px = len(_m), 12                                    # modules a side, pixels per module
QR = Image.new('RGB', (_n * _px, _n * _px), 'white')
for _r in range(_n):
    for _c in range(_n):
        if _m[_r][_c]:
            QR.paste((0, 0, 0), (_c * _px, _r * _px, (_c + 1) * _px, (_r + 1) * _px))
BY = 250
CAP = BY + BH + 60


def ease(x):
    return 1 - (1 - min(max(x, 0.0), 1.0)) ** 3


def pop(x):                                              # 0 to 1 with a small overshoot
    x = min(max(x, 0.0), 1.0)
    return 1 + 2.7 * (x - 1) ** 3 + 1.7 * (x - 1) ** 2


def fade(im, a):
    im = im.copy()
    im.putalpha(im.getchannel('A').point(lambda v: int(v * a)))
    return im


def board(im, b, scale=1.0, cy=None):
    if scale != 1.0:
        b = b.resize((round(BW * scale), round(BH * scale)), Image.BILINEAR)
    cy = BY + BH // 2 if cy is None else cy
    im.alpha_composite(b, (round(W / 2 - b.width / 2), max(0, round(cy - b.height / 2))))


def badge(d, x, y, text, s, rtl=RTL):
    if s <= 0.05:
        return
    size = round(40 * s)
    tw = line(ImageDraw.Draw(Image.new('L', (1, 1))), 0, 0, text, size, fill=0, rtl=rtl)
    d.rounded_rectangle((x - tw / 2 - 26 * s, y - 36 * s, x + tw / 2 + 26 * s, y + 36 * s), round(20 * s), fill=YEL, outline=INK, width=4)
    line(d, x, y + 14 * s, text, size, rtl=rtl)


def render(t):
    im = Image.new('RGBA', (W, H), BG + (255,))
    d = ImageDraw.Draw(im)
    im.alpha_composite(logo, (W - 48 - logo.width if RTL else 48, 52))
    hx, al = (W - 48 - logo.width - 24, 'right') if RTL else (48 + logo.width + 24, 'left')
    line(d, hx, 110, T['title'], 56, align=al)
    line(d, hx, 160, T['sub'], 34, bold=False, fill=(90, 90, 90), align=al)
    d.line((48, 200, W - 48, 200), fill=(200, 200, 200), width=3)
    line(d, W / 2, H - 50, 'powered by workshop-diy.org', 34, bold=False, fill=(70, 70, 70), rtl=False)
    if t < CUTS[1]:                                      # 1: the bare board and the question (from the first frame: it is the cover)
        board(im, sm['base'], 1.0 + 0.03 * t / CUTS[1])
        line(d, W / 2, CAP + 62, T['hook'][0], 66)
        line(d, W / 2, CAP + 150, T['hook'][1], 66)
    elif t < CUTS[3]:                                    # 2-3: missions drop their parts in
        slot = (CUTS[3] - CUTS[1]) / len(SHOWN)
        i = min(int((t - CUTS[1]) / slot), len(SHOWN) - 1)
        k, lt = SHOWN[i], t - CUTS[1] - i * slot
        e = ease(lt / 0.32)
        b, up = state[k].copy(), round(70 * (1 - e))
        b.alpha_composite(fade(sm[f'm{k}'], min(1, e * 1.4)).crop((0, up, BW, BH)), (0, 0))
        b.alpha_composite(fade(sm[f'h{k}'], max(0.0, 1 - lt / slot) * (0.6 + 0.4 * math.sin(lt * 18))))
        board(im, b)
        bw, gap = 52, 8
        x0 = (W - (16 * bw + 15 * gap)) / 2
        for j in range(16):
            x = x0 + ((15 - j) if RTL else j) * (bw + gap)
            on = j < k or (j == k and e > .5)
            d.rounded_rectangle((x, CAP - 6, x + bw, CAP + 12), 6, fill=YEL if on else (205, 205, 205))
        line(d, W / 2, CAP + 82, T['mission'].format(k + 1), 46, fill=RED)
        line(d, W / 2, CAP + 168, TITLES[k], 62)
    elif t < CUTS[4]:                                    # 4: finished board and badges
        lt = t - CUTS[3]
        board(im, full, 1.0 + 0.06 * ease(lt / 4.0))
        badge(d, 300, BY + 120, T['badges'][0], pop((lt - 0.2) / 0.45))
        badge(d, W - 310, BY + 330, T['badges'][1], pop((lt - 0.7) / 0.45))
        badge(d, 300, BY + BH - 150, 'FR · EN · AR', pop((lt - 1.2) / 0.45), rtl=False)
        line(d, W / 2, CAP + 62, T['anim'][0], 66)
        line(d, W / 2, CAP + 150, T['anim'][1], 66)
    else:                                                # 5: call to action
        lt = t - CUTS[4]
        e = ease(lt / 0.7)
        s = 1.06 - 0.50 * e
        board(im, full, s, cy=round(BY + BH / 2 + 690 * e))   # below the card: Reels cover the bottom quarter with the caption
        cy = 230
        d.rounded_rectangle((90, cy, W - 90, cy + 920), 36, fill=(255, 255, 255), outline=INK, width=5)
        line(d, W / 2, cy + 90, T['free'][0], 58)
        line(d, W / 2, cy + 196, T['free'][1], 84)
        im.paste(QR, (round(W / 2 - QR.width / 2), cy + 280))
        line(d, W / 2, cy + 812, T['scan'], 54)
        line(d, W / 2, cy + 880, T['info'], 40, fill=(70, 70, 70))
    return im.convert('RGB')


if len(sys.argv) > 3:
    for s in sys.argv[3:]:
        render(float(s)).save(f'{L}still_{LANG}_{s}.png')
else:
    for i in range(int(DUR * FPS)):
        sys.stdout.buffer.write(render(i / FPS).tobytes())
