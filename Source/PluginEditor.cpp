#include "PluginEditor.h"

namespace { const juce::Colour red (0xffe10d1b), panel (0xff141414); }

ReyLookAndFeel::ReyLookAndFeel()
{
    setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::Slider::thumbColourId, juce::Colours::white);
    setColour (juce::Slider::trackColourId, red);
    setColour (juce::Slider::backgroundColourId, juce::Colour (0xff333333));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void ReyLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    auto fill = b.getToggleState() ? red : juce::Colour (0xff24090b);
    g.setColour (down ? fill.darker() : over ? fill.brighter (0.15f) : fill);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (b.hasKeyboardFocus (true) ? juce::Colours::white : red);
    g.drawRoundedRectangle (r, 5.0f, 1.5f);
}

void Meter::push (float peak)
{
    level = juce::jmax (peak, level * 0.85f);
    clipped = clipped || peak >= 1.0f;
    repaint();
}

void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    g.setColour (juce::Colours::white);
    g.drawText (name, r.removeFromLeft (36), juce::Justification::centredLeft);
    auto clip = r.removeFromRight (44).reduced (2);
    g.setColour (clipped ? red : panel.brighter (0.2f));
    g.fillRect (clip);
    g.setColour (juce::Colours::white);
    g.drawText ("CLIP", clip, juce::Justification::centred);
    auto bar = r.reduced (4, 5).toFloat();
    g.setColour (panel.brighter (0.2f));
    g.fillRect (bar);
    const float db = juce::Decibels::gainToDecibels (level, -60.0f);
    g.setColour (juce::Colours::white);
    g.fillRect (bar.withWidth (bar.getWidth() * juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f)));
}

DJReyEditor::DJReyEditor (DJReyProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);

    for (int i = 0; i < 7; ++i)
    {
        effects[(size_t) i].setButtonText (effectNames[i]);
        effects[(size_t) i].onClick = [this, i] { effectLink->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (effects[(size_t) i]);
    }

    effectLink = std::make_unique<juce::ParameterAttachment> (*proc.state.getParameter ("effect"), [this] (float v)
    {
        selected = juce::roundToInt (v);
        for (int i = 0; i < 7; ++i)
            effects[(size_t) i].setToggleState (i == selected, juce::dontSendNotification);
        repaint();
    });
    effectLink->sendInitialUpdate();

    const char* ids[] { "input", "output", "width" };
    const char* names[] { "Input (dB)", "Output (dB)", "Width (%)" };
    for (size_t i = 0; i < 3; ++i)
    {
        sliders[i].setSliderStyle (juce::Slider::LinearHorizontal);
        sliders[i].setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 22);
        labels[i].setText (names[i], juce::dontSendNotification);
        addAndMakeVisible (sliders[i]);
        addAndMakeVisible (labels[i]);
        sliderLinks[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.state, ids[i], sliders[i]);
    }

    bypass.setClickingTogglesState (true);
    addAndMakeVisible (bypass);
    bypassLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.state, "bypass", bypass);

    inMeter.name = "IN";
    outMeter.name = "OUT";
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);

    setResizable (true, true);
    setResizeLimits (760, 480, 1520, 960);
    setSize (940, 580);
    startTimerHz (30);
}

DJReyEditor::~DJReyEditor() { setLookAndFeel (nullptr); }

void DJReyEditor::timerCallback()
{
    inMeter.push (proc.inPeak.exchange (0.0f));
    outMeter.push (proc.outPeak.exchange (0.0f));
}

void DJReyEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    auto h = header;
    g.setFont (juce::Font (juce::FontOptions (30.0f, juce::Font::bold)));
    g.setColour (juce::Colours::white);
    g.drawText ("ONLY ONE", h.removeFromLeft (158), juce::Justification::centredLeft);
    g.setColour (red);
    g.drawText ("DJ REY", h, juce::Justification::centredLeft);

    g.setColour (panel);
    g.fillRoundedRectangle (display.toFloat(), 8.0f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (18.0f)));
    g.drawFittedText (effectNames[selected] + " is not processing audio yet (arrives in Phase 2).\n"
                      "Gain, width, bypass and meters are active.",
                      display.reduced (16), juce::Justification::centred, 3);
}

void DJReyEditor::resized()
{
    auto r = getLocalBounds().reduced (20);
    auto top = r.removeFromTop (44);
    bypass.setBounds (top.removeFromRight (110).reduced (0, 6));
    header = top;

    auto bottom = r.removeFromBottom (116);
    auto meters = bottom.removeFromRight (bottom.getWidth() * 2 / 5).withTrimmedLeft (20);
    inMeter.setBounds (meters.removeFromTop (38).reduced (0, 6));
    outMeter.setBounds (meters.removeFromTop (38).reduced (0, 6));
    for (size_t i = 0; i < 3; ++i)
    {
        auto row = bottom.removeFromTop (38);
        labels[i].setBounds (row.removeFromLeft (100));
        sliders[i].setBounds (row);
    }

    r.reduce (0, 14);
    auto buttons = r.removeFromBottom (72);
    const int w = buttons.getWidth() / 7;
    for (auto& b : effects)
        b.setBounds (buttons.removeFromLeft (w).reduced (3, 0));
    display = r.withTrimmedBottom (14);
}
