#pragma once
#include "PluginProcessor.h"

class DragPad : public juce::Component
{
public:
    std::function<juce::File()> makeFile;

    void paint(juce::Graphics& g) override
    {
        g.setColour(juce::Colour(0xffd9822b));
        g.fillRoundedRectangle(getLocalBounds().toFloat(), 6.f);
        g.setColour(juce::Colours::black);
        g.setFont(juce::FontOptions(14.f, juce::Font::bold));
        g.drawText("DRAG MIDI TO A TRACK", getLocalBounds(), juce::Justification::centred);
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (e.getDistanceFromDragStart() > 8 && !dragging && makeFile)
        {
            dragging = true;
            auto f = makeFile();
            if (f.existsAsFile())
                juce::DragAndDropContainer::performExternalDragDropOfFiles(
                    { f.getFullPathName() }, false, this, [this] { dragging = false; });
            else dragging = false;
        }
    }
    void mouseUp(const juce::MouseEvent&) override { dragging = false; }
private:
    bool dragging = false;
};

class PianoRoll : public juce::Component, private juce::Timer
{
public:
    explicit PianoRoll(BassGenAudioProcessor& p) : proc(p) { startTimerHz(10); }

    void paint(juce::Graphics& g) override
    {
        g.setColour(juce::Colour(0xff111114));
        g.fillRoundedRectangle(getLocalBounds().toFloat(), 6.f);

        auto notes = proc.getNotesCopy();
        const double len = proc.getPatternLen();
        if (notes.empty() || len <= 0.0) return;

        int lo = 127, hi = 0;
        for (const auto& n : notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
        const int span = std::max(12, hi - lo + 1);
        auto b = getLocalBounds().toFloat().reduced(4.f);

        g.setColour(juce::Colour(0x33ffffff));
        for (int bar = 0; bar <= (int) (len / 4.0); ++bar)
            g.drawVerticalLine((int) (b.getX() + b.getWidth() * (float) (bar * 4.0 / len)), b.getY(), b.getBottom());

        g.setColour(juce::Colour(0xffd9822b));
        for (const auto& n : notes)
        {
            const float x = b.getX() + (float) (n.start / len) * b.getWidth();
            const float w = std::max(2.f, (float) (n.length / len) * b.getWidth());
            const float h = b.getHeight() / (float) span;
            const float y = b.getBottom() - (float) (n.pitch - lo + 1) * h;
            g.fillRect(x, y, w, std::max(2.f, h - 1.f));
        }
    }

private:
    void timerCallback() override { repaint(); }
    BassGenAudioProcessor& proc;
};

class BassGenEditor : public juce::AudioProcessorEditor
{
public:
    explicit BassGenEditor(BassGenAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    BassGenAudioProcessor& proc;

    juce::TextButton generateBtn{ "GENERATE" }, mutateBtn{ "MUTATE" }, saveBtn{ "SAVE .MID" };
    juce::ToggleButton auditionBtn{ "Preview without Play (listen right here)" };
    DragPad dragPad;
    PianoRoll roll;

    juce::ComboBox styleBox, scaleBox, rootBox, barsBox, rangeBox;
    juce::Slider density, swing, random, gate, cutoff, sub;
    juce::Label styleL, scaleL, rootL, barsL, rangeL, densityL, swingL, randomL, gateL, cutoffL, subL;

    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<CA> styleA, scaleA, rootA, barsA, rangeA;
    std::unique_ptr<SA> densityA, swingA, randomA, gateA, cutoffA, subA;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BassGenEditor)
};
