"""SYNSONICS plugin UI v4: pads + mixer on top, the sequencer as a full-width strip below."""
import json, math
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont, ImageFilter

rng = np.random.default_rng(4)
V3 = np.asarray(Image.open('../v3/SYNSONICS panel v3.png').convert('RGB'))
ORIG = np.asarray(Image.open('../v2/panel.webp').convert('RGB'))
F_UP = '/usr/share/fonts/truetype/google-fonts/ofl/roboto/Roboto[wdth,wght].ttf'
F_IT = '/usr/share/fonts/truetype/google-fonts/ofl/roboto/Roboto-Italic[wdth,wght].ttf'
TXT = (226, 124, 108)

TOP_Y0, TOP_Y1 = 196, 778
top = np.hstack([V3[TOP_Y0:TOP_Y1, 86:1572], V3[TOP_Y0:TOP_Y1, 2112:2218]])
W = top.shape[1]
BH = 330                                     # sequencer strip height
H = top.shape[0] + BH

def tile(src, w, h, ov=16):
    """Tile a texture block to w x h with cross-faded seams (both directions)."""
    sh, sw = src.shape[:2]
    ov = max(1, min(ov, sh // 3, sw // 3))
    def run(n, size):
        pos = 0; spans = []
        while pos < n:
            spans.append(pos); pos += size - ov
        return spans
    out = np.zeros((h, w, 3)); acc = np.zeros((h, w, 1))
    for y in run(h, sh):
        for x in run(w, sw):
            ph, pw = min(sh, h - y), min(sw, w - x)
            wy = np.minimum(np.minimum(np.arange(ph) + 1, ph - np.arange(ph)) / ov, 1.0)
            wx = np.minimum(np.minimum(np.arange(pw) + 1, pw - np.arange(pw)) / ov, 1.0)
            wgt = (wy[:, None] * wx[None, :])[..., None] + 1e-3
            out[y:y + ph, x:x + pw] += src[:ph, :pw] * wgt; acc[y:y + ph, x:x + pw] += wgt
    return (out / acc + rng.normal(0, 1.2, (h, w, 1))).clip(0, 255).astype(np.uint8)

bot = np.zeros((BH, W, 3), np.uint8)
FR = 30          # outer frame thickness
bot[:] = tile(ORIG[560:628, 1600:2100].astype(float), W, BH)          # sequencer panel plastic
# outer frame: left / right strips and the bottom edge, taken from the real frame
lf = ORIG[420:700, 86:86 + FR].astype(float)
rf = ORIG[420:700, 2218 - FR:2218].astype(float)
bot[:, :FR] = tile(lf, FR, BH, ov=20)
bot[:, W - FR:] = tile(rf, FR, BH, ov=20)
bf = ORIG[770:800, 300:1500].astype(float)
bot[BH - 30:, FR:W - FR] = tile(bf, W - 2 * FR, 30, ov=30)
bot[BH - 30:, :FR] = ORIG[770:800, 86:86 + FR]
bot[BH - 30:, W - FR:] = ORIG[770:800, 2218 - FR:2218]

pan = np.vstack([top, bot])
im = Image.fromarray(pan).convert('RGBA')
d = ImageDraw.Draw(im)
# moulded groove between the upper deck and the sequencer strip
Y0 = top.shape[0]
d.rectangle([FR, Y0 - 1, W - FR, Y0 + 2], fill=(10, 10, 11, 255))
d.line([FR, Y0 + 3, W - FR, Y0 + 3], fill=(62, 62, 64, 255), width=1)
# raised sequencer deck outline (like the mixer section)
deck = (FR + 14, Y0 + 14, W - FR - 14, H - 34)
d.rounded_rectangle(deck, 8, outline=(12, 12, 13, 255), width=3)
d.rounded_rectangle((deck[0] + 3, deck[1] + 3, deck[2] - 3, deck[3] - 3), 6, outline=(58, 58, 60, 255), width=1)

def font(path, size, wght=700, wdth=80):
    f = ImageFont.truetype(path, size); f.set_variation_by_axes([wght, wdth]); return f

def text(cx, cy, s, size, wght=700, wdth=80, path=F_UP, col=TXT, glow=0.35, anchor='mm'):
    global im
    f = font(path, size, wght, wdth)
    layer = Image.new('RGBA', im.size, (0, 0, 0, 0)); dd = ImageDraw.Draw(layer)
    if glow:
        dd.text((cx, cy), s, font=f, fill=col + (int(255 * glow),), anchor=anchor)
        layer = layer.filter(ImageFilter.GaussianBlur(2)); dd = ImageDraw.Draw(layer)
    dd.text((cx, cy), s, font=f, fill=col + (255,), anchor=anchor)
    im = Image.alpha_composite(im, layer)

def paste_tile(tile_rgb, cx, cy, w, socket=False):
    global im
    t = Image.fromarray(tile_rgb).resize((w, int(tile_rgb.shape[0] * w / tile_rgb.shape[1])), Image.LANCZOS)
    if socket:
        sk = Image.new('RGBA', im.size, (0, 0, 0, 0))
        x0, y0 = cx - t.width / 2 - 3, cy - t.height / 2 - 3
        ImageDraw.Draw(sk).rounded_rectangle([x0, y0, x0 + t.width + 6, y0 + t.height + 6], 5, fill=(14, 14, 15, 255))
        im.alpha_composite(sk.filter(ImageFilter.GaussianBlur(0.8)))
    mk = Image.new('L', t.size, 0)
    ImageDraw.Draw(mk).rounded_rectangle([1, 1, t.width - 2, t.height - 2], 5, fill=255)
    im.paste(t, (int(cx - t.width / 2), int(cy - t.height / 2)), mk.filter(ImageFilter.GaussianBlur(1)))

KEY = ORIG[310:358, 1716:1764].copy()          # a top key (SEQ row) with its socket
PATKEY = ORIG[633:682, 1600:1645].copy()
WIN = V3[369:580, 1596:2112].copy()            # the tall LED window from v3 (frame included)

L = {"panel": [W, H]}
# ---------------- left block: brand, transport keys, velocity
lx0 = deck[0] + 24
text(lx0, Y0 + 52, "SYNSONICS", 44, 900, 75, path=F_IT, glow=0.45, anchor='lm')
hx, hy, hr = lx0 + 18, Y0 + 104, 17
hexl = Image.new('RGBA', im.size, (0, 0, 0, 0)); hd = ImageDraw.Draw(hexl)
pts = [(hx + hr * math.cos(math.pi / 6 + i * math.pi / 3), hy + hr * math.sin(math.pi / 6 + i * math.pi / 3)) for i in range(7)]
hd.line(pts, fill=TXT + (255,), width=3); im = Image.alpha_composite(im, hexl)
text(hx, hy + 1, "TR", 14, 800, 80, glow=0)
text(hx + 28, hy - 9, "TRANSISTOR", 16, 800, 80, anchor='lm', glow=0.25)
text(hx + 28, hy + 9, "LABS", 16, 800, 80, anchor='lm', glow=0.25)
names = [["SEQ", "CHAIN", "DEL"], ["CLR CH", "PRINT", "CLEAR"]]
keys = {}
for r, row in enumerate(names):
    for c, n in enumerate(row):
        cx = lx0 + 30 + c * 70; cy = Y0 + 178 + r * 84
        text(cx, cy - 38, n, 15)
        paste_tile(KEY, cx, cy, 48)
        keys[n] = [cx, cy]
L["top_keys"] = keys
vx, vy = lx0 + 268, Y0 + 210
text(vx, vy - 40, "VEL", 15)
text(vx, vy + 31, "SENS", 12, 700, 90, glow=0)
L["velocity"] = [vx, vy]

# ---------------- LED window (centre), much bigger LEDs
wx0, wx1 = lx0 + 360, lx0 + 360 + 580
wy0, wy1 = deck[1] + 26, deck[3] - 26
win = cv2.resize(WIN, (wx1 - wx0 + 12, wy1 - wy0 + 12), interpolation=cv2.INTER_CUBIC)
im.paste(Image.fromarray(win), (wx0 - 6, wy0 - 6))
L["step_window"] = [wx0, wy0, wx1, wy1]
rows = ["BD", "SD", "CH", "OH", "T1", "T2"]
for i, ab in enumerate(rows):
    text(wx0 - 22, wy0 + 8 + (wy1 - wy0 - 16) * (i + 0.5) / 6, ab, 14, 700, 85, glow=0)

# ---------------- pattern keys (right): 2 rows of 8
px0 = wx1 + 36; px1 = deck[2] - 18
pitch = (px1 - px0) / 8
pk = []
for r, cy in enumerate([Y0 + 112, Y0 + 208]):
    for i in range(8):
        cx = px0 + pitch * (i + 0.5)
        paste_tile(PATKEY, cx, cy, 50)
        pk.append([round(cx), cy])
text(px0 + (px1 - px0) / 2, Y0 + 56, "PATTERNS", 16)
L["pattern_keys"] = pk
L["pattern_number_dy"] = 32

# fader + version now sit at the top right
L["out_fader_x"] = 1486 + (2156 - 2112)
L["version_text_at"] = [1486 + (2158 - 2112), 763 - TOP_Y0]
im.convert('RGB').save('SYNSONICS panel v4.png')
json.dump(L, open('layout_v4.json', 'w'), indent=1)
print('size', im.size)
