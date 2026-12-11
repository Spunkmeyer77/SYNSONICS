// SYNSONICS - Transistor Labs
#include "PluginEditor.h"
#include "BinaryData.h"
#include "Layout.h"

using namespace juce;

namespace
{
    Image loadImg (const void* data, int size) { return ImageCache::getFromMemory (data, size); }
    // the panel's printed lettering (Roboto Condensed Bold, embedded) for everything the plugin draws itself
    Typeface::Ptr printTypeface()
    {
        static Typeface::Ptr tf = Typeface::createSystemTypefaceFor (BinaryData::RobotoCondensedBold_ttf, BinaryData::RobotoCondensedBold_ttfSize);
        return tf;
    }
    Font printFont (float h, bool italic = false)
    {
        if (italic) return Font (FontOptions().withHeight (h).withStyle ("Bold Italic"));
        return Font (FontOptions (printTypeface()).withHeight (h));
    }
    double nowMs() { return Time::getMillisecondCounterHiRes(); }
}

// ================================================================ knob / fader drawing
void ui::KnobLook::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider&)
{
    const auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float side = jmin (b.getWidth(), b.getHeight());
    const auto sq = b.withSizeKeepingCentre (side, side);
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (knob, sq, RectanglePlacement::stretchToFit);
    // the pointer is drawn, not photographed, so light and shadow stay put while it turns
    const float R = 0.403f * side;
    const auto c = sq.getCentre();
    const float a = a0 + pos * (a1 - a0);
    const Point<float> p0 (c.x + 0.40f * R * std::sin (a), c.y - 0.40f * R * std::cos (a));
    const Point<float> p1 (c.x + 0.90f * R * std::sin (a), c.y - 0.90f * R * std::cos (a));
    g.setColour (Colour (0xff96342c));
    g.drawLine ({ p0, p1 }, 0.11f * R);
    g.setColour (Colour (0xffc45446));
    g.drawLine ({ p0, p1 }, 0.05f * R);
}

void ui::KnobLook::drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider&)
{
    juce::ignoreUnused (y, h);
    const float cw = (float) cap.getWidth(), ch = (float) cap.getHeight();
    const float cx = (float) x + (float) w * 0.5f;
    g.drawImage (cap, Rectangle<float> (cx - cw * 0.5f, pos - ch * 0.5f, cw, ch), RectanglePlacement::stretchToFit);
}

// ================================================================ keys
void ui::LitKey::paintButton (Graphics& g, bool, bool isDown)
{
    if (getToggleState() || isDown)
        g.drawImage (litImage, getLocalBounds().toFloat(), RectanglePlacement::stretchToFit);
}

// ================================================================ LED step grid
bool ui::StepGrid::cellAt (Point<float> p, int& col, int& row) const
{
    const float cw = (float) getWidth() / 16.0f, ch = ((float) getHeight() - 16.0f) / 6.0f;
    col = (int) std::floor (p.x / cw);
    row = (int) std::floor ((p.y - 8.0f) / ch);
    return col >= 0 && col < 16 && row >= 0 && row < 6;
}

void ui::StepGrid::paint (Graphics& g)
{
    const float cw = (float) getWidth() / 16.0f, ch = ((float) getHeight() - 16.0f) / 6.0f;
    const int pat = proc.currentPattern();
    const int play = proc.playingStep();
    const float rr = jmin (cw, ch) * 0.27f;
    // divider lines every 4 steps (beat reference), drawn under the LEDs
    for (int k = 4; k < 16; k += 4)
    {
        const float x = cw * (float) k, top = 6.0f, bot = (float) getHeight() - 6.0f;
        g.setColour (Colours::black.withAlpha (0.85f));
        g.drawLine (x, top, x, bot, 4.0f);
        g.setColour (Colour (0xffd95947).withAlpha (0.55f));
        g.drawLine (x, top, x, bot, 1.2f);
    }
    for (int r = 0; r < 6; ++r)
        for (int c = 0; c < 16; ++c)
        {
            const float x = cw * ((float) c + 0.5f), y = 8.0f + ch * ((float) r + 0.5f);
            if (proc.getStep (pat, r, c))
            {
                const float gr = rr * 2.3f;
                ColourGradient glow (Colour (0x78ff2814), x, y, Colour (0x00ff2814), x + gr, y, true);
                g.setGradientFill (glow);
                g.fillEllipse (x - gr, y - gr * 0.85f, 2 * gr, 1.7f * gr);
                g.setColour (Colour (c == play ? 0xffffa080 : 0xffff4630));
                g.fillEllipse (x - rr, y - rr, 2 * rr, 2 * rr);
                g.setColour (Colour (0xffffbea0));
                g.fillEllipse (x - rr * 0.45f, y - rr * 0.45f, rr * 0.9f, rr * 0.9f);
            }
            else
            {
                g.setColour (Colour (c == play ? 0xff7a1a12 : 0xff46100c));
                g.fillEllipse (x - rr, y - rr, 2 * rr, 2 * rr);
            }
        }
    // smoked glass sheen
    g.setColour (Colours::white.withAlpha (0.035f));
    Path sheen; sheen.addQuadrilateral (0, 0, 260, 0, 150, (float) getHeight(), 0, (float) getHeight());
    g.fillPath (sheen);
}

