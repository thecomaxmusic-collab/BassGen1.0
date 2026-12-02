#include "PluginProcessor.h"
#include "PluginEditor.h"

static const char* kStyleNames[] = { "Melodic Techno", "Tech House", "Techno", "Indie Dance", "Progressive" };

juce::AudioProcessorValueTreeState::ParameterLayout BassGenAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"style", 1}, "Style",
          StringArray{ "Melodic Techno", "Tech House", "Techno", "Indie Dance", "Progressive" }, 3));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"scale", 1}, "Scale",
          StringArray{ "Minor", "Dorian", "Phrygian", "Harmonic Minor" }, 0));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"root", 1}, "Root",
          StringArray{ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"bars", 1}, "Bars",
          StringArray{ "1", "2", "4", "8" }, 1));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"range", 1}, "Octaves",
          StringArray{ "1", "2", "3" }, 1));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"density", 1}, "Density",
          NormalisableRange<float>(0.1f, 1.f), 0.7f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"swing", 1}, "Swing",
          NormalisableRange<float>(0.f, 1.f), 0.2f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"random", 1}, "Randomness",
          NormalisableRange<float>(0.f, 1.f), 0.5f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"gate", 1}, "Gate",
          NormalisableRange<float>(0.3f, 1.f), 0.9f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"cutoff", 1}, "Cutoff",
          NormalisableRange<float>(60.f, 4000.f, 0.f, 0.4f), 400.f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{"sub", 1}, "Sub",
          NormalisableRange<float>(0.f, 1.f), 0.5f));
    return l;
}

BassGenAudioProcessor::BassGenAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", createLayout())
{
    for (auto id : { "root", "scale", "swing", "gate" })
        apvts.addParameterListener(id, this);
    generateNew();
}

BassGenAudioProcessor::~BassGenAudioProcessor()
{
    cancelPendingUpdate();
    for (auto id : { "root", "scale", "swing", "gate" })
        apvts.removeParameterListener(id, this);
}

GenSettings BassGenAudioProcessor::currentSettings() const
{
    static const int barsTable[] = { 1, 2, 4, 8 };
    GenSettings s;
    s.style   = (int) apvts.getRawParameterValue("style")->load();
    s.scale   = (int) apvts.getRawParameterValue("scale")->load();
    s.root    = (int) apvts.getRawParameterValue("root")->load();
    s.bars    = barsTable[juce::jlimit(0, 3, (int) apvts.getRawParameterValue("bars")->load())];
    s.range   = 1 + (int) apvts.getRawParameterValue("range")->load();
    s.density = apvts.getRawParameterValue("density")->load();
    s.swing   = apvts.getRawParameterValue("swing")->load();
    s.rnd     = apvts.getRawParameterValue("random")->load();
    s.gate    = apvts.getRawParameterValue("gate")->load();
    return s;
}

void BassGenAudioProcessor::setEvents(std::vector<BassEvent> ev)
{
    const auto s = currentSettings();
    auto nts = BassGenerator::toNotes(ev, s);
    const double len = BassGenerator::numBars(ev) * 4.0;
    const juce::SpinLock::ScopedLockType sl(lock);
    events = std::move(ev);
    notes = std::move(nts);
    patternLen = len;
}

void BassGenAudioProcessor::handleAsyncUpdate()
{
    std::vector<BassEvent> copy;
    { const juce::SpinLock::ScopedLockType sl(lock); copy = events; }
    setEvents(std::move(copy));   // пересчитать ноты под новый root/scale/swing/gate
}

void BassGenAudioProcessor::generateNew()
{
    setEvents(BassGenerator::generate(currentSettings(), rng));
}

void BassGenAudioProcessor::mutatePattern()
{
    std::vector<BassEvent> copy;
    { const juce::SpinLock::ScopedLockType sl(lock); copy = events; }
    if (copy.empty()) { generateNew(); return; }
    const auto s = currentSettings();
    BassGenerator::mutateList(copy, 0.15f + 0.35f * s.rnd, s, rng);
    setEvents(std::move(copy));
}

std::vector<BassNote> BassGenAudioProcessor::getNotesCopy()
{
    const juce::SpinLock::ScopedLockType sl(lock);
    return notes;
}

double BassGenAudioProcessor::getPatternLen()
{
    const juce::SpinLock::ScopedLockType sl(lock);
    return patternLen;
}

