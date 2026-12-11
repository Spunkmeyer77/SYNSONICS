# Figures for the SYNSONICS v1.1.1 user manual (colour). Run from this folder.
import cairocffi as cairo, io, math
from PIL import Image, ImageFilter

PANEL = Image.open('panel.png').convert('RGB')
CHAIN = Image.open('panel_chain.png').convert('RGB')
ABOUT = Image.open('panel_about.png').convert('RGB')
RED = (0.93, 0.36, 0.30); YEL = (1.0, 0.84, 0.25); INK = (0.13, 0.13, 0.15)
COL = {'A': (0.95, 0.55, 0.20), 'B': (0.25, 0.70, 0.95), 'C': (0.55, 0.85, 0.35), 'D': (0.95, 0.40, 0.65),
       'E': (1.0, 0.82, 0.20), 'F': (0.70, 0.55, 0.95), 'G': (0.30, 0.90, 0.80), 'H': (0.98, 0.45, 0.35)}
FONT = 'SynCond'

def surf_from(img):
    b = io.BytesIO(); img.save(b, 'PNG'); b.seek(0)
    return cairo.ImageSurface.create_from_png(b)

def text(cr, s, x, y, size, col=(1, 1, 1), anchor='l', bold=True):
    cr.select_font_face(FONT, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD if bold else cairo.FONT_WEIGHT_NORMAL)
    cr.set_font_size(size)
    xb, yb, w, h, xa, ya = cr.text_extents(s)
    if anchor == 'c': x -= w / 2 + xb
    elif anchor == 'r': x -= w + xb
    cr.move_to(x, y); cr.set_source_rgb(*col); cr.show_text(s)
    return w

def badge(cr, x, y, s, col, r=17):
    cr.arc(x, y, r + 2.5, 0, 2 * math.pi); cr.set_source_rgb(1, 1, 1); cr.fill()
    cr.arc(x, y, r, 0, 2 * math.pi); cr.set_source_rgb(*col); cr.fill()
    text(cr, s, x, y + r * 0.42, r * 1.25, INK, 'c')

def pill(cr, x, y, s, size=20, col=RED, fg=(1, 1, 1), anchor='l'):
    cr.select_font_face(FONT, cairo.FONT_SLANT_NORMAL, cairo.FONT_WEIGHT_BOLD); cr.set_font_size(size)
    w = cr.text_extents(s)[2]; pw, ph = w + size * 0.9, size * 1.55
    if anchor == 'c': x -= pw / 2
    elif anchor == 'r': x -= pw
    rr = ph / 2
    cr.new_sub_path(); cr.arc(x + rr, y, rr, math.pi / 2, 3 * math.pi / 2); cr.arc(x + pw - rr, y, rr, -math.pi / 2, math.pi / 2); cr.close_path()
    cr.set_source_rgba(*col, 0.96); cr.fill_preserve(); cr.set_source_rgba(1, 1, 1, 0.9); cr.set_line_width(1.6); cr.stroke()
    text(cr, s, x + size * 0.45, y + size * 0.36, size, fg)
    return pw

def line(cr, pts, col=(1, 1, 1), w=2.2, dot=True):
    for lw, c in ((w + 2.4, (0, 0, 0, 0.55)), (w, (*col, 1))):
        cr.set_line_width(lw); cr.set_source_rgba(*c)
        cr.move_to(*pts[0])
        for p in pts[1:]: cr.line_to(*p)
        cr.stroke()
    if dot:
        x, y = pts[-1]; cr.arc(x, y, 4.5, 0, 2 * math.pi); cr.set_source_rgb(*col); cr.fill()

def rrect(cr, x, y, w, h, r):
    cr.new_sub_path(); cr.arc(x + w - r, y + r, r, -math.pi / 2, 0); cr.arc(x + w - r, y + h - r, r, 0, math.pi / 2)
    cr.arc(x + r, y + h - r, r, math.pi / 2, math.pi); cr.arc(x + r, y + r, r, math.pi, 3 * math.pi / 2); cr.close_path()

