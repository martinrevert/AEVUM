#include "../PluginProcessor.h"
#include "../Parameters/ParameterIDs.h"
#include <juce_events/juce_events.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>

namespace
{
    thread_local bool gTrackAudioAllocs = false;
    std::atomic<size_t> gAudioThreadAllocCount { 0 };
}

void* operator new(std::size_t size)
{
    if (gTrackAudioAllocs)
        gAudioThreadAllocCount.fetch_add(1, std::memory_order_relaxed);
    if (void* p = std::malloc(size))
        return p;
    throw std::bad_alloc();
}

void operator delete(void* ptr) noexcept
{
    std::free(ptr);
}

void operator delete(void* ptr, std::size_t) noexcept
{
    std::free(ptr);
}

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    aevum::AEVUMProcessor processor;

    // Optional: export all 120 canonical JSON presets to disk
    if (argc >= 3 && std::string(argv[1]) == "--export-presets")
    {
        const juce::String rawArg = juce::String::fromUTF8(argv[2]);
        const juce::File outDir = juce::File::isAbsolutePath(rawArg)
                                      ? juce::File(rawArg)
                                      : juce::File::getCurrentWorkingDirectory().getChildFile(rawArg);
        if (!processor.getPresetManager().exportFactoryBankToDirectory(outDir))
        {
            std::cerr << "ERROR: Failed to export 120 factory presets to " << outDir.getFullPathName() << "\n";
            return 1;
        }
        std::cout << "Exported 120 canonical JSON presets to: " << outDir.getFullPathName() << "\n";
    }

    // 1. Validate all 120 factory presets load cleanly
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        processor.setCurrentProgram(i);

    // 2. Benchmark worst-case Melodic Techno patch (Preset 120: 8-voice unison + full Master FX + Lorenz)
    constexpr double kSampleRate = 48000.0;
    constexpr int kBlockSize = 64;
    constexpr int kWarmupBlocks = 500;
    constexpr int kBenchBlocks = 10000; // 640,000 samples = 13.3333 seconds of audio

    processor.setPlayConfigDetails(0, 2, kSampleRate, kBlockSize);
    processor.prepareToPlay(kSampleRate, kBlockSize);
    processor.setCurrentProgram(119); // #120 Infinity Void Drop (8-voice unison, Lorenz, OTT, 4x Sat, Delay, Dattorro)

    juce::AudioBuffer<float> buffer(2, kBlockSize);
    juce::MidiBuffer midi;

    // Trigger 4-note polyphonic chord (32 unison sub-oscillators simultaneously)
    midi.addEvent(juce::MidiMessage::noteOn(1, 45, 0.9f), 0);
    midi.addEvent(juce::MidiMessage::noteOn(1, 52, 0.9f), 0);
    midi.addEvent(juce::MidiMessage::noteOn(1, 57, 0.9f), 0);
    midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.9f), 0);
    processor.processBlock(buffer, midi);
    midi.clear();

    // Warmup
    for (int b = 0; b < kWarmupBlocks; ++b)
        processor.processBlock(buffer, midi);

    // Real-time measurement + strict zero-allocation check
    gAudioThreadAllocCount.store(0, std::memory_order_relaxed);
    double sumSq = 0.0;
    bool hasInvalidFloat = false;

    const auto tStart = std::chrono::steady_clock::now();
    gTrackAudioAllocs = true;

    for (int b = 0; b < kBenchBlocks; ++b)
    {
        processor.processBlock(buffer, midi);

        const float* ch0 = buffer.getReadPointer(0);
        const float* ch1 = buffer.getReadPointer(1);
        for (int s = 0; s < kBlockSize; ++s)
        {
            const float l = ch0[s];
            const float r = ch1[s];
            if (!std::isfinite(l) || !std::isfinite(r))
                hasInvalidFloat = true;
            sumSq += static_cast<double>(l) * l + static_cast<double>(r) * r;
        }
    }

    gTrackAudioAllocs = false;
    const auto tEnd = std::chrono::steady_clock::now();

    const double elapsedSec = std::chrono::duration<double>(tEnd - tStart).count();
    const double audioSec = static_cast<double>(kBenchBlocks * kBlockSize) / kSampleRate;
    const double cpuPercent = (elapsedSec / audioSec) * 100.0;
    const double rms = std::sqrt(sumSq / static_cast<double>(kBenchBlocks * kBlockSize * 2));
    const size_t allocs = gAudioThreadAllocCount.load(std::memory_order_relaxed);

    std::cout << "=== AEVUM REAL-TIME BENCHMARK (48 kHz / 64 samples / 4-note 8x Unison + Full FX) ===\n";
    std::cout << "Audio simulated : " << audioSec << " s (" << kBenchBlocks << " blocks)\n";
    std::cout << "Elapsed CPU time: " << elapsedSec << " s\n";
    std::cout << "Single-core CPU : " << cpuPercent << " %\n";
    std::cout << "Output RMS      : " << rms << "\n";
    std::cout << "Audio Allocs    : " << allocs << "\n";
    std::cout << "NaN / Inf found : " << (hasInvalidFloat ? "YES" : "NO") << "\n";

    if (allocs > 0 || hasInvalidFloat || rms <= 1.0e-5)
    {
        std::cerr << "FAIL: Real-time safety or signal integrity check failed.\n";
        return 2;
    }
    if (cpuPercent >= 25.0)
    {
        std::cerr << "WARNING: Single-core CPU exceeded 25% target (" << cpuPercent << "%).\n";
        return 3;
    }

    std::cout << "PASS: Zero audio-thread allocations, clean signal, CPU < 25% target.\n";
    return 0;
}