void ui::StepGrid::mouseDown (const MouseEvent& e)
{
    int c, r;
    if (! cellAt (e.position, c, r)) return;
    paintValue = ! proc.getStep (proc.currentPattern(), r, c);
    proc.setStep (r, c, paintValue);
    lastC = c; lastR = r;
    repaint();
}

void ui::StepGrid::mouseDrag (const MouseEvent& e)
{
    int c, r;
    if (! cellAt (e.position, c, r) || (c == lastC && r == lastR)) return;
    proc.setStep (r, c, paintValue);
    lastC = c; lastR = r;
    repaint();
}

// ================================================================ pattern keys
void ui::PatternKeys::paint (Graphics& g)
{
    const int playing = proc.currentPattern();
    const int next = proc.nextPattern();
    const bool blinkOn = ((int) (nowMs() / 260.0) % 2) == 0;
    g.setFont (printFont (16.0f));
    for (int i = 0; i < 16; ++i)
    {
        const auto c = centres[(size_t) i];
        if (i == playing)
            g.drawImage (litImage, Rectangle<float> (Layout::patKeyW, Layout::patKeyH).withCentre (c), RectanglePlacement::stretchToFit);
        const auto nr = Rectangle<float> (40.0f, 18.0f).withCentre ({ c.x, c.y + Layout::patternNumberDy });
        if (i == next && i != playing && blinkOn)
        {
            const Colour yellow (0xffffd640);
            for (float r : { 3.0f, 1.5f })
            {
                g.setColour (yellow.withAlpha (0.22f));
                g.drawText (String (i + 1), nr.translated (r, 0), Justification::centred);
                g.drawText (String (i + 1), nr.translated (-r, 0), Justification::centred);
                g.drawText (String (i + 1), nr.translated (0, r), Justification::centred);
                g.drawText (String (i + 1), nr.translated (0, -r), Justification::centred);
            }
            g.setColour (yellow);
        }
        else
            g.setColour (print);
        g.drawText (String (i + 1), nr, Justification::centred);
    }
}

void ui::PatternKeys::mouseDown (const MouseEvent& e)
{
    for (int i = 0; i < 16; ++i)
        if (Rectangle<float> (Layout::patKeyW - 4.0f, Layout::patKeyH - 4.0f).withCentre (centres[(size_t) i]).contains (e.position))
        {
            proc.patternClick (i);
            repaint();
            return;
        }
}

// ================================================================ pads (Tom 1, Cymbal, Snare, Tom 2 - like the original)
int ui::PadArea::padAt (Point<float> p) const
{
    const auto o = getPosition().toFloat();
    for (int i = 0; i < 4; ++i)
        if ((p + o).getDistanceFrom (Layout::padCentre[i]) < Layout::padRadius[i]) return i;
    return -1;
}

bool ui::PadArea::hitTest (int x, int y) { return padAt ({ (float) x, (float) y }) >= 0; }

void ui::PadArea::mouseDown (const MouseEvent& e)
{
    const int i = padAt (e.position);
    if (i < 0) return;
    const int voice[] = { syn::T1, syn::OH, syn::SD, syn::T2 };
    // harder hit towards the centre, like the piezo pads
    const auto o = getPosition().toFloat();
    const float d = (e.position + o).getDistanceFrom (Layout::padCentre[i]) / Layout::padRadius[i];
    proc.auditionVoice (e.mods.isShiftDown() && i == 1 ? syn::CH : voice[i], jlimit (0.4f, 1.0f, 1.0f - 0.6f * d));
}

// ================================================================ PRINT: drag the pattern / chain into the DAW as a MIDI clip
ui::PrintKey::~PrintKey()
{
    for (auto& f : made) f.deleteFile();
}

