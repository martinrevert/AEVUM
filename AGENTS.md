# AGENTS.md — ÆVUM (Melodic Techno VSTi Synthesizer)

This file provides essential context, conventions, and build instructions for AI agents working on **ÆVUM**.
For full DSP, UI/UX, and preset specifications, always consult [.skills/SKILL.md](.skills/SKILL.md).

---

## 1. Tech Stack & Dependencies
- **Language**: C++20 (`CMAKE_CXX_STANDARD 20`, extensions OFF)
- **Framework**: **JUCE 9.0.5** (fetched via CMake `FetchContent` from `https://github.com/juce-framework/JUCE.git`, tag `9.0.5`, or overridden with `-DJUCE_DIR=<path>`)
- **Target Platform**: Windows x64 (`Visual Studio 17 2022`, `-A x64`)
- **Formats**: `VST3` and `Standalone`
- **Release Compiler Flags (MSVC)**: `/O2 /fp:fast /arch:AVX2 /W4 /MP`

---

## 2. Directory Architecture
```text
Source/
├── Audio/
│   ├── DSP/               # ZDF SVF, Oscillators, Saturators, Dattorro Reverb, OTT, DSPUtils.h
│   ├── SynthVoice.h/.cpp  # Polyphonic voice (juce::SynthesiserVoice)
│   └── SynthSound.h       # juce::SynthesiserSound
├── Sweeper/               # Kinetic Spectral Sweep Engine (2D/3D physics, audio-reactive, Lorenz)
├── Parameters/            # ParameterIDs.h, ParameterLayout.h/.cpp (APVTS + SmoothedParameterBank)
├── Presets/               # PresetManager, JSON/XML schema, 120-preset Factory Bank
├── UI/                    # CyberAnalogLookAndFeel, KineticXYPadComponent (OpenGL), PBR knobs, OLED
├── PluginProcessor.h/.cpp # AEVUMProcessor (APVTS, Synthesiser, processBlock)
└── PluginEditor.h/.cpp    # AEVUMEditor
```

---

## 3. Critical Real-Time Audio Rules (`processBlock` / `renderNextBlock`)
1. **Zero Dynamic Allocations**: Never call `new`, `malloc`, `std::vector::resize`, `std::string`, or `juce::String` on the audio thread. Pre-allocate all buffers, delay lines, and tables in `prepareToPlay` / `prepare`.
2. **Zero Blocking**: Never use `std::mutex`, `std::lock_guard`, disk I/O, or OS calls on the audio thread.
3. **GUI ↔ Audio Communication**: Use `juce::AudioProcessorValueTreeState` (APVTS) with atomic relaxed loads (`apvts.getRawParameterValue(id)->load(std::memory_order_relaxed)`).
4. **Zipper-Free Smoothing**: Smooth continuous gain, cutoff, resonance, and modulation parameters with `juce::SmoothedValue`.
5. **Denormal Protection**: Always place `juce::ScopedNoDenormals noDenormals;` at the start of `processBlock`.
6. **Direct JUCE Module Headers**: Include modular headers directly (e.g. `<juce_audio_processors/juce_audio_processors.h>`, `<juce_dsp/juce_dsp.h>`). Do **not** use `JuceHeader.h`.

---

## 4. Build Instructions (Windows x64)
CMake is located in Visual Studio 2022 BuildTools:
`C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe`

### Configure
```powershell
& "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" `
  -B build_x64 -G "Visual Studio 17 2022" -A x64 `
  -DCMAKE_POLICY_DEFAULT_CMP0141=NEW `
  -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded
```

### Build (Release)
```powershell
& "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" `
  --build build_x64 --config Release --target AEVUM_VST3 AEVUM_Standalone --parallel
```

### Non-ASCII Workspace Path (`ÆVUM`) Notes
Because the workspace folder contains `Æ`, Windows ANSI `argv` tools in JUCE (`juceaide.exe`, `juce_vst3_helper.exe`) can fail when given absolute paths containing `Æ`:
- `CMakeLists.txt` sets `GIT_SUBMODULES ""` in `FetchContent_Declare`, omits `juce_generate_juce_header(AEVUM)`, and sets `VST3_AUTO_MANIFEST FALSE`.
- In JUCE 9.0.5, `juceaide.exe rcfile` runs at **configure time**. The cleanest way to configure and build on Windows is via a temporary ASCII `subst` drive (`V:`):
  ```powershell
  subst V: "C:\Users\marti\StudioProjects\ÆVUM"
  & "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" `
    -S V:\ -B V:\build_x64 -G "Visual Studio 17 2022" -A x64 `
    -DCMAKE_POLICY_DEFAULT_CMP0141=NEW `
    -DCMAKE_MSVC_DEBUG_INFORMATION_FORMAT=Embedded
  & "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" `
    --build V:\build_x64 --config Release --target AEVUM_VST3 AEVUM_Standalone --parallel
  subst V: /D
  ```

---

## 5. Modular Roadmap Status
- **Phase 1**: Scaffolding, CMake (Windows x64), JUCE 9.0.5, APVTS & `SmoothedParameterBank` — **Completed**
- **Phase 2**: Oscillator Engine (Carrier + Cross-FM + Analog Noise + Unison + Dual-Voice Rolling Bass) — **Completed**
- **Phase 3**: ZDF SVF (Andy Simper TPT) & Kinetic Spectral Sweep Engine — **Completed**
- **Phase 4**: Master FX Rack (OTT Multiband, 4x Oversampled Saturator, Ping-Pong Delay, Dattorro Reverb) — **Completed**
- **Phase 5**: Cyber-Analog PBR UI & OpenGL `KineticXYPadComponent` — **Completed**
- **Phase 6**: `PresetManager`, 120 Canonical Factory Presets, & Real-Time CPU Benchmarking (<5% @ 64 samples) — **Completed** (`2.84%` single-core @ 48kHz/64smp, `0` audio-thread allocs)