def canvas(w, h, bg=(1, 1, 1)):
    s = cairo.ImageSurface(cairo.FORMAT_RGB24, w, h); cr = cairo.Context(s)
    cr.set_source_rgb(*bg); cr.paint(); return s, cr

def place(cr, img, x, y, scale=1.0):
    cr.save(); cr.translate(x, y); cr.scale(scale, scale); cr.set_source_surface(surf_from(img), 0, 0)
    cr.get_source().set_filter(cairo.FILTER_BEST); cr.paint(); cr.restore()

# ---------------------------------------------------------------- overview (sections A-H)
def overview():
    m, top, bot = 60, 70, 30
    s, cr = canvas(1592 + 2 * m, 912 + top + bot)
    place(cr, PANEL, m, top)
    # name, region, badge position (panel coords)
    regs = [('A', 'PADS', (52, 38, 556, 528), (52, 38)), ('B', 'VOICE CHANNELS', (652, 56, 816, 478), (1060, 56)),
            ('C', 'OUTPUT', (1490, 60, 82, 520), (1622, 320)), ('D', 'LOGO / ABOUT', (60, 602, 236, 104), (-32, 654)),
            ('E', 'SEQUENCER KEYS', (62, 708, 282, 162), (-32, 790)), ('F', 'VELOCITY', (340, 736, 46, 100), (363, 856)),
            ('G', 'STEP GRID', (388, 612, 630, 248), (703, 612)), ('H', 'PATTERNS', (1036, 620, 494, 220), (1036, 620))]
    for k, name, (x, y, w, h), (bx, by) in regs:
        c = COL[k]; rrect(cr, m + x, top + y, w, h, 12)
        cr.set_source_rgba(*c, 0.10); cr.fill_preserve(); cr.set_line_width(4); cr.set_source_rgba(*c, 0.95); cr.stroke()
        badge(cr, m + bx, top + by, k, c, 19)
    x = m
    for k, name, _, _ in regs:
        badge(cr, x + 20, 34, k, COL[k], 15)
        x += 42 + text(cr, name, x + 42, 42, 23, INK) + 30
    s.write_to_png('fig_overview.png')

# ---------------------------------------------------------------- pads
def pads():
    x0, y0, x1, y1 = 40, 28, 622, 578
    crop = PANEL.crop((x0, y0, x1, y1))
    s, cr = canvas(x1 - x0, y1 - y0); place(cr, crop, 0, 0)
    names = [('TOM 1', None), ('CYMBAL', 'Shift-click: closed'), ('SNARE', None), ('TOM 2', None)]
    cen = [(180, 166), (470, 166), (180, 438), (470, 438)]
    for (n, sub), (cx, cy) in zip(names, cen):
        cx -= x0; cy -= y0
        text(cr, n, cx, cy + 8 - (12 if sub else 0), 34, (0.20, 0.20, 0.22), 'c')
        if sub: text(cr, sub, cx, cy + 26, 19, (0.30, 0.30, 0.33), 'c')
    # activity LED + pad LEDs
    lx, ly = 326 - x0, 301 - y0
    cr.new_sub_path(); cr.arc(lx, ly, 13, 0, 2 * math.pi); cr.set_source_rgb(*YEL); cr.set_line_width(3); cr.stroke()
    lx2, ly2 = 84 - x0, 268 - y0
    cr.new_sub_path(); cr.arc(lx2, ly2, 12, 0, 2 * math.pi); cr.stroke()
    cr.new_sub_path(); cr.arc(287 - x0, 268 - y0, 12, 0, 2 * math.pi); cr.stroke()
    s.write_to_png('fig_pads.png')