void ui::PrintKey::paint (Graphics& g)
{
    if (down) g.drawImage (litImage, getLocalBounds().toFloat(), RectanglePlacement::stretchToFit);
}

void ui::PrintKey::mouseDown (const MouseEvent&) { down = true; repaint(); }
void ui::PrintKey::mouseUp (const MouseEvent&) { down = false; dragging = false; repaint(); }

void ui::PrintKey::mouseDrag (const MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 4) return;
    dragging = true;
    int bars = 1;
    auto midi = proc.makeMidiClip (bars);
    auto dir = File::getSpecialLocation (File::tempDirectory).getChildFile ("SYNSONICS");
    dir.createDirectory();
    const String name = proc.chainMode() && proc.getChain().size() > 0 ? "SYNSONICS Chain" : "SYNSONICS P" + String (proc.currentPattern() + 1);
    auto f = dir.getChildFile (name + ".mid");
    f.deleteFile();
    {
        FileOutputStream out (f);
        if (out.openedOk()) midi.writeTo (out, 1);
    }
    made.addIfNotAlreadyThere (f);
    DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this,
        [safe = Component::SafePointer<PrintKey> (this)]
        {
            if (safe != nullptr) { safe->down = false; safe->dragging = false; safe->repaint(); safe->startTimer (30000); }
        });
}

void ui::PrintKey::timerCallback()
{
    // the DAW has copied the clip by now: don't leave files behind
    stopTimer();
    for (auto& f : made) f.deleteFile();
    made.clear();
}

// ================================================================ About window
void ui::TipsToggle::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1.5f);
    g.setColour (Colour (0xff1a1a1d));
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (print.withAlpha (on ? 1.0f : 0.6f));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.5f);
    const auto led = Rectangle<float> (14.0f, 14.0f).withCentre ({ r.getX() + r.getHeight() * 0.62f, r.getCentreY() });
    if (on)
    {
        g.setColour (Colour (0xffff5a3c).withAlpha (0.35f)); g.fillEllipse (led.expanded (5.0f));
        g.setColour (Colour (0xffff7a55)); g.fillEllipse (led);
        g.setColour (Colours::white.withAlpha (0.6f)); g.fillEllipse (led.reduced (4.0f).translated (-1.5f, -1.5f));
    }
    else
    {
        g.setColour (Colour (0xff3a1612)); g.fillEllipse (led);
        g.setColour (Colours::black.withAlpha (0.6f)); g.drawEllipse (led, 1.0f);
    }
    g.setColour (on ? Colour (0xffe8e8e4) : Colour (0xff9a9a96));
    g.setFont (printFont (19.0f));
    g.drawText (String ("HOVER INFO TAGS:  ") + (on ? "ON" : "OFF"), r.withTrimmedLeft (r.getHeight() * 1.1f).withTrimmedRight (14.0f),
                Justification::centred);
}

ui::AboutOverlay::AboutOverlay()
{
    addAndMakeVisible (tips);
    for (auto* b : { &store, &mail })
    {
        b->setFont (printFont (22.0f), false, Justification::centred);
        b->setColour (HyperlinkButton::textColourId, print);
        addAndMakeVisible (b);
    }
}

void ui::AboutOverlay::resized()
{
    card = getLocalBounds().toFloat().withSizeKeepingCentre (760.0f, 440.0f);
    tips.setBounds (Rectangle<float> (300.0f, 38.0f).withCentre ({ card.getCentreX(), card.getY() + 362.0f }).toNearestInt());
    store.setBounds (card.withTrimmedTop (262).withHeight (30).reduced (120, 0).toNearestInt());
    mail.setBounds (card.withTrimmedTop (296).withHeight (30).reduced (120, 0).toNearestInt());
}

