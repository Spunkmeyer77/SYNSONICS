"""SYNSONICS update history PDF (no dates)."""
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.lib import colors
from reportlab.platypus import SimpleDocTemplate, Paragraph, Spacer, KeepTogether, Table, TableStyle
from reportlab.lib.styles import ParagraphStyle

ACC = colors.HexColor('#E27C6C'); DARK = colors.HexColor('#1B1B1D'); GREY = colors.HexColor('#555555')
H = ParagraphStyle('h', fontName='Helvetica-BoldOblique', fontSize=30, textColor=ACC, leading=34)
SUB = ParagraphStyle('s', fontName='Helvetica-Bold', fontSize=11, textColor=GREY, leading=15)
VER = ParagraphStyle('v', fontName='Helvetica-Bold', fontSize=15, textColor=DARK, leading=20, spaceBefore=8)
B = ParagraphStyle('b', fontName='Helvetica', fontSize=10.5, leading=15, leftIndent=12, bulletIndent=0, textColor=DARK)

RELEASES = [
    ("Version 1.1.2", "Hover info tags switch", [
        "Hover info tags (the hints and value bubbles that appear when the mouse rests on a control) are now off by default.",
        "New HOVER INFO TAGS switch in the About window to turn them on. The setting is saved with your project.",
        "Knobs and the output fader still show their value while you drag them.",
    ]),
    ("Version 1.1.1", "Copy / paste patterns, new cymbal decay defaults, matching Mute / Solo keys, beat dividers", [
        "New default Decay for the Open Cymbal: 32.5% (was 100%), and for the Closed Cymbal: 67.4% (was 100%).",
        "New COPY and PASTE keys: copy a pattern's steps and paste them into another pattern.",
        "The VEL SENS knob is gone: velocity now always follows your MIDI keyboard or pad controller (and the pad click position) with a fixed response.",
        "Mute and Solo keys are now the same size and spacing in all six channels.",
        "Step grid: thin divider lines every 4 steps, as a beat reference.",
        "User manual included with the download.",
    ]),
    ("Version 1.1.0", "New layout", [
        "Redesigned panel: pads and mixer on the upper deck, the sequencer as a full-width strip below. "
        "The window is much less wide (about 1035 x 593 when it opens).",
        "Bigger step LEDs and bigger pattern keys in the new sequencer strip.",
        "Output fader moved to the right end of the upper deck, with the version under it.",
        "Click SYNSONICS / Transistor Labs in the sequencer strip to open the About window.",
    ]),
    ("Version 1.0.2", "New default levels", [
        "New default levels, balanced by ear: Bass Drum 80%, Snare 24.6%, Closed Cymbal 30.3%, Open Cymbal 28%, Tom 1 and Tom 2 54.8%.",
    ]),
    ("Version 1.0.1", "Panel update", [
        "Larger lettering across the panel: voice names, knob captions, key labels and pattern numbers.",
        "The step LEDs are twice the size, in a taller LED window.",
        "Bigger pattern keys, in two rows of eight (1-8 and 9-16).",
        "The next pattern's number flashes yellow; the playing pattern's key stays lit.",
        "Tom 1 pad now has two LEDs like the other pads; the centre LED is a general activity light that flashes on every hit.",
        "Brand and logo moved above the sequencer keys; version number under the output fader.",
    ]),
    ("Version 1.0.0", "First release", [
        "Five voices modelled on the 1981 Mattel Synsonics Drums and fitted to recordings of the original hardware: "
        "Bass Drum, Snare, Closed and Open Cymbal (sharing one voice, like the original), Tom 1 and Tom 2.",
        "Per voice: Level, Tune (Tone on the cymbals), Decay, Pan, Mute and Solo. Tom 1 tunes over five octaves like the original's pot.",
        "Attack on Snare and Open Cymbal: from the hardware's sharp hit to a reverse-style swell of up to 2 seconds that cuts off at the peak.",
        "Velocity sensitivity, output fader.",
        "16-step sequencer synced to the host, with 16 patterns. A new pattern starts when the current one reaches its last step.",
        "Pattern chain of up to 8 patterns (repeats allowed), with DEL and CLR CH.",
        "PRINT: drag the pattern, or the whole chain, into your DAW as a MIDI clip.",
        "Playable from MIDI with the GM drum map (36 BD, 38 SD, 42 CH, 46 OH, 48 Tom 1, 45 Tom 2) and from the four clickable pads, whose LEDs light when each voice plays.",
        "Patterns, chain and all settings are saved with your project.",
        "AU and VST3 for Mac (macOS 10.13 or later, Apple Silicon and Intel), VST3 for Windows and Linux.",
    ]),
]

doc = SimpleDocTemplate('../docs/SYNSONICS Update History.pdf', pagesize=A4, leftMargin=20 * mm, rightMargin=20 * mm,
                        topMargin=18 * mm, bottomMargin=18 * mm, title='SYNSONICS Update History', author='Transistor Labs')
story = [Paragraph('SYNSONICS', H), Paragraph('UPDATE HISTORY  -  TRANSISTOR LABS', SUB), Spacer(1, 4 * mm)]
bar = Table([['']], colWidths=[170 * mm], rowHeights=[2])
bar.setStyle(TableStyle([('BACKGROUND', (0, 0), (-1, -1), ACC)]))
story += [bar, Spacer(1, 4 * mm)]
for ver, title, items in RELEASES:
    block = [Paragraph(f'{ver}  <font color="#E27C6C">-</font>  {title}', VER)]
    block += [Paragraph(t, B, bulletText='•') for t in items]
    story.append(KeepTogether(block + [Spacer(1, 3 * mm)]))
story += [Spacer(1, 6 * mm), Paragraph('ticcoross@gmail.com  -  ticcoross.gumroad.com', SUB)]
doc.build(story)
print('ok')
