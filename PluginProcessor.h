#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "BassGenerator.h"

class BassGenAudioProcessor : public juce::AudioProcessor,
                              private juce::AudioProcessorValueTreeState::Listener,
                              private juce::AsyncUpdater
{
public:
    BassGenAudioProcessor();
    ~BassGenAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "BassGen"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void generateNew();
    void mutatePattern();
    juce::File writeMidiFile();
    std::vector<BassNote> getNotesCopy();
    double getPatternLen();
    std::atomic<bool> audition { false };

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    GenSettings currentSettings() const;
    void setEvents(std::vector<BassEvent> ev);
    void parameterChanged(const juce::String&, float) override { triggerAsyncUpdate(); }
    void handleAsyncUpdate() override;

    juce::SpinLock lock;
    std::vector<BassEvent> events;
    std::vector<BassNote> notes;
    double patternLen = 8.0;
    juce::Random rng;
    int midiFileCounter = 0;
    double internalPpq = 0.0;

    // synth state (audio thread)
    double sr = 44100.0;
    double phase = 0.0, subPhase = 0.0;
    float freq = 55.f, velGain = 0.f, env = 0.f, lp1 = 0.f, lp2 = 0.f;
    bool gateOn = false;
    int samplesLeft = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BassGenAudioProcessor)
};
