#include "PluginEditor.h"

BassGenEditor::BassGenEditor(BassGenAudioProcessor& p)
    : AudioProcessorEditor(&p), proc(p)
{
    auto fill = [&](juce::ComboBox& box, const char* id)
    {
        if (auto* pc = dynamic_cast<juce::AudioParameterChoice*>(proc.apvts.getParameter(id)))
            box.addItemList(pc->choices, 1);
        addAndMakeVisible(box);
    };
    fill(styleBox, "style"); fill(scaleBox, "scale"); fill(rootBox, "root");
    fill(barsBox, "bars");   fill(rangeBox, "range");

    auto setupSlider = [&](juce::Slider& s)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 18);
        addAndMakeVisible(s);
    };
    for (auto* s : { &density, &swing, &random, &gate, &cutoff, &sub }) setupSlider(*s);

    auto setupLabel = [&](juce::Label& l, const char* text, juce::Component& c)
    {
        l.setText(text, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.attachToComponent(&c, false);
        addAndMakeVisible(l);
    };
    setupLabel(styleL, "Style", styleBox);   setupLabel(scaleL, "Scale", scaleBox);
    setupLabel(rootL, "Root", rootBox);      setupLabel(barsL, "Bars", barsBox);
    setupLabel(rangeL, "Octaves", rangeBox);
    setupLabel(densityL, "Density", density); setupLabel(swingL, "Swing", swing);
    setupLabel(randomL, "Random", random);    setupLabel(gateL, "Gate", gate);
    setupLabel(cutoffL, "Cutoff", cutoff);    setupLabel(subL, "Sub", sub);

    styleA  = std::make_unique<CA>(proc.apvts, "style", styleBox);
    scaleA  = std::make_unique<CA>(proc.apvts, "scale", scaleBox);
    rootA   = std::make_unique<CA>(proc.apvts, "root", rootBox);
    barsA   = std::make_unique<CA>(proc.apvts, "bars", barsBox);
    rangeA  = std::make_unique<CA>(proc.apvts, "range", rangeBox);
    densityA = std::make_unique<SA>(proc.apvts, "density", density);
    swingA   = std::make_unique<SA>(proc.apvts, "swing", swing);
    randomA  = std::make_unique<SA>(proc.apvts, "random", random);
    gateA    = std::make_unique<SA>(proc.apvts, "gate", gate);
    cutoffA  = std::make_unique<SA>(proc.apvts, "cutoff", cutoff);
    subA     = std::make_unique<SA>(proc.apvts, "sub", sub);

    generateBtn.onClick = [this] { proc.generateNew(); };
    mutateBtn.onClick   = [this] { proc.mutatePattern(); };
    addAndMakeVisible(generateBtn);
    addAndMakeVisible(mutateBtn);

    dragPad.makeFile = [this] { return proc.writeMidiFile(); };
    addAndMakeVisible(dragPad);

    setSize(640, 340);
}

void BassGenEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1e1e22));
}

void BassGenEditor::resized()
{
    auto area = getLocalBounds().reduced(14);

    auto top = area.removeFromTop(40);
    generateBtn.setBounds(top.removeFromLeft(140));
    top.removeFromLeft(10);
    mutateBtn.setBounds(top.removeFromLeft(140));
    top.removeFromLeft(10);
    dragPad.setBounds(top);

    area.removeFromTop(34);                       // место под подписи
    auto combos = area.removeFromTop(28);
    const int cw = (combos.getWidth() - 4 * 8) / 5;
    for (auto* c : { (juce::Component*) &styleBox, (juce::Component*) &scaleBox, (juce::Component*) &rootBox,
                     (juce::Component*) &barsBox, (juce::Component*) &rangeBox })
    {
        c->setBounds(combos.removeFromLeft(cw));
        combos.removeFromLeft(8);
    }

    area.removeFromTop(40);                       // место под подписи
    auto sliders = area.removeFromTop(110);
    const int sw = sliders.getWidth() / 6;
    for (auto* s : { &density, &swing, &random, &gate, &cutoff, &sub })
        s->setBounds(sliders.removeFromLeft(sw));
}
