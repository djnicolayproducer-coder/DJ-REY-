#pragma once
#include "PluginProcessor.h"

struct ReyLookAndFeel : juce::LookAndFeel_V4
{
    ReyLookAndFeel();
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
};

struct Meter : juce::Component
{
    void push (float peak);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { clipped = false; repaint(); }
    juce::String name;
    float level = 0.0f;
    bool clipped = false;
};

class DJReyEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DJReyEditor (DJReyProcessor&);
    ~DJReyEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    DJReyProcessor& proc;
    ReyLookAndFeel look;
    std::array<juce::TextButton, 7> effects;
    juce::TextButton bypass { "Bypass" };
    std::array<juce::Slider, 3> sliders;
    std::array<juce::Label, 3> labels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 3> sliderLinks;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassLink;
    std::unique_ptr<juce::ParameterAttachment> effectLink;
    Meter inMeter, outMeter;
    juce::Rectangle<int> header, display;
    int selected = 0;
};