void ui::AboutOverlay::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.72f));
    ColourGradient bg (Colour (0xff26262a), card.getX(), card.getY(), Colour (0xff121214), card.getX(), card.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (card, 14.0f);
    for (int i = 6; i > 0; --i)
    {
        g.setColour (print.withAlpha (0.05f * (float) i));
        g.drawRoundedRectangle (card.expanded ((float) (7 - i)), 14.0f + (float) (7 - i), 1.0f);
    }
    g.setColour (print);
    g.drawRoundedRectangle (card.reduced (10.0f), 9.0f, 1.5f);

    // Transistor Labs hexagon mark
    const auto hc = Point<float> (card.getCentreX(), card.getY() + 62.0f);
    Path hex;
    for (int i = 0; i < 6; ++i)
    {
        const float a = MathConstants<float>::pi / 6.0f + (float) i * MathConstants<float>::pi / 3.0f;
        const Point<float> p (hc.x + 26.0f * std::cos (a), hc.y + 26.0f * std::sin (a));
        if (i == 0) hex.startNewSubPath (p); else hex.lineTo (p);
    }
    hex.closeSubPath();
    g.strokePath (hex, PathStrokeType (2.5f));
    g.setFont (printFont (20.0f));
    g.drawText ("TR", Rectangle<float> (60, 30).withCentre (hc), Justification::centred);

    g.setFont (printFont (64.0f, true));
    g.drawText ("SYNSONICS", card.withTrimmedTop (98).withHeight (70), Justification::centred);
    g.setColour (Colour (0xffd8d8d4));
    g.setFont (printFont (22.0f));
    g.drawText ("by TRANSISTOR LABS   -   version " + String (JucePlugin_VersionString), card.withTrimmedTop (172).withHeight (28), Justification::centred);
    g.setColour (Colour (0xff9a9a96));
    g.setFont (printFont (17.0f));
    g.drawText ("Modelled on the 1981 Mattel Synsonics Drums, fitted to recordings of the original hardware",
                card.withTrimmedTop (210).withHeight (24), Justification::centred);
    g.setFont (printFont (14.0f));
    g.drawText ("click anywhere else to close", card.withTrimmedTop (396).withHeight (22), Justification::centred);
}

