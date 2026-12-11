// Offline test for SYNSONICS: sequencer, chain, MIDI, state, and an editor snapshot.
#include <juce_gui_extra/juce_gui_extra.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/Layout.h"
static const float Layout_W = Layout::panelW, Layout_H = Layout::panelH;
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

struct FakeHead : juce::AudioPlayHead
{
    double ppq = 0, bpm = 120; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setIsPlaying (playing); p.setPpqPosition (ppq); p.setBpm (bpm);
        p.setTimeSignature (TimeSignature { 4, 4 }); return p;
    }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    std::unique_ptr<SynsonicsProcessor> p (dynamic_cast<SynsonicsProcessor*> (createPluginFilter()));
    const double sr = 48000; const int bs = 480;
    p->prepareToPlay (sr, bs);
    FakeHead head; p->setPlayHead (&head);

    // pattern 1: BD 1,9  SD 5,13  CH every 8th
    for (int s : { 0, 8 }) p->setStep (0, s, true);
    for (int s : { 4, 12 }) p->setStep (1, s, true);
    for (int s = 0; s < 16; s += 2) p->setStep (2, s, true);
    p->patternClick (1);                 // stopped -> switch now
    p->setStep (4, 0, true); p->setStep (5, 8, true);   // pattern 2: toms
    p->patternClick (0);

    juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
    auto runBars = [&] (int bars, juce::AudioBuffer<float>* rec)
    {
        const int blocks = (int) (bars * 4 * 60.0 / head.bpm * sr / bs);
        for (int b = 0; b < blocks; ++b)
        {
            midi.clear();
            p->processBlock (buf, midi);
            if (rec) { const int at = rec->getNumSamples(); rec->setSize (2, at + bs, true); for (int c = 0; c < 2; ++c) rec->copyFrom (c, at, buf, c, 0, bs); }
            head.ppq += bs / sr * head.bpm / 60.0;
        }
    };
    auto counts = [&] { juce::String s; for (int v = 0; v < 6; ++v) s << (int) p->triggerCount (v) << " "; return s; };

    juce::AudioBuffer<float> rec (2, 0);
    runBars (1, &rec);
    std::printf ("bar 1 pattern %d triggers BD SD CH OH T1 T2: %s (expect 2 2 8 0 0 0)\n", p->currentPattern() + 1, counts().toRawUTF8());
    p->patternClick (1);
    std::printf ("queued while playing -> status: %s\n", p->statusText().toRawUTF8());
    runBars (1, &rec);
    std::printf ("after bar 2 pattern %d, triggers: %s (pattern 2 starts on bar 3)\n", p->currentPattern() + 1, counts().toRawUTF8());
    runBars (1, &rec);
    std::printf ("after bar 3 pattern %d, triggers: %s (expect T1 1, T2 1)\n", p->currentPattern() + 1, counts().toRawUTF8());

    // chain 1 1 2
    p->apvts.getParameter ("chain_on")->setValueNotifyingHost (1.0f);
    p->patternClick (0); p->patternClick (0); p->patternClick (1);
    head.playing = false; runBars (1, nullptr); head.playing = true; head.ppq = 16.0;
    juce::String order;
    for (int b = 0; b < 6; ++b) { runBars (1, &rec); order << (p->currentPattern() + 1) << " "; }
    std::printf ("chain 1 1 2 played: %s (expect 1 1 2 1 1 2)   status: %s\n", order.toRawUTF8(), p->statusText().toRawUTF8());

    // MIDI notes (GM map)
    const auto before = counts();
    head.playing = false;
    midi.clear(); midi.addEvent (juce::MidiMessage::noteOn (10, 36, (juce::uint8) 120), 10); midi.addEvent (juce::MidiMessage::noteOn (10, 46, (juce::uint8) 90), 20);
    p->processBlock (buf, midi);
    std::printf ("MIDI 36+46 -> %s (was %s)\n", counts().toRawUTF8(), before.toRawUTF8());

    // COPY / PASTE + new decay defaults (fresh instance, transport stopped)
    {
        std::unique_ptr<SynsonicsProcessor> c (dynamic_cast<SynsonicsProcessor*> (createPluginFilter()));
        const bool emptyPaste = c->pastePattern();
        c->setStep (0, 0, true); c->setStep (2, 6, true); c->setStep (5, 15, true);
        c->copyPattern(); c->patternClick (4); const bool was = c->getStep (4, 0, 0);
        c->pastePattern();
        const bool same = c->getStep (4, 0, 0) && c->getStep (4, 2, 6) && c->getStep (4, 5, 15) && ! c->getStep (4, 1, 0);
        const bool tipsDefault = c->showTips.load();
        c->showTips.store (true); juce::MemoryBlock tb; c->getStateInformation (tb);
        std::unique_ptr<SynsonicsProcessor> c2 (dynamic_cast<SynsonicsProcessor*> (createPluginFilter()));
        c2->setStateInformation (tb.getData(), (int) tb.getSize());
        std::printf ("hover info tags: default %s, saved+restored %s\n", tipsDefault ? "ON (WRONG)" : "off", c2->showTips.load() ? "on" : "LOST");
        std::printf ("copy/paste: empty paste %s, pattern 5 before %d, after copy of 1 %s | CH decay %.7f OH decay %.7f\n",
                     emptyPaste ? "WRONG" : "ignored", (int) was, same ? "identical" : "DIFFERENT",
                     c->apvts.getRawParameterValue ("ch_dec")->load(), c->apvts.getRawParameterValue ("oh_dec")->load());
    }

    // state round trip
    juce::MemoryBlock mb; p->getStateInformation (mb);
    std::unique_ptr<SynsonicsProcessor> q (dynamic_cast<SynsonicsProcessor*> (createPluginFilter()));
    q->setStateInformation (mb.getData(), (int) mb.getSize());
    std::printf ("state restore: chain %s, pattern2 T1 step1=%d, BD decay %.0f, SD level %.0f\n",
                 q->getChain().size() == 3 ? "ok" : "BAD", (int) q->getStep (1, 4, 0),
                 q->apvts.getRawParameterValue ("bd_dec")->load(), q->apvts.getRawParameterValue ("sd_lvl")->load());

    // midi clip
    int bars = 0; auto mf = p->makeMidiClip (bars);
    std::printf ("MIDI clip: %d bars, %d events\n", bars, mf.getTrack (0)->getNumEvents());

    // audio file of the run
    if (auto out = juce::File (argc > 1 ? argv[1] : "seq_test.wav"); true)
    {
        out.deleteFile(); juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (out), sr, 2, 24, {}, 0));
        w->writeFromAudioSampleBuffer (rec, 0, rec.getNumSamples());
    }
    std::printf ("peak %.2f\n", rec.getMagnitude (0, rec.getNumSamples()));

    // manual screenshot mode: a groove on pattern 1, full size
    if (argc > 3 && juce::String (argv[3]) == "manual")
    {
        p->apvts.getParameter ("chain_on")->setValueNotifyingHost (0.0f);
        p->patternClick (0);
        p->clearPattern();
        for (int s : { 0, 6, 8, 11 }) p->setStep (0, s, true);
        for (int s : { 4, 12 }) p->setStep (1, s, true);
        for (int s = 0; s < 16; s += 2) p->setStep (2, s, true);
        p->setStep (2, 14, false); p->setStep (3, 14, true);
        p->setStep (4, 13, true); p->setStep (5, 15, true);
        p->patternClick (1); p->patternClick (0);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        ed->setSize ((int) Layout_W, (int) Layout_H);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (argv[2]); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
        std::printf ("manual snapshot %dx%d\n", img.getWidth(), img.getHeight());

        // extra manual shots: <out>_chain.png (chain 1 1 2 playing, next pattern flashing) and <out>_about.png
        auto save = [&] (const juce::Image& im, const juce::String& suffix)
        {
            juce::File g (f.getParentDirectory().getChildFile (f.getFileNameWithoutExtension() + suffix + ".png"));
            g.deleteFile(); juce::FileOutputStream o (g); juce::PNGImageFormat pf; pf.writeImageToStream (im, o);
            std::printf ("manual shot %s\n", g.getFileName().toRawUTF8());
        };
        head.playing = false; midi.clear(); p->processBlock (buf, midi);
        p->patternClick (1); p->clearPattern();
        for (int s : { 0, 3, 6, 8, 10, 12 }) p->setStep (0, s, true);
        for (int s : { 4, 12 }) p->setStep (1, s, true);
        for (int s = 0; s < 16; s += 2) p->setStep (2, s, true);
        for (int s : { 13, 14 }) p->setStep (4, s, true);
        p->setStep (5, 15, true);
        p->patternClick (0);
        p->apvts.getParameter ("chain_on")->setValueNotifyingHost (1.0f);
        p->chainClear();
        for (int i : { 0, 0, 1 }) p->patternClick (i);
        head.playing = true; head.ppq = 0;
        runBars (1, nullptr);                                   // into the 2nd chain slot (pattern 1, next: 2)
        const int blocks = (int) (0.4 * 4 * 60.0 / head.bpm * sr / bs);
        for (int b = 0; b < blocks; ++b) { midi.clear(); p->processBlock (buf, midi); head.ppq += bs / sr * head.bpm / 60.0; }
        std::unique_ptr<juce::AudioProcessorEditor> ed2 (p->createEditor());
        ed2->setSize ((int) Layout_W, (int) Layout_H);
        while (((int) (juce::Time::getMillisecondCounterHiRes() / 260.0) % 2) != 0
               || std::fmod (juce::Time::getMillisecondCounterHiRes(), 260.0) > 150.0)
            juce::Thread::sleep (5);
        save (ed2->createComponentSnapshot (ed2->getLocalBounds(), true, 1.0f), "_chain");
        std::function<void (juce::Component&)> showAbout = [&] (juce::Component& c)
        {
            for (auto* ch : c.getChildren())
            {
                if (dynamic_cast<ui::AboutOverlay*> (ch) != nullptr) { ch->setVisible (true); ch->toFront (false); }
                showAbout (*ch);
            }
        };
        showAbout (*ed);
        save (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), "_about");
        return 0;
    }

    // editor snapshot
    {
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::File f (argc > 2 ? argv[2] : "editor.png"); f.deleteFile();
        juce::FileOutputStream os (f); juce::PNGImageFormat png; png.writeImageToStream (img, os);
        std::printf ("editor snapshot %dx%d\n", img.getWidth(), img.getHeight());
    }
    return 0;
}
