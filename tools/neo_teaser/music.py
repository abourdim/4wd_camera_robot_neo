"""Original electronic track for the NEO teaser: 120 BPM, A minor, cuts on the beat.  python3 music.py <out.wav>
The track in media/teaser_neo_music.wav was made with it."""
import numpy as np
from scipy.signal import butter, sosfilt
from scipy.io import wavfile

SR = 44100
DUR = 43.5
N = int(SR * DUR)
BEAT = 0.5          # 120 BPM
BAR = 2.0
CUTS = [4.0, 8.5, 13.0, 18.0, 22.5, 27.5, 34.0, 38.5]
END = 38.5          # end card: drums stop
rng = np.random.default_rng(7)

L = np.zeros(N); R = np.zeros(N)

def add(sig, t, gain=1.0, pan=0.0):
    i = int(t * SR)
    if i >= N: return
    s = sig[:N - i] * gain
    L[i:i + len(s)] += s * np.sqrt(0.5 * (1 - pan)) * 1.414
    R[i:i + len(s)] += s * np.sqrt(0.5 * (1 + pan)) * 1.414

def env(n, a=0.005, d=0.2, s=0.0, r=0.05, hold=None):
    t = np.arange(n) / SR
    e = np.minimum(1, t / a) if a > 0 else np.ones(n)
    e = e * (s + (1 - s) * np.exp(-t / d))
    if hold is not None:
        rel = np.clip((t - hold) / r, 0, 1); e *= 1 - rel
    return e

def lp(x, fc, order=2):
    return sosfilt(butter(order, fc, 'low', fs=SR, output='sos'), x)

def hp(x, fc, order=2):
    return sosfilt(butter(order, fc, 'high', fs=SR, output='sos'), x)

def saw(f, n, det=0.0):
    t = np.arange(n) / SR
    return 2 * ((t * f * (1 + det)) % 1) - 1

def note(m): return 440.0 * 2 ** ((m - 69) / 12)

# ---------- drums ----------
def kick():
    n = int(0.35 * SR); t = np.arange(n) / SR
    f = 45 + 110 * np.exp(-t / 0.03)
    ph = 2 * np.pi * np.cumsum(f) / SR
    return np.sin(ph) * np.exp(-t / 0.12) + 0.08 * lp(rng.standard_normal(n), 4000) * np.exp(-t / 0.004)

def hat(open_=False):
    n = int((0.18 if open_ else 0.05) * SR)
    return hp(rng.standard_normal(n), 7000) * env(n, 0.001, 0.06 if open_ else 0.015)

def clap():
    n = int(0.25 * SR); x = hp(lp(rng.standard_normal(n), 3000), 900)
    e = np.zeros(n)
    for o in (0, 0.01, 0.02):
        i = int(o * SR); e[i:] += np.exp(-np.arange(n - i) / SR / 0.06)
    return x * e * 0.6

K, HC, HO, CL = kick(), hat(), hat(True), clap()
kicks = []
t = 4.0
while t < END - 1e-6:
    add(K, t, 0.7); kicks.append(t)
    beat_in_bar = round(((t - 4.0) % BAR) / BEAT)
    if t >= 8.5 and beat_in_bar in (1, 3): add(CL, t, 0.55, 0.1)
    add(HC, t + 0.25, 0.25, 0.3)
    if t >= 13.0: add(HC, t + 0.125, 0.12, -0.3); add(HC, t + 0.375, 0.12, -0.3)
    t += BEAT
# fill before the end card
for k in range(4): add(CL, 37.5 + k * 0.125, 0.25 + 0.1 * k)

# sidechain envelope from the kicks
duck = np.ones(N)
for kt in kicks:
    i = int(kt * SR); n = min(int(0.4 * SR), N - i)
    duck[i:i + n] = np.minimum(duck[i:i + n], 1 - 0.6 * np.exp(-np.arange(n) / SR / 0.12))

