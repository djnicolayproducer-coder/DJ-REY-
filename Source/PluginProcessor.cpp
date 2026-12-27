#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout DJReyProcessor::createLayout()
{
    using F = juce::AudioParameterFloat;
    APVTS::ParameterLayout l;
    l.add (std::make_unique<F> (juce::ParameterID { "input", 1 }, "Input Gain", juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f));
    l.add (std::make_unique<F> (juce::ParameterID { "output", 1 }, "Output Gain", juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f));
    l.add (std::make_unique<F> (juce::ParameterID { "width", 1 }, "Stereo Width", juce::NormalisableRange<float> (0.0f, 200.0f, 1.0f), 100.0f));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "bypass", 1 }, "Bypass", false));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "effect", 1 }, "Effect", effectNames, 0));
    return l;
}

DJReyProcessor::DJReyProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "DJREY", createLayout())
{
    inParam = state.getRawParameterValue ("input");
    outParam = state.getRawParameterValue ("output");
    widthParam = state.getRawParameterValue ("width");
    bypassParam = state.getRawParameterValue ("bypass");
}

bool DJReyProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void DJReyProcessor::prepareToPlay (double sampleRate, int)
{
    for (auto* s : { &inGain, &outGain, &width, &active })
        s->reset (sampleRate, 0.02);

    inGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (inParam->load()));
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outParam->load()));
    width.setCurrentAndTargetValue (widthParam->load() * 0.01f);
    active.setCurrentAndTargetValue (bypassParam->load() > 0.5f ? 0.0f : 1.0f);
}

void DJReyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), channels = juce::jmin (2, buffer.getNumChannels());
    if (n == 0 || channels == 0)
        return;

    inGain.setTargetValue (juce::Decibels::decibelsToGain (inParam->load()));
    outGain.setTargetValue (juce::Decibels::decibelsToGain (outParam->load()));
    width.setTargetValue (widthParam->load() * 0.01f);
    active.setTargetValue (bypassParam->load() > 0.5f ? 0.0f : 1.0f);

    float in = 0.0f, out = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        const float gi = inGain.getNextValue(), go = outGain.getNextValue(),
                    w = width.getNextValue(), a = active.getNextValue();
        float dry[2] {}, wet[2] {};

        for (int c = 0; c < channels; ++c)
        {
            dry[c] = buffer.getSample (c, i);
            wet[c] = dry[c] * gi;
            in = juce::jmax (in, std::abs (wet[c]));
        }

        if (channels == 2)
        {
            const float mid = 0.5f * (wet[0] + wet[1]), side = 0.5f * (wet[0] - wet[1]) * w;
            wet[0] = mid + side;
            wet[1] = mid - side;
        }

        for (int c = 0; c < channels; ++c)
        {
            const float y = dry[c] + a * (wet[c] * go - dry[c]);
            buffer.setSample (c, i, y);
            out = juce::jmax (out, std::abs (y));
        }
    }

    // A rare lost update between this and the UI's exchange only affects one meter frame.
    inPeak.store (juce::jmax (inPeak.load(), in));
    outPeak.store (juce::jmax (outPeak.load(), out));
}

void DJReyProcessor::getStateInformation (juce::MemoryBlock& data)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, data);
}

void DJReyProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* DJReyProcessor::createEditor() { return new DJReyEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DJReyProcessor(); }
