#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "EffectModule.h"

class DJReyProcessor : public juce::AudioProcessor
{
public:
    DJReyProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ONLY ONE DJ REY"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter ("bypass"); }

    juce::AudioProcessorValueTreeState state;
    // Peaks since the editor last read them (audio thread writes, UI exchanges with 0).
    std::atomic<float> inPeak { 0.0f }, outPeak { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::SmoothedValue<float> inGain, outGain, width, active;
    std::atomic<float>* inParam;
    std::atomic<float>* outParam;
    std::atomic<float>* widthParam;
    std::atomic<float>* bypassParam;
};
