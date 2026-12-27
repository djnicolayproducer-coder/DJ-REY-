#pragma once
#include <juce_dsp/juce_dsp.h>

// Contract for the seven Phase 2 DSP classes.
struct EffectModule
{
    virtual ~EffectModule() = default;
    virtual void prepare (const juce::dsp::ProcessSpec&) = 0;          // all allocation happens here
    virtual void process (juce::AudioBuffer<float>&) noexcept = 0;     // real-time safe
    virtual void reset() noexcept = 0;
    virtual int latencySamples() const noexcept { return 0; }
};

inline const juce::StringArray effectNames { "Backverb", "Stutter Vox", "Throw Vox", "Deep Vox",
                                             "High Vox", "Tape Stop", "Doubler" };
