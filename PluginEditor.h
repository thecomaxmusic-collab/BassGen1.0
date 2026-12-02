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
        g.setFont(juce::FontOptions(15.f, juce::Font::bold));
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

class BassGenEditor : public juce::AudioProcessorEditor
{
public:
    explicit BassGenEditor(BassGenAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    BassGenAudioProcessor& proc;

    juce::TextButton generateBtn{ "GENERATE" }, mutateBtn{ "MUTATE" };
    DragPad dragPad;

    juce::ComboBox styleBox, scaleBox, rootBox, barsBox, rangeBox;
    juce::Slider density, swing, random, gate, cutoff, sub;
    juce::Label styleL, scaleL, rootL, barsL, rangeL, densityL, swingL, randomL, gateL, cutoffL, subL;

    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<CA> styleA, scaleA, rootA, barsA, rangeA;
    std::unique_ptr<SA> densityA, swingA, randomA, gateA, cutoffA, subA;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BassGenEditor)
};
