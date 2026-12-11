// SYNSONICS - Transistor Labs
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

namespace ui
{
const juce::Colour print { 0xffe27c6c };      // red-orange printed colour of the panel

class KnobLook : public juce::LookAndFeel_V4
{
public:
    explicit KnobLook (juce::Image k) : knob (std::move (k)) {}
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Image knob, cap;
};

// a key printed on the panel: draws only the lit state on top of the artwork
class LitKey : public juce::Button
{
public:
    LitKey (const juce::String& name, juce::Image lit) : juce::Button (name), litImage (std::move (lit)) {}
    void paintButton (juce::Graphics&, bool, bool isDown) override;
    juce::Image litImage;
};

class StepGrid : public juce::Component
{
public:
    explicit StepGrid (SynsonicsProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
private:
    bool cellAt (juce::Point<float>, int& col, int& row) const;
    SynsonicsProcessor& proc;
    bool paintValue = true;
    int lastC = -1, lastR = -1;
};

class PatternKeys : public juce::Component, public juce::SettableTooltipClient
{
public:
    PatternKeys (SynsonicsProcessor& p, juce::Image lit) : proc (p), litImage (std::move (lit)) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    std::vector<juce::Point<float>> centres;   // local
private:
    SynsonicsProcessor& proc;
    juce::Image litImage;
};

class PadArea : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PadArea (SynsonicsProcessor& p) : proc (p) {}
    bool hitTest (int x, int y) override;
    void mouseDown (const juce::MouseEvent&) override;
private:
    int padAt (juce::Point<float>) const;
    SynsonicsProcessor& proc;
};

class PrintKey : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    PrintKey (SynsonicsProcessor& p, juce::Image lit) : proc (p), litImage (std::move (lit)) {}
    ~PrintKey() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    void timerCallback() override;
    SynsonicsProcessor& proc;
    juce::Image litImage;
    bool down = false, dragging = false;
    juce::Array<juce::File> made;
};

class TipsToggle : public juce::Component
{
public:
    std::function<void (bool)> onChange;
    void setOn (bool b) { on = b; repaint(); }
    bool isOn() const { return on; }
    TipsToggle() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override { if (e.mouseWasClicked()) { setOn (! on); if (onChange) onChange (on); } }
private:
    bool on = false;
};

class AboutOverlay : public juce::Component
{
public:
    AboutOverlay();
    TipsToggle tips;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
private:
    juce::HyperlinkButton store { "ticcoross.gumroad.com", juce::URL ("https://ticcoross.gumroad.com/") };
    juce::HyperlinkButton mail { "ticcoross@gmail.com", juce::URL ("mailto:ticcoross@gmail.com") };
    juce::Rectangle<float> card;
};

class Hotspot : public juce::Component, public juce::SettableTooltipClient
{
public:
    std::function<void()> onClick;
    Hotspot() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void mouseUp (const juce::MouseEvent& e) override { if (e.mouseWasClicked() && onClick) onClick(); }
};
} // namespace ui

class PanelView : public juce::Component
{
public:
    explicit PanelView (SynsonicsProcessor&);
    ~PanelView() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void tick();
    void setTips (bool on);                               // hover info tags + value pop-ups on hover
    std::function<void (bool)> onTipsChanged;

private:
    SynsonicsProcessor& proc;
    juce::Image panel, keyLit;
    ui::KnobLook look;

    juce::OwnedArray<juce::Slider> knobs;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> knobAtt;
    juce::OwnedArray<ui::LitKey> keys;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::ButtonAttachment> keyAtt;
    juce::Slider fader;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> faderAtt;

    ui::StepGrid grid;
    ui::PatternKeys patKeys;
    ui::PadArea pads;
    ui::PrintKey printKey;
    ui::Hotspot aboutSpot;
    ui::AboutOverlay about;

    uint32_t seenTrig[syn::NumVoices] {};
    double flashUntil[syn::NumVoices] {};

    void addKnob (const juce::String& id, juce::Point<float> c, const juce::String& tip);
    ui::LitKey* addKey (const juce::String& name, juce::Point<float> c, float w, float h, const juce::String& tip);
};

class SynsonicsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SynsonicsEditor (SynsonicsProcessor&);
    ~SynsonicsEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
private:
    void timerCallback() override;
    SynsonicsProcessor& synProc;
    PanelView view;
    std::unique_ptr<juce::TooltipWindow> tooltips;       // only while hover info tags are on
    void applyTips (bool on);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynsonicsEditor)
};
