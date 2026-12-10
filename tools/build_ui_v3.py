"""SYNSONICS plugin UI v2: finish the wide ChatGPT panel (labels, knob columns, 16 pattern keys,
velocity knob, branding), cut the new knob sprite, write the layout map and a mockup."""
import json, math
import numpy as np, cv2
from PIL import Image, ImageDraw, ImageFont, ImageFilter

rng = np.random.default_rng(11)
F_UP = '/usr/share/fonts/truetype/google-fonts/ofl/roboto/Roboto[wdth,wght].ttf'
F_IT = '/usr/share/fonts/truetype/google-fonts/ofl/roboto/Roboto-Italic[wdth,wght].ttf'
TXT = (226, 124, 108)

src = Image.open('panel.webp').convert('RGB')
img = np.asarray(src).copy()
ORIG = img.copy()

def block(dst, src_xy, feather=3, yonly=False):
    """Copy a same-size block of panel texture from src_xy onto dst box, feathered edges."""
    global img
    x0, y0, x1, y1 = dst; sx, sy = src_xy
    w, h = x1 - x0, y1 - y0
    patch = ORIG[sy:sy + h, sx:sx + w].astype(float)
    m = np.ones((h, w))
    if feather and yonly:
        ramp = np.clip(np.minimum(np.arange(h), np.arange(h)[::-1]) / feather, 0, 1)
        m = np.repeat(ramp[:, None], w, 1)
    elif feather:
        m = cv2.copyMakeBorder(m[feather:-feather, feather:-feather], feather, feather, feather, feather,
                               cv2.BORDER_CONSTANT, value=0)
        m = cv2.GaussianBlur(m, (2 * feather + 1, 2 * feather + 1), 0)
    m = m[..., None]
    reg = img[y0:y1, x0:x1].astype(float)
    img[y0:y1, x0:x1] = np.clip(reg * (1 - m) + patch * m, 0, 255).astype(np.uint8)

# ---------------- measured geometry (2304 x 960 image)
BOXES = [(761, 874), (905, 991), (1023, 1096), (1127, 1249), (1279, 1401), (1431, 1533)]   # inner x of the 6 voice boxes
BOX_TOP, BOX_BOT = 278, 718
MS_Y = (650, 697)
TOPKEYS = [(1653, 1700), (1716, 1764), (1779, 1826), (1841, 1888), (1904, 1951), (1966, 2013), (2029, 2076)]
TOPKEY_Y = (310, 358)
WINDOW = (1603, 376, 2105, 572)          # taller LED window (was 443..549)
WIN_SRC = (1596, 436, 2112, 556)          # original window graphic incl. frame
PATKEY_ROW = (1600, 633, 2110, 682)
PADS = {"TOM 1": (266, 362, 110), "CYMBAL": (556, 362, 104), "SNARE": (266, 634, 110), "TOM 2": (556, 634, 104)}

# 1) remove the big printed circles at the top of every voice box (texture copied from lower in the same box)
for (x0, x1) in BOXES:
    block((x0 - 1, 280, x1 + 1, 400), (x0 - 1, 452), feather=6, yonly=True)

# 2) box 3 has one key: remove it, then add a matching pair
block((1022, 638, 1098, 702), (1022, 570), feather=5, yonly=True)
MSKEY = ORIG[650:698, 907:948].copy()          # a mute key from box 2, with its socket

# 3) leftmost top key -> becomes the Velocity knob spot
block((1642, 302, 1712, 366), (1584, 566), feather=6)

# 4) clear the whole lower sequencer area (old window, keys) with plain panel texture
PATKEY = ORIG[633:682, 1600:1645].copy()
WINIMG = ORIG[WIN_SRC[1]:WIN_SRC[3], WIN_SRC[0]:WIN_SRC[2]].copy()
def tiled_fill(x0, x1, y0, y1, sy, band=48, ov=12):
    """Fill a tall box with a clean texture band, tiles cross-faded into each other; outer edges feathered."""
    global img
    srcb = ORIG[sy:sy + band, x0:x1].astype(float)
    H = y1 - y0
    out = np.zeros((H, x1 - x0, 3)); wsum = np.zeros((H, 1, 1))
    y = 0
    while y < H:
        n = min(band, H - y)
        w = np.ones(n)
        w[:min(ov, n)] = np.linspace(0.05, 1, min(ov, n))
        w[-min(ov, n):] = np.minimum(w[-min(ov, n):], np.linspace(1, 0.05, min(ov, n)))
        out[y:y + n] += srcb[:n] * w[:, None, None]; wsum[y:y + n] += w[:, None, None]
        y += band - ov
    out /= wsum
    m = np.ones((H, x1 - x0))
    for e in range(6):
        a = (e + 1) / 7
        m[e, :] = np.minimum(m[e, :], a); m[-e - 1, :] = np.minimum(m[-e - 1, :], a)
        m[:, e] = np.minimum(m[:, e], a); m[:, -e - 1] = np.minimum(m[:, -e - 1], a)
    m = m[..., None]
    reg = img[y0:y1, x0:x1].astype(float)
    img[y0:y1, x0:x1] = np.clip(reg * (1 - m) + out * m, 0, 255).astype(np.uint8)