juce::File BassGenAudioProcessor::writeMidiFile()
{
    std::vector<BassNote> copy;
    { const juce::SpinLock::ScopedLockType sl(lock); copy = notes; }

    const int tpq = 960;
    juce::MidiMessageSequence seq;
    for (const auto& n : copy)
    {
        seq.addEvent(juce::MidiMessage::noteOn(1, n.pitch, (juce::uint8) n.vel), n.start * tpq);
        seq.addEvent(juce::MidiMessage::noteOff(1, n.pitch), (n.start + n.length) * tpq);
    }
    seq.updateMatchedPairs();

    juce::MidiFile mf;
    mf.setTicksPerQuarterNote(tpq);
    mf.addTrack(seq);

    const int styleIdx = juce::jlimit(0, 4, (int) apvts.getRawParameterValue("style")->load());
    auto name = juce::String("BassGen_") + juce::String(kStyleNames[styleIdx]).replaceCharacter(' ', '_')
                + "_" + juce::String(++midiFileCounter) + ".mid";
    auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(name);
    f.deleteFile();
    juce::FileOutputStream out(f);
    if (out.openedOk()) mf.writeTo(out);
    return f;
}

void BassGenAudioProcessor::prepareToPlay(double sampleRate, int)
{
    sr = sampleRate;
    gateOn = false; env = 0.f; lp1 = lp2 = 0.f; phase = subPhase = 0.0;
}

bool BassGenAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void BassGenAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int n = buffer.getNumSamples();
    double bpm = 120.0, ppq = 0.0;
    bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto p = pos->getPpqPosition()) ppq = *p;
            playing = pos->getIsPlaying();
        }

    const double beatsPerSample = bpm / 60.0 / sr;

    // режим Preview: играть без запуска транспорта Live
    if (playing) internalPpq = 0.0;
    else if (audition.load()) { playing = true; ppq = internalPpq; internalPpq += n * beatsPerSample; }
    else internalPpq = 0.0;

    struct Trig { int offset; float freq; float vel; int len; };
    Trig trigs[64];
    int numTrigs = 0;
    {
        const juce::SpinLock::ScopedTryLockType sl(lock);
        if (playing && ppq >= 0.0 && sl.isLocked() && patternLen > 0.0)
        {
            const double bs = std::fmod(ppq, patternLen);
            const double be = bs + n * beatsPerSample;
            for (const auto& note : notes)
                for (int w = 0; w < 2; ++w)
                {
                    const double st = note.start + w * patternLen;
                    if (st >= bs && st < be && numTrigs < 64)
                    {
                        const int off = juce::jlimit(0, n - 1, (int) ((st - bs) / beatsPerSample));
                        const float hz = (float) (440.0 * std::pow(2.0, (note.pitch - 69) / 12.0));
                        trigs[numTrigs++] = { off, hz, note.vel / 127.f,
                                              std::max(1, (int) (note.length / beatsPerSample)) };
                    }
                }
        }
    }
    if (!playing) gateOn = false;

    const float cutoff = apvts.getRawParameterValue("cutoff")->load();
    const float subLvl = apvts.getRawParameterValue("sub")->load();
    const float a      = 1.f - std::exp(-juce::MathConstants<float>::twoPi * cutoff / (float) sr);
    const float atk    = 1.f - std::exp(-1.f / (0.002f * (float) sr));
    const float rel    = std::exp(-1.f / (0.03f * (float) sr));

    auto* L = buffer.getWritePointer(0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < n; ++i)
    {
        for (int t = 0; t < numTrigs; ++t)
            if (trigs[t].offset == i)
            {
                freq = trigs[t].freq; velGain = trigs[t].vel;
                samplesLeft = trigs[t].len; gateOn = true;
            }

        if (gateOn && --samplesLeft <= 0) gateOn = false;
        env = gateOn ? env + (1.f - env) * atk : env * rel;

        const float saw  = 2.f * (float) phase - 1.f;
        phase += freq / sr; if (phase >= 1.0) phase -= 1.0;
        const float sine = std::sin(juce::MathConstants<float>::twoPi * (float) subPhase);
        subPhase += 0.5 * freq / sr; if (subPhase >= 1.0) subPhase -= 1.0;

        const float x = saw * 0.6f + sine * subLvl;
        lp1 += a * (x - lp1);
        lp2 += a * (lp1 - lp2);
        const float out = std::tanh(lp2 * 1.5f) * env * velGain * 0.5f;

        L[i] = out;
        if (R != nullptr) R[i] = out;
    }
}

void BassGenAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    { const juce::SpinLock::ScopedLockType sl(lock);
      state.setProperty("pattern", BassGenerator::serialise(events), nullptr); }
    if (auto xml = state.createXml()) copyXmlToBinary(*xml, dest);
}

void BassGenAudioProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
    {
        auto vt = juce::ValueTree::fromXml(*xml);
        if (vt.isValid())
        {
            apvts.replaceState(vt);
            auto ev = BassGenerator::deserialise(vt.getProperty("pattern").toString());
            if (ev.empty()) generateNew(); else setEvents(std::move(ev));
        }
    }
}

juce::AudioProcessorEditor* BassGenAudioProcessor::createEditor()
{
    return new BassGenEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BassGenAudioProcessor();
}
