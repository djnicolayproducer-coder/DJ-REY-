# ONLY ONE DJ REY - Phase 1

## Build
macOS (Xcode + CMake 3.22+):
    cmake -B build -G Xcode
    cmake --build build --config Release
Windows (Visual Studio 2022 with C++ workload + CMake):
    cmake -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release

JUCE 8.0.4 downloads automatically (or add -DJUCE_PATH=/path/to/JUCE).
Output: build/DJRey_artefacts/Release/{VST3,AU,Standalone}
Check JUCE's licence terms before selling the plugin.

## Architecture
- PluginProcessor: parameters (APVTS), real-time audio, saved state. No allocation in processBlock.
- PluginEditor: custom LookAndFeel, seven effect buttons, meters. Reads audio peaks through atomics.
- EffectModule.h: the interface each effect class will implement.

## Status
Working: input/output gain, stereo width, bypass, meters/clip, effect selection (saved), resizing.
Not built yet: 2 the seven DSP effects (and dry/wet, effect mix); 3 capture and waveform;
4 BPM/transport; 5 presets, export, drag; 6 optimisation and testing; 7 installers.