# ---------------------------------------------------------------- one channel strip (snare) with labels
def strip():
    x0, y0, x1, y1 = 806, 70, 918, 530
    sc = 1.35
    crop = PANEL.crop((x0, y0, x1, y1)).resize((int((x1 - x0) * sc), int((y1 - y0) * sc)), Image.LANCZOS)
    W = crop.width + 330; H = crop.height + 20
    s, cr = canvas(W, H); place(cr, crop, 10, 10)
    rows = [('LEVEL', 138), ('TUNE', 200), ('DECAY', 262), ('PAN', 324), ('ATTACK', 386), ('MUTE', 477), ('SOLO', 477)]
    lab_x = crop.width + 60
    for i, (n, yy) in enumerate(rows):
        ty = 10 + (yy - y0) * sc
        if n == 'MUTE': tx = 10 + (841 - x0) * sc; ly = ty - 22
        elif n == 'SOLO': tx = 10 + (882 - x0) * sc; ly = ty + 22
        else: tx = 10 + (862 - x0 + 24) * sc; ly = ty
        line(cr, [(lab_x - 8, ly), (tx + (6 if n not in ('MUTE', 'SOLO') else 0), ty if n not in ('MUTE', 'SOLO') else ty + (-14 if n == 'MUTE' else 14))], RED, 2.2)
        pill(cr, lab_x, ly, n, 22)
    s.write_to_png('fig_strip.png')

# ---------------------------------------------------------------- sequencer controls (keys printed on panel)
def seqkeys():
    PANEL.crop((48, 596, 394, 884)).save('fig_seqkeys.png')

