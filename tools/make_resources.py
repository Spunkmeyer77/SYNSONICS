"""Prepare plugin resources from the finished UI artwork (run from tools/).
v1.1.0 layout (v4): pads + mixer on top, sequencer strip below.
Inputs: 'SYNSONICS panel v4.png' + layout_v4.json (made by compose_v4.py from the v3 artwork),
synsonics_ui_layout_v3.json (knob / key positions of the upper deck), panel.webp, knob_v2.png, button_lit.png."""
import json, numpy as np
from PIL import Image

OX, OY = 86, 196                 # where the upper deck was cut from the v3 panel
FADER_SHIFT = 1486 - 2112        # the fader strip moved from x 2112 (v3) to x 1486 (v4)

pan = np.asarray(Image.open('SYNSONICS panel v4.png').convert('RGB')).copy()
orig = np.asarray(Image.open('panel.webp').convert('RGB'))
L4 = json.load(open('layout_v4.json'))
L3 = json.load(open('synsonics_ui_layout_v3.json'))

# fader cap -> separate sprite; fill its spot with the slot texture from above it
cx0, cx1 = 2125 + FADER_SHIFT, 2187 + FADER_SHIFT
Image.fromarray(orig[497:572, 2125:2187].copy()).save('../Resources/fader_cap.png')
# feathered copy of the slot just above, so no edge shows
y0, y1 = 497 - OY - 8, 572 - OY + 8; xa, xb = cx0 - 8, cx1 + 8
srcp = pan[y0 - (y1 - y0) - 4:y0 - 4, xa:xb].astype(float)
h, w = y1 - y0, xb - xa
m = np.minimum(np.minimum(np.arange(h) + 1, h - np.arange(h))[:, None] / 10.0, np.minimum(np.arange(w) + 1, w - np.arange(w))[None, :] / 10.0).clip(0, 1)[..., None]
reg = pan[y0:y1, xa:xb].astype(float)
pan[y0:y1, xa:xb] = (reg * (1 - m) + srcp * m).astype(np.uint8)

# v1.1.1: identical Mute / Solo modules in every channel. The Closed Cym module (the narrowest channel)
# is used everywhere: erase each channel's own M/S area with plain channel texture, paste the module centred.
CHAN = [(674, 790), (817, 908), (935, 1012), (1039, 1164), (1192, 1316), (1344, 1448)]   # inner x, between red borders
MY0, MY1 = 434, 520                                                                         # module rows
tex = pan[372:415, 677:787].astype(float)                                                   # empty part of the BD channel
tex = np.concatenate([tex, tex[::-1], tex], axis=0)[:MY1 - MY0]
tex = np.concatenate([tex, tex[:, ::-1]], axis=1)
# one key-in-well sprite, cut from the Open Cym channel and scaled so two fit the narrowest channel
SC = 0.70
well = Image.fromarray(pan[451:505, 1046:1099].copy()).resize((round(53 * SC), round(54 * SC)), Image.LANCZOS)
WW, WH = well.size
wa = np.asarray(well).astype(float)
from PIL import ImageDraw, ImageFont
font = ImageFont.truetype('../Resources/RobotoCondensed-Bold.ttf', 15)
LABEL = (213, 118, 103)
MS_CENTRES = []
for x0, x1 in CHAN:
    a, b = x0 + 2, x1 - 1; w = b - a
    reg = pan[MY0:MY1, a:b].astype(float)
    above = pan[MY0 - 24:MY0, a:b].astype(float)
    fill = tex[:, :w] * (np.median(above) / np.median(tex[:, :w]))                             # match the shade above
    mv = np.minimum((np.arange(MY1 - MY0) + 1) / 14.0, 1.0)[:, None, None]                  # soft top seam
    pan[MY0:MY1, a:b] = np.clip(reg * (1 - mv) + fill * mv, 0, 255).astype(np.uint8)
    c = (x0 + x1) / 2.0
    cm, cs = c - (WW + 1) / 2.0, c + (WW + 1) / 2.0
    for k in (cm, cs):
        l = int(round(k - WW / 2.0)); t = int(round(477 - WH / 2.0))
        pan[t:t + WH, l:l + WW] = wa.astype(np.uint8)
    img = Image.fromarray(pan); d = ImageDraw.Draw(img)
    for k, ch in ((cm, 'M'), (cs, 'S')):
        d.text((k, 511), ch, font=font, fill=LABEL, anchor='mm')
    pan = np.asarray(img).copy()
    MS_CENTRES.append((cm, cs))

# v1.1.1: COPY / PASTE keys as a 4th column of sequencer keys (x 308); VEL knob moves right to x 362.
NEWX, VELX = 308, 362
bg = pan[612:700, 278:392].astype(float)
bg = np.concatenate([bg, bg[::-1]], axis=0)[:868 - 705]
pan[705:868, 276:386] = bg[:, 2:112].astype(np.uint8)                                    # clear old VEL / SENS text
col = pan[708:868, 203:274].copy()                                                         # DEL / CLEAR column (keys + labels)
pan[708:868, NEWX - 35:NEWX + 36] = col
for y0, y1 in ((712, 731), (797, 815)):                                                    # blank its two labels
    pan[y0:y1, NEWX - 35:NEWX + 36] = bg[:y1 - y0, 0:71].astype(np.uint8)