# ---------- harmony: Am - F - C - G, one bar each ----------
CHORDS = [(57, [57, 60, 64]), (53, [53, 57, 60]), (48, [55, 60, 64]), (55, [55, 59, 62])]
def chord_at(t): return CHORDS[int(t // BAR) % 4]

# pad (whole track)
pad = np.zeros(N)
for b in range(int(np.ceil(DUR / BAR))):
    t0 = b * BAR; root, ch = CHORDS[b % 4]
    n = int(BAR * SR) + int(0.3 * SR)
    s = np.zeros(n)
    for m in ch + [ch[0] + 12]:
        for det in (-0.004, 0.0, 0.005):
            s += saw(note(m), n, det)
    s = lp(s, 1400 if t0 < 4 else 2200) * env(n, 0.25, 10, 1.0, 0.3, hold=BAR)
    i = int(t0 * SR); m_ = min(n, N - i); pad[i:i + m_] += s[:m_]
pad = pad * 0.035
fade_in = np.clip(np.arange(N) / SR / 3.5, 0, 1)
pad *= fade_in * np.where(np.arange(N) / SR < 4.0, 1.0, duck)
L += pad; R += np.roll(pad, int(0.012 * SR))

# bass: 8th notes from 4 s to the end card
bass = np.zeros(N); t = 4.0
while t < END - 1e-6:
    root, _ = chord_at(t)
    n = int(0.24 * SR); m = root - 12 + (12 if round((t - 4) / 0.25) % 4 == 3 else 0)
    s = lp(saw(note(m), n) + 0.5 * np.sign(np.sin(2 * np.pi * note(m) * np.arange(n) / SR)), 700) * env(n, 0.004, 0.12, 0.3, 0.03, hold=0.2)
    i = int(t * SR); m_ = min(n, N - i); bass[i:i + m_] += s[:m_]
    t += 0.25
bass *= 0.22 * np.where(np.arange(N) / SR < END, duck, 1)
L += bass; R += bass

# arp pluck: 16ths, scenes NeoPixels to "fait pour évoluer"
def pluck(f, n):
    t = np.arange(n) / SR
    s = np.sign(np.sin(2 * np.pi * f * t)) * 0.6 + saw(f, n, 0.003) * 0.4
    return lp(s, 3500) * env(n, 0.002, 0.07)
t = 13.0; k = 0
while t < 38.5 - 1e-6:
    _, ch = chord_at(t)
    seq = [ch[0], ch[1], ch[2], ch[0] + 12, ch[2], ch[1], ch[2] + 12, ch[1]]
    m = seq[k % 8] + 12
    add(pluck(note(m), int(0.11 * SR)), t, 0.09 if t < 27.5 else 0.11, 0.35 if k % 2 else -0.35)
    t += 0.125; k += 1

# ---------- effects on the cuts ----------
def whoosh(dur=0.5):
    n = int(dur * SR); t = np.arange(n) / SR
    x = rng.standard_normal(n); out = np.zeros(n); seg = 512
    for j in range(0, n, seg):
        fc = 400 + 5000 * (j / n) ** 2
        out[j:j + seg] = lp(x[j:j + seg], fc, 1)
    return out * np.sin(np.pi * t / dur) ** 2
WH = whoosh()
for c in CUTS: add(WH, c - 0.45, 0.22, 0.0)

def blip(f, d=0.09):
    n = int(d * SR); t = np.arange(n) / SR
    return np.sin(2 * np.pi * f * t + 3 * np.sin(2 * np.pi * f * 2 * t) * np.exp(-t / 0.02)) * env(n, 0.002, 0.04)
# labels on the parts scene appear at 27.5 + 0.4 + k * 0.3
scale = [69, 72, 76, 79, 81, 84, 81, 79, 76, 72, 74, 76]
for k in range(12): add(blip(note(scale[k] + 12)), 27.5 + 0.4 + k * 0.3, 0.12, (-1) ** k * 0.4)
# NEO badge pop, title hits
add(blip(note(81), 0.18), 1.0, 0.2); add(blip(note(88), 0.18), 1.12, 0.15)
# laser: rising tone while the wall comes close, beep on "Obstacle !"
n = int(2.6 * SR); tt = np.arange(n) / SR; f = 500 + 900 * (tt / 2.6) ** 2
add(np.sin(2 * np.pi * np.cumsum(f) / SR) * 0.5 * np.minimum(1, tt / 0.3), 18.6, 0.05)
for k in range(3): add(blip(note(93), 0.08), 21.3 + k * 0.15, 0.12)
# IMU turn: soft sweep
n = int(0.8 * SR); tt = np.arange(n) / SR
add(np.sin(2 * np.pi * np.cumsum(300 + 400 * tt / 0.8) / SR) * np.sin(np.pi * tt / 0.8), 24.5, 0.06)

# ---------- end card: big chord, long tail ----------
n = int(5.0 * SR); s = np.zeros(n)
for m in (45, 57, 60, 64, 69, 72):
    for det in (-0.004, 0.0, 0.004): s += saw(note(m), n, det)
s = lp(s, 2500) * env(n, 0.01, 1.6, 0.25, 1.0, hold=3.8) * 0.05
add(s, 38.5); add(K, 38.5, 1.0); add(hat(True), 38.5, 0.3)

# ---------- master ----------
mix = np.stack([L, R], 1)
t = np.arange(N) / SR
mix *= np.clip((DUR - t) / 1.2, 0, 1)[:, None]          # fade out the last 1.2 s
mix = np.tanh(mix * 1.4) / np.tanh(1.4)                  # gentle saturation
mix *= 0.89 / np.abs(mix).max()
import sys
wavfile.write(sys.argv[1] if len(sys.argv) > 1 else 'music.wav', SR, (mix * 32767).astype(np.int16))
print('ok', DUR, 's')
