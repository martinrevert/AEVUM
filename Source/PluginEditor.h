#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "UI/CyberAnalogLookAndFeel.h"
#include "UI/KineticXYPadComponent.h"
#include "UI/OLEDDisplayComponent.h"
#include <memory>
#include <vector>

namespace aevum
{
    class AEVUMEditor final : public juce::AudioProcessorEditor
    {
    public:
        explicit AEVUMEditor(AEVUMProcessor& processor);
        ~AEVUMEditor() override;

        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        struct KnobControl
        {
            juce::Slider slider;
            juce::Label label;
            std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        };

        AEVUMProcessor& audioProcessor;
        ui::CyberAnalogLookAndFeel cyberLookAndFeel;
        ui::OLEDDisplayComponent oledDisplay;
        ui::KineticXYPadComponent kineticPad;

        juce::ComboBox presetBox;
        juce::TextButton prevPresetButton { "<" };
        juce::TextButton nextPresetButton { ">" };

        juce::ComboBox oscAWaveBox;
        juce::ComboBox oscBWaveBox;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> oscAWaveAttach;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> oscBWaveAttach;

        // Oscillators & Envelope
        KnobControl kOscAUnison, kOscADetune, kOscASpread, kOscALevel;
        KnobControl kOscBSemi, kOscBFm, kOscBLevel, kSubLevel, kNoiseLevel, kNoiseToFilt;
        KnobControl kAttack, kDecay, kSustain, kRelease;

        // Filter & Kinetic Sweeper + Rhythmic Stutter Chopper
        KnobControl kCutoff, kResonance, kMorph, kFilterEnv;
        KnobControl kInertia, kReactive, kCurve, kStutterDepth, kStutterRate;

        // Master FX & Output
        KnobControl kOtt, kSatDrive, kDelayMix, kRevMix, kRevDecay, kMasterGain;

        void initKnob(KnobControl& ctrl, const char* paramId, const juce::String& title, bool amberAccent = false);
        void layoutKnobGrid(juce::Rectangle<int> area, std::initializer_list<KnobControl*> knobs, int cols);

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AEVUMEditor)
    };
} // namespace aevum
