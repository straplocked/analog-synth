# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

Virtual analog synthesizer plugin modeled after the Sequential Prophet-6, built with JUCE 8.0.18. Outputs VST3, AU, and Standalone formats.

## Build

```bash
cmake -B build && cmake --build build
```

Xcode: `cmake -B build -G Xcode && open build/AnalogSynth.xcodeproj`

Artifacts land in `build/AnalogSynth_artefacts/`. AU/VST3 auto-install to `~/Library/Audio/Plug-Ins/` via `COPY_PLUGIN_AFTER_BUILD`.

## Architecture

### Signal Flow

```
MIDI → Arpeggiator (if enabled) → VoiceManager (6 voices)
  Per-voice (2x oversampled):
    3 PolyBLEP Oscillators + Sub + Noise → Mixer (tanh clip)
      → LPF (5 types: Ladder/Diode/Sequential/Acid/MS20) → HPF
      → Filter Envelope + Amp Envelope
      → Modulation (LFO + Poly Mod)
    Downsample (7-tap FIR)
  → Voice sum (stereo)
→ FX Chain (user-reorderable): Distortion → Compressor → EQ → Chorus → Delay → Reverb
→ Master Volume → Output
```

### Source Layout

- `Source/PluginProcessor.cpp` — Main processBlock: MIDI routing, parameter reads from APVTS, voice rendering, FX, master gain, NaN checks
- `Source/PluginEditor.cpp` — Creates MainPanel, owns LookAndFeel
- `Source/ParameterIDs.h` — `inline constexpr` string IDs for every parameter (~165 total)
- `Source/ParameterLayout.h` — `createParameterLayout()` with custom skewed ranges
- `Source/PresetManager.h/cpp` — `pfs::PresetLibrary` from `ThirdParty/pfs-core` (shared with the Advanced plugins, submodule): files, import, export. Says what presets leave alone (`isGlobal`)
- `Source/FactoryPresets.cpp` — 62 factory presets, written in seconds and dB; the `Sound` builder converts to the engine's units
- `Source/DSP/` — Voice engine: `VoiceManager`, `SynthVoice`, `PolyBLEPOscillator`, `FilterEngine`, `LadderFilter`, `ADSREnvelope`, `LFO`, `AnalogDrift`
- `Source/FX/` — `FXBase` (polymorphic base), `FXChain` (serial, reorderable via `FXOrderUtils`), `DistortionEffect` (7 types), `CompressorEffect`, `ParametricEQEffect`, `ChorusEffect`, `DelayEffect` (tempo sync, ping-pong), `ReverbEffect`
- `Source/UI/` — `MainPanel`, `RotaryKnob`, `FXModulePanel` (eurorack-style drag-and-drop FX modules), panel classes, `AnalogSynthLookAndFeel` (photorealistic theme with imperfections), `WaveformDisplay`
- `Source/Utility/` — `DebugLog`, `SmoothParam`, `MathHelpers`

### FX Architecture

All effects inherit from `FXBase` (virtual interface: `prepare`, `processBlock`, `reset`, `updateParameters`). `FXChain` owns 6 effects as `std::unique_ptr<FXBase>` and processes them in a configurable order encoded as a factoradic permutation index (0–719) stored in the `fxOrder` parameter. Each effect reads its own parameters from APVTS in its `updateParameters()` override.

**Effects**: Distortion (Tanh/Tube/Hard Clip/Fuzz/Bitcrush/Tape/Wavefolder), Compressor (soft-knee, parallel mix), Parametric EQ (3-band: low shelf, mid peak, high shelf), Chorus/Flanger, Delay (tempo sync, ping-pong with width, BBD mode), Reverb (Room/Hall/Plate/Spring with IIR damping filter).

The UI uses `FXModulePanel` subclasses styled as eurorack modules with drag-and-drop reordering via `DragAndDropContainer`/`DragAndDropTarget`.

### Parameter Flow

UI components attach to APVTS via `SliderAttachment`/`ButtonAttachment`/`ComboBoxAttachment`. In `processBlock()`, the processor reads raw parameter values and pushes them into VoiceManager and FXChain via `updateParameters()` methods.

### Voice Modes

- **Poly**: 6 voices, oldest-voice stealing
- **Mono**: single voice, last-note priority, legato (no retrigger on overlap)
- **Unison**: all 6 voices on one note, paired detune (±5/10/15ct), stereo spread

### Modulation

- **LFO** (global): routes to osc freq, pulse width, filter cutoff, amplitude; tempo-syncable
- **Poly Mod** (per-voice, Prophet-6 style): Filter Envelope and Osc2 audio as sources → Osc1 freq/shape/PW, filter cutoffs

## Tests

```bash
cmake -B build && cmake --build build --target AnalogSynthTests
./build/AnalogSynthTests

# Presets, on the whole plugin (on headless Linux: xvfb-run)
cmake --build build --target AnalogSynthPresetTests
./build/AnalogSynthPresetTests
```

`Tests/PresetTests.cpp` runs the shared preset tests of pfs-core, and checks that every factory preset is equally loud, does not clip and goes quiet after note-off.

86 test cases using Catch2 v3.5.2 (amalgamated, header-only) in `Tests/`. Covers all pure DSP and utility classes:

- **Math/Utility**: `MathHelpers` (note/freq/dB conversions), `FastMath` (exp2/exp/tan approximations), `Saturation` (softClip/warmSaturate/tapeStyle), `SmoothParam` (one-pole smoothing), `FXOrderUtils` (factoradic permutation math)
- **Oscillators**: `PolyBLEPOscillator` (all 4 waveforms, phase wrap, renderBlock), `SubOscillator` (waveforms, octave offset), `NoiseGenerator` (statistical properties, determinism)
- **Filters**: `LadderFilter` (LP behavior, resonance, 2/4-pole), `FilterEngine` (all 5 types, slope switching), `StateVariableHPF` (HP behavior, DC blocking)
- **Envelopes/Modulators**: `ADSREnvelope` (stage transitions, velocity, timing), `LFO` (all shapes, rate, phase offset), `AnalogDrift` (per-voice uniqueness, amount scaling)
- **Mixer/Routing**: `Mixer` (level mixing, soft clipping), `PolyModRouter` (isActive predicates)
- **FX**: `DistortionEffect` (enable/disable, all types), `CompressorEffect` (passthrough, finite output), `FXChain` (construction, NaN safety, ordering)
- **Sequencing**: `Arpeggiator` (Up/Down modes, octave expansion, latch, note-off cleanup)

## Conventions

- C++20, `juce::` prefix everywhere (no `using namespace juce`)
- `#pragma once` for header guards
- PascalCase classes, camelCase methods/members/constants
- All classes use `JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR`
- `float` for audio processing, `double` for phase accumulators
- JUCE 8.0.18 (upgraded from 7.0.12): existing code still uses the pre-8 `juce::Font(float)` constructors (deprecated in JUCE 8, kept for legacy metrics), `ParameterID(stringID, versionHint)`, `getPosition()` not `getCurrentPosition()` for playhead