// ================================================================ panel
PanelView::PanelView (SynsonicsProcessor& p)
    : proc (p),
      panel (loadImg (BinaryData::panel_png, BinaryData::panel_pngSize)),
      keyLit (loadImg (BinaryData::key_lit_png, BinaryData::key_lit_pngSize)),
      look (loadImg (BinaryData::knob_png, BinaryData::knob_pngSize)),
      grid (p), patKeys (p, keyLit), pads (p), printKey (p, keyLit)
{
    look.cap = loadImg (BinaryData::fader_cap_png, BinaryData::fader_cap_pngSize);
    setSize ((int) Layout::panelW, (int) Layout::panelH);

    const char* vn[] = { "Bass Drum", "Snare", "Closed Cym", "Open Cym", "Tom 1", "Tom 2" };
    for (int v = 0; v < syn::NumVoices; ++v)
    {
        const String k = SynsonicsProcessor::voiceKey (v);
        const bool cym = (v == syn::CH || v == syn::OH);
        addKnob (k + "_lvl", Layout::level[v], String (vn[v]) + " level");
        addKnob (k + "_tune", Layout::tune[v], String (vn[v]) + (cym ? " tone" : " tune"));
        addKnob (k + "_dec", Layout::decay[v], String (vn[v]) + " decay");
        addKnob (k + "_pan", Layout::pan[v], String (vn[v]) + " pan");
        const float kw = Layout::msKeyW, kh = Layout::msKeyH;   // same Mute / Solo keys in every channel
        auto* m = addKey ("M", Layout::mute[v], kw, kh, String (vn[v]) + " mute");
        auto* s = addKey ("S", Layout::solo[v], kw, kh, String (vn[v]) + " solo");
        m->setClickingTogglesState (true); s->setClickingTogglesState (true);
        keyAtt.add (new AudioProcessorValueTreeState::ButtonAttachment (proc.apvts, k + "_mute", *m));
        keyAtt.add (new AudioProcessorValueTreeState::ButtonAttachment (proc.apvts, k + "_solo", *s));
    }
    addKnob ("sd_att", Layout::sdAttack, "Snare attack (turn up for a reverse-style swell)");
    addKnob ("oh_att", Layout::ohAttack, "Open cymbal attack (turn up for a reverse-style swell)");

    auto* seq = addKey ("SEQ", Layout::topKeys[0], Layout::topKeyW, Layout::topKeyH, "Sequencer on / off");
    auto* chn = addKey ("CHAIN", Layout::topKeys[1], Layout::topKeyW, Layout::topKeyH, "Chain mode: pattern keys add patterns to the chain");
    seq->setClickingTogglesState (true); chn->setClickingTogglesState (true);
    keyAtt.add (new AudioProcessorValueTreeState::ButtonAttachment (proc.apvts, "seq_on", *seq));
    keyAtt.add (new AudioProcessorValueTreeState::ButtonAttachment (proc.apvts, "chain_on", *chn));
    addKey ("DEL", Layout::topKeys[2], Layout::topKeyW, Layout::topKeyH, "Remove the last pattern from the chain")->onClick = [this] { proc.chainDelete(); };
    addKey ("CLR CH", Layout::topKeys[3], Layout::topKeyW, Layout::topKeyH, "Empty the chain")->onClick = [this] { proc.chainClear(); };
    addKey ("COPY", Layout::topKeys[6], Layout::topKeyW, Layout::topKeyH, "Copy the steps of the current pattern")->onClick = [this] { proc.copyPattern(); };
    addKey ("PASTE", Layout::topKeys[7], Layout::topKeyW, Layout::topKeyH, "Paste the copied steps into the current pattern (replaces its steps)")->onClick = [this] { if (proc.pastePattern()) grid.repaint(); };
    addKey ("CLEAR", Layout::topKeys[5], Layout::topKeyW, Layout::topKeyH, "Clear the steps of the current pattern")->onClick = [this] { proc.clearPattern(); grid.repaint(); };

    printKey.setBounds (Rectangle<float> (Layout::topKeyW, Layout::topKeyH).withCentre (Layout::topKeys[4]).toNearestInt());
    printKey.setTooltip ("PRINT: drag this key into your DAW to drop the pattern (or the whole chain in CHAIN mode) as a MIDI clip");
    addAndMakeVisible (printKey);

    fader.setSliderStyle (Slider::LinearVertical);
    fader.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    fader.setLookAndFeel (&look);
    fader.setBounds (Rectangle<float> (Layout::faderX - 34.0f, Layout::faderTop - 40.0f, 68.0f, Layout::faderBottom - Layout::faderTop + 80.0f).toNearestInt());
    fader.setTooltip ("Output level");
    faderAtt = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "out_gain", fader);
    fader.setPopupDisplayEnabled (true, false, this);
    addAndMakeVisible (fader);

    grid.setBounds (Layout::stepWindow.toNearestInt());
    addAndMakeVisible (grid);

    const auto kb = Rectangle<float>::leftTopRightBottom (Layout::patKeys[0].x - 34, Layout::patKeys[0].y - 34, Layout::patKeys[15].x + 34, Layout::patKeys[15].y + Layout::patternNumberDy + 12);
    patKeys.setBounds (kb.toNearestInt());
    for (auto c : Layout::patKeys) patKeys.centres.push_back (c - patKeys.getPosition().toFloat());
    patKeys.setTooltip ("Patterns 1-16. Lit = playing, yellow flashing number = next. CHAIN on: click to add to the chain");
    addAndMakeVisible (patKeys);

    pads.setBounds (0, 0, (int) Layout::padAreaW, (int) Layout::padAreaH);
    pads.setTooltip ("Pads: Tom 1, Cymbal (shift-click = closed), Snare, Tom 2");
    addAndMakeVisible (pads);

    aboutSpot.setBounds (Layout::aboutHotspot.toNearestInt());
    aboutSpot.setTooltip ("About SYNSONICS");
    aboutSpot.onClick = [this] { about.setVisible (true); about.toFront (false); };
    addAndMakeVisible (aboutSpot);

    about.setBounds (getLocalBounds());
    addChildComponent (about);
    about.tips.onChange = [this] (bool on) { if (onTipsChanged) onTipsChanged (on); };
    setTips (proc.showTips.load());

    for (int v = 0; v < syn::NumVoices; ++v) seenTrig[v] = proc.triggerCount (v);
}

PanelView::~PanelView()
{
    for (auto* k : knobs) k->setLookAndFeel (nullptr);
    fader.setLookAndFeel (nullptr);
}

void PanelView::setTips (bool on)
{
    about.tips.setOn (on);
    for (auto* k : knobs) k->setPopupDisplayEnabled (true, on, this);   // value bubble: always while dragging, on hover only if on
    fader.setPopupDisplayEnabled (true, on, this);
}

void PanelView::addKnob (const String& id, Point<float> c, const String& tip)
{
    auto* s = knobs.add (new Slider (Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox));
    s->setLookAndFeel (&look);
    s->setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    s->setBounds (Rectangle<float> (Layout::knobSize, Layout::knobSize).withCentre (c).toNearestInt());
    s->setTooltip (tip);
    s->setPopupDisplayEnabled (true, false, this);
    s->setMouseDragSensitivity (220);
    knobAtt.add (new AudioProcessorValueTreeState::SliderAttachment (proc.apvts, id, *s));
    addAndMakeVisible (s);
}