tiled_fill(1584, 2118, 366, 724, 566)

# 5) Tom 1 pad gets its second LED (copied from its first one), like the other pads
LEDP = ORIG[452:477, 361:386].copy()
lm = np.zeros(LEDP.shape[:2]); cv2.circle(lm, (12, 12), 10, 1, -1); lm = cv2.GaussianBlur(lm, (5, 5), 0)[..., None]
reg = img[452:477, 158:183].astype(float)
img[452:477, 158:183] = (reg * (1 - lm) + LEDP * lm).astype(np.uint8)

# 6) the new taller LED window: stretch the original window graphic, keeping its frame edges

im = Image.fromarray(img).convert('RGBA')

def paste_key(tile, cx, cy, w, socket=False):
    t = Image.fromarray(tile).resize((w, int(tile.shape[0] * w / tile.shape[1])), Image.LANCZOS)
    if socket:
        sk = Image.new('RGBA', im.size, (0, 0, 0, 0))
        x0, y0 = cx - t.width / 2 - 3, cy - t.height / 2 - 3
        ImageDraw.Draw(sk).rounded_rectangle([x0, y0, x0 + t.width + 6, y0 + t.height + 6], 5, fill=(14, 14, 15, 255))
        im.alpha_composite(sk.filter(ImageFilter.GaussianBlur(0.8)))
    mk = Image.new('L', t.size, 0)
    ImageDraw.Draw(mk).rounded_rectangle([1, 1, t.width - 2, t.height - 2], 5, fill=255)
    mk = mk.filter(ImageFilter.GaussianBlur(1))
    im.paste(t, (int(cx - t.width / 2), int(cy - t.height / 2)), mk)
    return t.size

paste_key(MSKEY, 1041, 673, 32, socket=True)
paste_key(MSKEY, 1078, 673, 32, socket=True)

NW_TOP, NW_BOT = WINDOW[1] - 7, WINDOW[3] + 7
wh = WINIMG.shape[0]; edge = 12
mid = cv2.resize(WINIMG[edge:wh - edge], (WINIMG.shape[1], (NW_BOT - NW_TOP) - 2 * edge), interpolation=cv2.INTER_CUBIC)
neww = np.vstack([WINIMG[:edge], mid, WINIMG[wh - edge:]])
im.paste(Image.fromarray(neww), (WIN_SRC[0], NW_TOP))

# pattern keys: two rows of 8, bigger
pitch = (WINDOW[2] - WINDOW[0]) / 8
PATKEYS = []
for row, cy in enumerate([613, 683]):
    for i in range(8):
        cx = WINDOW[0] + pitch * (i + 0.5)
        paste_key(PATKEY, cx, cy, 44)
        PATKEYS.append([round(cx), cy])

# ---------------- printed text
def font(path, size, wght=700, wdth=75):
    f = ImageFont.truetype(path, size)
    f.set_variation_by_axes([wght, wdth])
    return f

def fit(s, maxw, size):
    while size > 10:
        f = font(F_UP, size, 700, 80)
        if ImageDraw.Draw(im).textlength(s, font=f) <= maxw: return size
        size -= 1
    return size