# ---------------------------------------------------------------- step grid with step numbers + beats
def grid():
    x0, y0, x1, y1 = 380, 612, 1020, 862
    crop = PANEL.crop((x0, y0, x1, y1))
    s, cr = canvas(crop.width, crop.height + 70); place(cr, crop, 0, 0)
    gx, gw = 428 - x0, 580; cw = gw / 16
    for c in range(16):
        cx = gx + cw * (c + 0.5)
        beat = c % 4 == 0
        if beat:
            rrect(cr, gx + cw * c + 3, crop.height + 8, cw * 4 - 6, 26, 6); cr.set_source_rgb(0.93, 0.93, 0.94); cr.fill()
            text(cr, 'BEAT %d' % (c // 4 + 1), gx + cw * (c + 2), crop.height + 27, 16, (0.4, 0.4, 0.45), 'c')
        text(cr, str(c + 1), cx, crop.height + 60, 19, RED if beat else INK, 'c')
    s.write_to_png('fig_grid.png')

# ---------------------------------------------------------------- chain in action
def chain():
    x0, y0, x1, y1 = 40, 590, 1560, 905
    crop = CHAIN.crop((x0, y0, x1, y1))
    pad_t = 90
    s, cr = canvas(crop.width, crop.height + pad_t + 80); place(cr, crop, 0, pad_t)
    def P(x, y): return (x - x0, y - y0 + pad_t)
    # CHAIN key lit
    line(cr, [(150, 40), P(168, 742)], YEL); pill(cr, 40, 40, 'CHAIN on', 22, (0.22, 0.22, 0.25))
    # current step column (step 7)
    cx = 428 + 580 / 16 * 6.5
    line(cr, [(cx, 40), P(cx, 628)], YEL); pill(cr, cx, 40, 'current step (running light)', 22, (0.22, 0.22, 0.25), anchor='c')
    # playing pattern 1 lit, next pattern 2 flashing yellow
    line(cr, [(1074 - x0, 40), P(1074, 666)], YEL); pill(cr, 1074 - x0, 40, 'playing: 1 (key lit)', 22, (0.22, 0.22, 0.25), anchor='c')
    bot = crop.height + pad_t + 46
    line(cr, [(1135 - x0, bot), P(1135, 742)], YEL); pill(cr, 1135 - x0 + 30, bot, 'next: 2 (number flashes yellow)', 22, (0.22, 0.22, 0.25))
    s.write_to_png('fig_chain.png')

# ---------------------------------------------------------------- patterns, output, about
def misc():
    PANEL.crop((1030, 616, 1540, 846)).save('fig_patterns.png')
    o = PANEL.crop((1478, 52, 1592, 584))
    s, cr = canvas(o.width + 250, o.height); place(cr, o, 0, 0)
    line(cr, [(o.width + 30, 40), (66, 22)], RED); pill(cr, o.width + 36, 40, 'OUT label', 20)
    line(cr, [(o.width + 30, 200), (78, 118)], RED); pill(cr, o.width + 36, 200, 'Output fader (cap)', 20)
    line(cr, [(o.width + 30, 470), (82, 506)], RED); pill(cr, o.width + 36, 470, 'Version number', 20)
    s.write_to_png('fig_output.png')
    ABOUT.crop((380, 220, 1220, 690)).save('fig_about.png')

# ---------------------------------------------------------------- cover art
def cover():
    W, H = 2480, 3508  # A4 @ 300 dpi
    s, cr = canvas(W, H, (0.07, 0.07, 0.08))
    g = cairo.RadialGradient(W / 2, H * 0.52, 100, W / 2, H * 0.52, W * 0.95)
    g.add_color_stop_rgb(0, 0.20, 0.10, 0.09); g.add_color_stop_rgb(1, 0.05, 0.05, 0.06)
    cr.set_source(g); cr.paint()
    # fine stripes
    cr.set_source_rgba(1, 1, 1, 0.025)
    for y in range(0, H, 14): cr.rectangle(0, y, W, 2); cr.fill()
    # panel with shadow
    pw = 2200; sc = pw / 1592; ph = int(912 * sc)
    px, py = (W - pw) // 2, 1180
    sh = Image.new('RGBA', (pw + 300, ph + 300), (0, 0, 0, 0))
    from PIL import ImageDraw
    ImageDraw.Draw(sh).rounded_rectangle((150, 190, 150 + pw, 190 + ph), 30, fill=(0, 0, 0, 200))
    sh = sh.filter(ImageFilter.GaussianBlur(60))
    b = io.BytesIO(); sh.save(b, 'PNG'); b.seek(0)
    cr.set_source_surface(cairo.ImageSurface.create_from_png(b), px - 150, py - 150); cr.paint()
    place(cr, PANEL.resize((pw, ph), Image.LANCZOS), px, py)
    # title block
    cr.select_font_face(FONT, cairo.FONT_SLANT_ITALIC, cairo.FONT_WEIGHT_BOLD); cr.set_font_size(360)
    ext = cr.text_extents('SYNSONICS'); tx = (W - ext[2]) / 2 - ext[0]
    cr.move_to(tx, 820); cr.set_source_rgb(*RED); cr.show_text('SYNSONICS')
    text(cr, 'ANALOG DRUM INSTRUMENT  ·  AU / VST3', W / 2, 960, 66, (0.85, 0.85, 0.86), 'c')
    cr.set_source_rgb(*RED); cr.rectangle(W / 2 - 160, 1040, 320, 8); cr.fill()
    text(cr, 'USER MANUAL', W / 2, 2720, 150, (1, 1, 1), 'c')
    text(cr, 'VERSION 1.1.1', W / 2, 2860, 70, RED, 'c')
    text(cr, 'Modelled on the 1981 Mattel Synsonics Drums', W / 2, 2970, 56, (0.70, 0.70, 0.72), 'c', bold=False)
    # Transistor Labs logo: hexagon TR + wordmark
    cx, cy, r = W / 2 - 330, 3250, 70
    cr.set_line_width(9); cr.set_source_rgb(*RED)
    for i in range(7):
        a = math.pi / 6 + i * math.pi / 3; (cr.move_to if i == 0 else cr.line_to)(cx + r * math.cos(a), cy + r * math.sin(a))
    cr.close_path(); cr.stroke()
    text(cr, 'TR', cx, cy + 22, 62, RED, 'c')
    text(cr, 'TRANSISTOR LABS', cx + 120, cy + 30, 92, (1, 1, 1))
    s.write_to_png('cover.png')

for f in (overview, pads, strip, seqkeys, grid, chain, misc, cover): f()
print('ok')