img = Image.fromarray(pan); d = ImageDraw.Draw(img)
f16 = ImageFont.truetype('../Resources/RobotoCondensed-Bold.ttf', 15)
for x, y, t in ((NEWX, 722.5, 'COPY'), (NEWX, 807.5, 'PASTE'), (VELX, 752.5, 'VEL'), (VELX, 822.5, 'SENS')):
    d.text((x, y), t, font=f16, fill=LABEL, anchor='mm')
pan = np.asarray(img).copy()
Image.fromarray(pan).save('../Resources/panel.png', optimize=False)

# knob: face-centred square (face radius = 0.403 of the width), 256 px
kn = Image.open('knob_v2.png').convert('RGBA')
fx, fy = L3['knob_sprite_face_centre']; FR = L3['knob_face_radius']; H = int(1.24 * FR)
sq = Image.new('RGBA', (2 * H, 2 * H), (0, 0, 0, 0))
sq.paste(kn, (H - fx, H - fy), kn)
sq.resize((256, 256), Image.LANCZOS).save('../Resources/knob.png')
Image.open('button_lit.png').convert('RGBA').resize((96, 100), Image.LANCZOS).save('../Resources/key_lit.png')

def P3(x, y): return f"{{ {x - OX}.0f, {y - OY}.0f }}"       # v3 panel coords -> v4
def P(x, y): return f"{{ {float(x)}f, {float(y)}f }}"
W, Hh = L4['panel']
out = [f"// generated by tools/make_resources.py - positions in panel pixels (panel.png is {W} x {Hh})",
       "#pragma once", "#include <juce_graphics/juce_graphics.h>", "namespace Layout {",
       f"constexpr float panelW = {W}.0f, panelH = {Hh}.0f;",
       "constexpr float knobSize = 52.0f;   // component box; face radius = 0.403 * size"]
order = ['bd', 'sd', 'ch', 'oh', 't1', 't2']
for p in ['level', 'tune', 'decay', 'pan']:
    out.append(f"const juce::Point<float> {p}[6] = {{ " + ", ".join(P3(*L3['voices'][v][p]) for v in order) + " };")
out.append("const juce::Point<float> mute[6] = { " + ", ".join(P(m, 477) for m, _ in MS_CENTRES) + " };")
out.append("const juce::Point<float> solo[6] = { " + ", ".join(P(s_, 477) for _, s_ in MS_CENTRES) + " };")
out.append("constexpr float msKeyW = 32.0f, msKeyH = 35.0f;   // same Mute / Solo keys in every channel")
out.append("const juce::Point<float> sdAttack = " + P3(*L3['voices']['sd']['attack']) + ";")
out.append("const juce::Point<float> ohAttack = " + P3(*L3['voices']['oh']['attack']) + ";")
out.append("const juce::Point<float> velocity = " + P(VELX, L4['velocity'][1]) + ";")
tk = L4['top_keys']
out.append("const juce::Point<float> topKeys[8] = { " + ", ".join(P(*tk[n]) for n in ['SEQ', 'CHAIN', 'DEL', 'CLR CH', 'PRINT', 'CLEAR']) + ", " + P(NEWX, 760) + ", " + P(NEWX, 844) + " };   // + COPY, PASTE")
out.append("constexpr float topKeyW = 54.0f, topKeyH = 56.0f;")
out.append("const juce::Point<float> patKeys[16] = { " + ", ".join(P(*k) for k in L4['pattern_keys']) + " };")
out.append("constexpr float patKeyW = 58.0f, patKeyH = 62.0f;")
x0, y0, x1, y1 = L4['step_window']
out.append(f"const juce::Rectangle<float> stepWindow {{ {x0}.0f, {y0}.0f, {x1 - x0}.0f, {y1 - y0}.0f }};")
pads = L3['pads']
out.append("const juce::Point<float> padCentre[4] = { " + ", ".join(P3(*pads[n][:2]) for n in ['TOM 1', 'CYMBAL', 'SNARE', 'TOM 2']) + " };")
out.append("const float padRadius[4] = { " + ", ".join(f"{pads[n][2]}.0f" for n in ['TOM 1', 'CYMBAL', 'SNARE', 'TOM 2']) + " };")
out.append("constexpr float padAreaW = 640.0f, padAreaH = 582.0f;")
out.append("// pad LEDs: tom1, cymbal, snare, tom2 (2 each) and the centre activity LED (any hit)")
leds = {'t1': [(170, 464), (373, 464)], 'cy': [(458, 262), (458, 464)], 'sd': [(170, 530), (373, 530)], 't2': [(458, 530), (662, 530)]}
for k, v in leds.items():
    out.append(f"const juce::Point<float> led_{k}[2] = {{ " + ", ".join(P3(*q) for q in v) + " };")
out.append("const juce::Point<float> led_activity = " + P3(412, 497) + ";")
out.append(f"constexpr float faderX = {2156 + FADER_SHIFT}.0f, faderTop = {300 - OY}.0f, faderBottom = {700 - OY}.0f;")
out.append("const juce::Point<float> versionAt = " + P(*L4['version_text_at']) + ";")
out.append(f"constexpr float patternNumberDy = {L4['pattern_number_dy']}.0f;")
out.append("const juce::Rectangle<float> aboutHotspot { 60.0f, 600.0f, 300.0f, 116.0f };   // SYNSONICS + Transistor Labs")
out.append("}")
open('../Source/Layout.h', 'w').write("\n".join(out) + "\n")
print('resources ok', W, Hh)
