// SYNSONICS - Transistor Labs
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace syn;

namespace
{
    // GM drum map (plus neighbours so common drum layouts work)
    int noteToVoice (int note)
    {
        switch (note)
        {
            case 35: case 36: return BD;
            case 37: case 38: case 40: return SD;
            case 42: case 44: return CH;
            case 46: return OH;
            case 47: case 48: case 50: return T1;
            case 41: case 43: case 45: return T2;
            default: return -1;
        }
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout SynsonicsProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto skewed = [] (float lo, float hi, float exponent)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (lo + (hi - lo) * std::pow (0.5f, exponent));
        return r;
    };
    const char* longName[] = { "Bass Drum", "Snare", "Closed Cym", "Open Cym", "Tom 1", "Tom 2" };
    const float lvlDef[] = { 80.0f, 24.6f, 30.3f, 28.0f, 54.8f, 54.8f };
    const float decDef[] = { 67, 100, 67.4036789f, 32.5143967f, 100, 100 };
    for (int v = 0; v < NumVoices; ++v)
    {
        String k = voiceKey (v), n = longName[v];
        const bool cym = (v == CH || v == OH);
        const float tlo = cym ? -24.0f : (v == T1 ? -30.0f : -12.0f), thi = cym ? 0.0f : (v == T1 ? 30.0f : 12.0f);
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { k + "_lvl", 1 }, n + " Level", NormalisableRange<float> (0, 100), lvlDef[v],
                      AudioParameterFloatAttributes().withLabel ("%")));
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { k + "_tune", 1 }, n + (cym ? " Tone" : " Tune"), NormalisableRange<float> (tlo, thi), 0.0f,
                      AudioParameterFloatAttributes().withLabel ("st")));
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { k + "_dec", 1 }, n + " Decay",
                      skewed (25.0f, v == OH ? 1000.0f : 400.0f, v == OH ? 2.4f : 1.8f), decDef[v], AudioParameterFloatAttributes().withLabel ("%")));
        ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { k + "_pan", 1 }, n + " Pan", NormalisableRange<float> (-50, 50), 0.0f));
        ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { k + "_mute", 1 }, n + " Mute", false));
        ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { k + "_solo", 1 }, n + " Solo", false));
    }
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "sd_att", 1 }, "Snare Attack", skewed (0.1f, 2000.0f, 4.0f), 0.8f,
                  AudioParameterFloatAttributes().withLabel ("ms")));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "oh_att", 1 }, "Open Cym Attack", skewed (0.1f, 2000.0f, 4.0f), 1.5f,
                  AudioParameterFloatAttributes().withLabel ("ms")));
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "velsens", 1 }, "Velocity Sens", NormalisableRange<float> (0, 100), 50.0f,
                  AudioParameterFloatAttributes().withLabel ("%")));
    NormalisableRange<float> outR (-70.0f, 6.0f); outR.setSkewForCentre (-12.0f);
    ps.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "out_gain", 1 }, "Output", outR, 0.0f, AudioParameterFloatAttributes().withLabel ("dB")));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "seq_on", 1 }, "Seq On", true));
    ps.push_back (std::make_unique<AudioParameterBool> (ParameterID { "chain_on", 1 }, "Chain On", false));
    return { ps.begin(), ps.end() };
}

SynsonicsProcessor::SynsonicsProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (auto& p : steps) for (auto& v : p) v.store (0);
    for (auto& c : chain) c.store (0);
    for (auto& t : trigCount) t.store (0);
    events.reserve (512);
}

bool SynsonicsProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SynsonicsProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    engine.prepare (sampleRate);
    outGain.reset (sampleRate, 0.03);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("out_gain")->load(), -70.0f));
    last16th = std::numeric_limits<int64_t>::min();
}