ui::LitKey* PanelView::addKey (const String& name, Point<float> c, float w, float h, const String& tip)
{
    auto* k = keys.add (new ui::LitKey (name, keyLit));
    k->setBounds (Rectangle<float> (w, h).withCentre (c).toNearestInt());
    k->setTooltip (tip);
    addAndMakeVisible (k);
    return k;
}

void PanelView::paint (Graphics& g)
{
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImageAt (panel, 0, 0);
}

void PanelView::paintOverChildren (Graphics& g)
{
    // pad LEDs light when their voice plays; the centre LED is a general activity light
    const double t = nowMs();
    auto glow = [&g] (Point<float> c)
    {
        if (c.x < 0) return;
        ColourGradient gr (Colour (0xb0ff3018), c.x, c.y, Colour (0x00ff3018), c.x + 16.0f, c.y, true);
        g.setGradientFill (gr);
        g.fillEllipse (c.x - 16, c.y - 16, 32, 32);
        g.setColour (Colour (0xffff5a3c));
        g.fillEllipse (c.x - 5, c.y - 5, 10, 10);
        g.setColour (Colour (0xffffc8b0));
        g.fillEllipse (c.x - 2.2f, c.y - 2.2f, 4.4f, 4.4f);
    };
    bool any = false;
    for (auto f : flashUntil) any |= f > t;
    if (any) glow (Layout::led_activity);
    if (flashUntil[syn::SD] > t) for (auto c : Layout::led_sd) glow (c);
    if (flashUntil[syn::CH] > t || flashUntil[syn::OH] > t) for (auto c : Layout::led_cy) glow (c);
    if (flashUntil[syn::T1] > t) for (auto c : Layout::led_t1) glow (c);
    if (flashUntil[syn::T2] > t) for (auto c : Layout::led_t2) glow (c);

    g.setColour (ui::print);
    g.setFont (printFont (17.0f));
    g.drawText ("v" + String (JucePlugin_VersionString), Rectangle<float> (90, 22).withCentre (Layout::versionAt), Justification::centred);
}

void PanelView::tick()
{
    const double t = nowMs();
    bool ledsChanged = false;
    for (int v = 0; v < syn::NumVoices; ++v)
    {
        const auto c = proc.triggerCount (v);
        if (c != seenTrig[v]) { seenTrig[v] = c; flashUntil[v] = t + 110.0; ledsChanged = true; }
        if (flashUntil[v] > 0 && flashUntil[v] < t) { flashUntil[v] = 0; ledsChanged = true; }
    }
    if (ledsChanged) repaint (0, 40, 700, 520);
    grid.repaint();
    patKeys.repaint();
}

// ================================================================ editor
SynsonicsEditor::SynsonicsEditor (SynsonicsProcessor& p)
    : AudioProcessorEditor (&p), synProc (p), view (p)
{
    addAndMakeVisible (view);
    view.onTipsChanged = [this, &p] (bool on) { p.showTips.store (on); view.setTips (on); applyTips (on); };
    applyTips (p.showTips.load());
    setResizable (true, true);
    const double ratio = Layout::panelW / Layout::panelH;
    getConstrainer()->setFixedAspectRatio (ratio);
    setResizeLimits ((int) (Layout::panelW * 0.4f), (int) (Layout::panelH * 0.4f), (int) Layout::panelW, (int) Layout::panelH);
    setSize ((int) (Layout::panelW * 0.65f), (int) (Layout::panelH * 0.65f));
    startTimerHz (30);
}

SynsonicsEditor::~SynsonicsEditor() { stopTimer(); }

void SynsonicsEditor::timerCallback()
{
    view.tick();
    const bool on = synProc.showTips.load();                 // follow a project / preset load
    if (on != (tooltips != nullptr)) { view.setTips (on); applyTips (on); }
}

void SynsonicsEditor::applyTips (bool on)
{
    if (on && tooltips == nullptr) tooltips = std::make_unique<TooltipWindow> (this, 600);
    if (! on) tooltips.reset();
}

void SynsonicsEditor::resized()
{
    const float s = (float) getWidth() / Layout::panelW;
    view.setTransform (AffineTransform::scale (s));
    view.setBounds (0, 0, (int) Layout::panelW, (int) Layout::panelH);
}

juce::AudioProcessorEditor* SynsonicsProcessor::createEditor() { return new SynsonicsEditor (*this); }
