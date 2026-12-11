// SYNSONICS - Transistor Labs
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <atomic>
#include "Engine.h"

class SynsonicsProcessor : public juce::AudioProcessor
{
public:
    static constexpr int NumPatterns = 16, NumSteps = 16, MaxChain = 8;
    static const char* voiceKey (int v) { static const char* k[] = { "bd", "sd", "ch", "oh", "t1", "t2" }; return k[v]; }

    SynsonicsProcessor();
    ~SynsonicsProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // ---------- UI -> audio
    void auditionVoice (int voice, float vel);           // pads / keys (thread safe)
    // ---------- sequencer editing (message thread)
    bool getStep (int pattern, int voice, int step) const { return (steps[(size_t) pattern][(size_t) voice].load() >> step) & 1u; }
    void setStep (int voice, int step, bool on);          // edits the shown pattern
    void patternClick (int i);
    void chainDelete();
    void chainClear();
    void clearPattern();
    void copyPattern();                                   // current pattern -> clipboard
    bool pastePattern();                                  // clipboard -> current pattern (false if empty)
    bool hasClipboard() const { return clipFull; }
    std::atomic<bool> showTips { false };                 // hover info tags (About window), saved with the project
    bool patternUsed (int p) const;
    int  currentPattern() const { return cur.load(); }
    int  nextPattern() const;
    int  playingStep() const { return playStep.load(); }
    bool transportRunning() const { return running.load(); }
    bool chainMode() const;
    juce::Array<int> getChain() const;
    int  chainPosition() const { return chainPos.load(); }
    juce::String statusText() const;
    uint32_t triggerCount (int v) const { return trigCount[(size_t) v].load(); }
    juce::MidiFile makeMidiClip (int& bars) const;        // current pattern, or the whole chain in CHAIN mode

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void readParams (syn::EngineParams& p) const;
    void handleStep (int st, int samplePos);
    void addEvent (int samplePos, int voice, float vel);

    syn::Engine engine;
    syn::EngineParams params;

    struct Event { int pos, voice; float vel; };
    std::vector<Event> events;

    // sequencer data (lock-free: UI writes, audio reads)
    std::array<std::array<std::atomic<uint16_t>, syn::NumVoices>, NumPatterns> steps {};
    std::array<uint16_t, syn::NumVoices> clip {};          // COPY / PASTE clipboard (message thread)
    bool clipFull = false;
    std::atomic<int> cur { 0 }, queued { -1 }, playStep { -1 }, chainLen { 0 }, chainPos { -1 };
    std::array<std::atomic<int>, MaxChain> chain {};
    std::atomic<bool> running { false };
    std::array<std::atomic<uint32_t>, syn::NumVoices> trigCount {};
    bool wasPlaying = false;
    int64_t last16th = std::numeric_limits<int64_t>::min();

    // audition FIFO
    juce::AbstractFifo uiFifo { 64 };
    std::array<std::pair<int, float>, 64> uiQueue {};

    juce::LinearSmoothedValue<float> outGain;
    double sr = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SynsonicsProcessor)
};