void SynsonicsProcessor::readParams (EngineParams& p) const
{
    bool anySolo = false;
    for (int v = 0; v < NumVoices; ++v)
        anySolo |= apvts.getRawParameterValue (juce::String (voiceKey (v)) + "_solo")->load() > 0.5f;
    for (int v = 0; v < NumVoices; ++v)
    {
        const juce::String k = voiceKey (v);
        p.lvl[v]  = apvts.getRawParameterValue (k + "_lvl")->load();
        p.tune[v] = apvts.getRawParameterValue (k + "_tune")->load();
        p.dec[v]  = apvts.getRawParameterValue (k + "_dec")->load();
        p.pan[v]  = apvts.getRawParameterValue (k + "_pan")->load();
        const bool mute = apvts.getRawParameterValue (k + "_mute")->load() > 0.5f;
        const bool solo = apvts.getRawParameterValue (k + "_solo")->load() > 0.5f;
        p.on[v] = (! mute && (! anySolo || solo)) ? 1.0f : 0.0f;
    }
    p.sdAtt = apvts.getRawParameterValue ("sd_att")->load();
    p.ohAtt = apvts.getRawParameterValue ("oh_att")->load();
    p.velSens = apvts.getRawParameterValue ("velsens")->load();
}

void SynsonicsProcessor::addEvent (int samplePos, int voice, float vel)
{
    events.push_back ({ samplePos, voice, vel });
}

bool SynsonicsProcessor::chainMode() const
{
    return apvts.getRawParameterValue ("chain_on")->load() > 0.5f;
}

void SynsonicsProcessor::handleStep (int st, int samplePos)
{
    if (st == 0)
    {
        const int len = chainLen.load();
        if (chainMode() && len > 0)
        {
            const int pos = (chainPos.load() + 1) % len;
            chainPos.store (pos);
            cur.store (chain[(size_t) pos].load());
            queued.store (-1);
        }
        else if (queued.load() >= 0)
        {
            cur.store (queued.load());
            queued.store (-1);
        }
    }
    playStep.store (st);
    if (apvts.getRawParameterValue ("seq_on")->load() < 0.5f) return;
    const int c = cur.load();
    const int order[] = { BD, SD, OH, CH, T1, T2 };   // OH before CH: a closed (accent) hit on the same step wins
    for (int v : order)
        if ((steps[(size_t) c][(size_t) v].load() >> st) & 1u)
            addEvent (samplePos, v, 100.0f / 127.0f);
}

void SynsonicsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    events.clear();

    // MIDI notes
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        if (m.isNoteOn())
        {
            const int v = noteToVoice (m.getNoteNumber());
            if (v >= 0) addEvent (meta.samplePosition, v, m.getFloatVelocity());
        }
    }
    // pads / audition keys
    {
        const auto scope = uiFifo.read (uiFifo.getNumReady());
        for (int i = 0; i < scope.blockSize1; ++i) addEvent (0, uiQueue[(size_t) (scope.startIndex1 + i)].first, uiQueue[(size_t) (scope.startIndex1 + i)].second);
        for (int i = 0; i < scope.blockSize2; ++i) addEvent (0, uiQueue[(size_t) (scope.startIndex2 + i)].first, uiQueue[(size_t) (scope.startIndex2 + i)].second);
    }

    // host-synced sequencer: one step per 16th note
    bool playing = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            playing = pos->getIsPlaying();
            const auto ppqOpt = pos->getPpqPosition();
            const auto bpmOpt = pos->getBpm();
            if (playing && ppqOpt && bpmOpt && *bpmOpt > 0)
            {
                if (! wasPlaying) { chainPos.store (-1); last16th = std::numeric_limits<int64_t>::min(); }
                const double ppq0 = *ppqOpt;
                const double samplesPerQuarter = sr * 60.0 / *bpmOpt;
                const double q0 = ppq0 * 4.0;
                int64_t idx = (int64_t) std::ceil (q0 - 1e-9);
                for (;; ++idx)
                {
                    const int s = (int) std::llround ((idx / 4.0 - ppq0) * samplesPerQuarter);
                    if (s >= n) break;
                    if (s < 0) continue;
                    if (idx == last16th) continue;
                    last16th = idx;
                    handleStep ((int) (((idx % NumSteps) + NumSteps) % NumSteps), s);
                }
            }
        }
    }
    if (! playing) playStep.store (-1);
    wasPlaying = playing;
    running.store (playing);

    // render, splitting the block at every trigger
    readParams (params);
    std::stable_sort (events.begin(), events.end(), [] (const Event& a, const Event& b) { return a.pos < b.pos; });
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    int pos = 0;
    for (const auto& e : events)
    {
        const int at = juce::jlimit (0, n, e.pos);
        if (at > pos) { engine.render (L + pos, R + pos, at - pos, params); pos = at; }
        engine.trigger (e.voice, e.vel, params);
        trigCount[(size_t) e.voice].fetch_add (1);
    }
    if (pos < n) engine.render (L + pos, R + pos, n - pos, params);

    outGain.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("out_gain")->load(), -70.0f));
    for (int i = 0; i < n; ++i)
    {
        const float g = outGain.getNextValue();
        L[i] *= g; R[i] *= g;
    }
}