def text(cx, cy, s, size, wght=700, wdth=80, path=F_UP, col=TXT, glow=0.35, anchor='mm'):
    global im
    f = font(path, size, wght, wdth)
    layer = Image.new('RGBA', im.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    if glow:
        d.text((cx, cy), s, font=f, fill=col + (int(255 * glow),), anchor=anchor)
        layer = layer.filter(ImageFilter.GaussianBlur(2))
        d = ImageDraw.Draw(layer)
    d.text((cx, cy), s, font=f, fill=col + (255,), anchor=anchor)
    im = Image.alpha_composite(im, layer)

VOICES = [("bd", "BASS DRUM", ["LEVEL", "TUNE", "DECAY", "PAN"]),
          ("sd", "SNARE", ["LEVEL", "TUNE", "DECAY", "PAN", "ATTACK"]),
          ("ch", "CLOSED CYM", ["LEVEL", "TONE", "DECAY", "PAN"]),
          ("oh", "OPEN CYM", ["LEVEL", "TONE", "DECAY", "PAN", "ATTACK"]),
          ("t1", "TOM 1", ["LEVEL", "TUNE", "DECAY", "PAN"]),
          ("t2", "TOM 2", ["LEVEL", "TUNE", "DECAY", "PAN"])]
KROWS = [334, 396, 458, 520, 582]
KCAP = 31
layout = {"panel": list(im.size), "knob_diameter": 37, "voices": {}}
for (x0, x1), (k, name, caps) in zip(BOXES, VOICES):
    cx = (x0 + x1) / 2
    fs = fit(name, x1 - x0 - 6, 20)
    if fs < 15 and " " in name:
        a_, b_ = name.split(" ", 1)
        fs2 = min(fit(a_, x1 - x0 - 6, 17), fit(b_, x1 - x0 - 6, 17))
        text(cx, 286, a_, fs2); text(cx, 304, b_, fs2)
    else:
        text(cx, 294, name, fs)
    v = {}
    for row, cap in enumerate(caps):
        text(cx, KROWS[row] + KCAP, cap, 12, 700, 90, glow=0)
        v[cap.lower() if cap != "TONE" else "tune"] = [round(cx), KROWS[row]]
    keys = [(x0 + x1) / 2 - 20, (x0 + x1) / 2 + 20] if k != "ch" else [1042, 1078]
    if k == "bd": keys = [787, 846]
    if k == "sd": keys = [927, 968]
    if k == "oh": keys = [1159, 1218]
    if k == "t1": keys = [1311, 1372]
    if k == "t2": keys = [1458, 1509]
    v["mute"] = [round(keys[0]), 673]; v["solo"] = [round(keys[1]), 673]
    for kx, lab in zip(keys, "MS"):
        text(kx, 709, lab, 16)
    layout["voices"][k] = v
# order of boxes is BD, SD, CH, OH, T1, T2 left to right
layout["voices"]["ch"]["mute"], layout["voices"]["ch"]["solo"] = [1041, 673], [1078, 673]

# sequencer labels
names = ["SEQ", "CHAIN", "DEL", "CLR CH", "PRINT", "CLEAR"]
top = {}
for (a, b), n in zip(TOPKEYS[1:], names):
    cx = (a + b) / 2
    text(cx, 295, n, 15)
    top[n] = [round(cx), (TOPKEY_Y[0] + TOPKEY_Y[1]) // 2]
layout["top_keys"] = top
layout["velocity"] = [1677, 330]
text(1677, 295, "VEL", 15)
text(1677, 361, "SENS", 11, 700, 90, glow=0)
for i, ab in enumerate(["BD", "SD", "CH", "OH", "T1", "T2"]):
    text(1589, WINDOW[1] + 8 + (WINDOW[3] - WINDOW[1] - 16) * (i + 0.5) / 6, ab, 13, 700, 85, glow=0)
# pattern numbers are drawn by the plugin (so the next pattern's number can flash yellow)
text(1589, 648, "PAT", 12, 700, 80, glow=0)
text(2148, 268, "OUT", 14)

# branding on the ledge under the voice boxes
text(1598, 250, "SYNSONICS", 46, 900, 75, path=F_IT, glow=0.45, anchor='lm')
# Transistor Labs mark: hexagon with TR + wordmark
hx, hy, hr = 1928, 251, 21
hexl = Image.new('RGBA', im.size, (0, 0, 0, 0)); hd = ImageDraw.Draw(hexl)
pts = [(hx + hr * math.cos(math.pi / 6 + i * math.pi / 3), hy + hr * math.sin(math.pi / 6 + i * math.pi / 3)) for i in range(7)]
hd.line(pts, fill=TXT + (255,), width=3)
im = Image.alpha_composite(im, hexl)
text(hx, hy + 1, "TR", 17, 800, 80, glow=0)
text(hx + 31, hy - 10, "TRANSISTOR", 19, 800, 80, anchor='lm', glow=0.25)
text(hx + 31, hy + 11, "LABS", 19, 800, 80, anchor='lm', glow=0.25)

im.convert('RGB').save('SYNSONICS panel v3.png')

# ---------------- knob sprite: remove the photographed pointer (the plugin draws its own), green screen out
k = np.asarray(Image.open('knob.webp').convert('RGB')).copy()
pm = np.zeros(k.shape[:2], np.uint8)
cv2.line(pm, (486, 405), (708, 660), 255, 30)
k = cv2.cvtColor(cv2.inpaint(cv2.cvtColor(k, cv2.COLOR_RGB2BGR), pm, 9, cv2.INPAINT_TELEA), cv2.COLOR_BGR2RGB).astype(float)
pmf = cv2.GaussianBlur(pm.astype(float) / 255, (15, 15), 0)[..., None]
k = k * (1 - 0.18 * pmf) + rng.normal(0, 3.0, k.shape[:2])[..., None] * pmf
r, g, b = k[..., 0], k[..., 1], k[..., 2]
green = g - np.maximum(r, b)
alpha = np.clip(1 - (green - 30) / 60, 0, 1)
k[..., 1] = np.minimum(g, (r + b) / 2 + 4)
rgba = Image.fromarray(np.dstack([np.clip(k, 0, 255), alpha * 255]).astype(np.uint8))
bb = rgba.getchannel('A').point(lambda v: 255 if v > 20 else 0).getbbox()
rgba = rgba.crop(bb)
face = (790 - bb[0], 800 - bb[1])
rgba.save('knob_v2.png')
layout["knob_face_radius"] = 470
layout["knob_sprite_face_centre"] = list(face)
layout.update({"pattern_keys": PATKEYS, "step_window": list(WINDOW),
               "out_fader": {"x": 2148, "top": 290, "bottom": 710},
               "pads": {n: list(v) for n, v in PADS.items()},
               "pad_leds_note": "the small red LEDs around each pad light when that voice plays",
               "version_text_at": [2158, 763], "pattern_number_dy": 30})
json.dump(layout, open('synsonics_ui_layout_v3.json', 'w'), indent=1)
print('done', im.size)