// ---------------------------------------------------------------- UI side
void SynsonicsProcessor::auditionVoice (int voice, float vel)
{
    const auto scope = uiFifo.write (1);
    if (scope.blockSize1 > 0) uiQueue[(size_t) scope.startIndex1] = { voice, vel };
    else if (scope.blockSize2 > 0) uiQueue[(size_t) scope.startIndex2] = { voice, vel };
}

void SynsonicsProcessor::setStep (int voice, int step, bool on)
{
    auto& a = steps[(size_t) cur.load()][(size_t) voice];
    uint16_t v = a.load();
    v = on ? (uint16_t) (v | (1u << step)) : (uint16_t) (v & ~(1u << step));
    a.store (v);
}

void SynsonicsProcessor::patternClick (int i)
{
    if (i < 0 || i >= NumPatterns) return;
    if (chainMode())
    {
        const int len = chainLen.load();
        if (len < MaxChain) { chain[(size_t) len].store (i); chainLen.store (len + 1); }
        if (len == 0 && ! running.load()) cur.store (i);
        return;
    }
    const bool seqOn = apvts.getRawParameterValue ("seq_on")->load() > 0.5f;
    if (running.load() && seqOn) queued.store (i == cur.load() ? -1 : i);
    else { cur.store (i); queued.store (-1); }
}

void SynsonicsProcessor::chainDelete()
{
    const int len = chainLen.load();
    if (len > 0) chainLen.store (len - 1);
    if (chainPos.load() >= len - 1) chainPos.store (len - 2);
}

void SynsonicsProcessor::chainClear() { chainLen.store (0); chainPos.store (-1); }

void SynsonicsProcessor::clearPattern()
{
    for (auto& v : steps[(size_t) cur.load()]) v.store (0);
}

void SynsonicsProcessor::copyPattern()
{
    const auto& src = steps[(size_t) cur.load()];
    for (size_t v = 0; v < clip.size(); ++v) clip[v] = src[v].load();
    clipFull = true;
}

bool SynsonicsProcessor::pastePattern()
{
    if (! clipFull) return false;
    auto& dst = steps[(size_t) cur.load()];
    for (size_t v = 0; v < clip.size(); ++v) dst[v].store (clip[v]);
    return true;
}

bool SynsonicsProcessor::patternUsed (int p) const
{
    for (auto& v : steps[(size_t) p]) if (v.load() != 0) return true;
    return false;
}

juce::Array<int> SynsonicsProcessor::getChain() const
{
    juce::Array<int> c;
    for (int i = 0; i < chainLen.load(); ++i) c.add (chain[(size_t) i].load());
    return c;
}

int SynsonicsProcessor::nextPattern() const
{
    const int len = chainLen.load();
    if (chainMode() && len > 0) return chain[(size_t) ((chainPos.load() + 1 + len) % len)].load();
    return queued.load();
}

juce::String SynsonicsProcessor::statusText() const
{
    if (chainMode())
    {
        const auto c = getChain();
        if (c.isEmpty()) return "CHAIN: CLICK PATTERNS";
        juce::StringArray parts;
        for (int i = 0; i < c.size(); ++i)
        {
            juce::String s (c[i] + 1);
            parts.add ((i == chainPos.load() && running.load()) ? "[" + s + "]" : s);
        }
        return "CHAIN  " + parts.joinIntoString (" ");
    }
    juce::String t = "PATTERN " + juce::String (cur.load() + 1);
    if (queued.load() >= 0) t << "  >  NEXT " << (queued.load() + 1);
    return t;
}

juce::MidiFile SynsonicsProcessor::makeMidiClip (int& bars) const
{
    juce::Array<int> list;
    if (chainMode() && chainLen.load() > 0) list = getChain(); else list.add (cur.load());
    bars = list.size();
    constexpr int ppq = 960;
    const int pitch[] = { 36, 38, 42, 46, 48, 45 };
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, "SYNSONICS"), 0);
    for (int b = 0; b < list.size(); ++b)
        for (int v = 0; v < NumVoices; ++v)
            for (int s = 0; s < NumSteps; ++s)
                if (getStep (list[b], v, s))
                {
                    const double t = (double) (b * 4 * ppq + s * ppq / 4);
                    seq.addEvent (juce::MidiMessage::noteOn (1, pitch[v], (juce::uint8) 100), t);
                    seq.addEvent (juce::MidiMessage::noteOff (1, pitch[v]), t + ppq / 4 - 1);
                }
    seq.addEvent (juce::MidiMessage::endOfTrack(), (double) (bars * 4 * ppq));
    seq.updateMatchedPairs();
    juce::MidiFile f;
    f.setTicksPerQuarterNote (ppq);
    f.addTrack (seq);
    return f;
}

// ---------------------------------------------------------------- state
void SynsonicsProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    auto xml = state.createXml();
    auto* s = xml->createNewChildElement ("SEQUENCER");
    s->setAttribute ("current", cur.load());
    juce::StringArray pats;
    for (int p = 0; p < NumPatterns; ++p)
        for (int v = 0; v < NumVoices; ++v) pats.add (juce::String ((int) steps[(size_t) p][(size_t) v].load()));
    s->setAttribute ("steps", pats.joinIntoString (","));
    juce::StringArray ch;
    for (int c : getChain()) ch.add (juce::String (c));
    s->setAttribute ("chain", ch.joinIntoString (","));
    copyXmlToBinary (*xml, destData);
}

void SynsonicsProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    if (auto* s = xml->getChildByName ("SEQUENCER"))
    {
        juce::StringArray pats; pats.addTokens (s->getStringAttribute ("steps"), ",", "");
        if (pats.size() == NumPatterns * NumVoices)
            for (int i = 0; i < pats.size(); ++i) steps[(size_t) (i / NumVoices)][(size_t) (i % NumVoices)].store ((uint16_t) pats[i].getIntValue());
        juce::StringArray ch; ch.addTokens (s->getStringAttribute ("chain"), ",", ""); ch.removeEmptyStrings();
        const int len = juce::jmin (ch.size(), (int) MaxChain);
        for (int i = 0; i < len; ++i) chain[(size_t) i].store (juce::jlimit (0, NumPatterns - 1, ch[i].getIntValue()));
        chainLen.store (len); chainPos.store (-1);
        cur.store (juce::jlimit (0, NumPatterns - 1, s->getIntAttribute ("current", 0)));
        queued.store (-1);
        xml->removeChildElement (s, true);
    }
    if (xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SynsonicsProcessor(); }
