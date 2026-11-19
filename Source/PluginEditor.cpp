#include "PluginEditor.h"
#include "Parameters/ParameterIDs.h"

namespace aevum
{
    namespace
    {
        juce::Rectangle<int> getPanelOscA()    { return { 16,  84, 320, 178 }; }
        juce::Rectangle<int> getPanelOscB()    { return { 16, 272, 320, 198 }; }
        juce::Rectangle<int> getPanelAdsr()    { return { 16, 480, 320, 164 }; }
        juce::Rectangle<int> getPanelKinetic() { return { 348, 84, 412, 386 }; }
        juce::Rectangle<int> getPanelFilter()  { return { 348, 480, 412, 164 }; }
        juce::Rectangle<int> getPanelFx()      { return { 772, 84, 292, 560 }; }
    } // namespace

    AEVUMEditor::AEVUMEditor(AEVUMProcessor& processor)
        : AudioProcessorEditor(&processor),
          audioProcessor(processor),
          oledDisplay(processor),
          kineticPad(processor.getAPVTS(), processor.getKineticSweeper())
    {
        setLookAndFeel(&cyberLookAndFeel);
        setSize(1080, 660);

        addAndMakeVisible(oledDisplay);
        addAndMakeVisible(kineticPad);

        // Factory Preset Browser (120 Canonical Presets grouped by 4 Families)
        auto* rootMenu = presetBox.getRootMenu();
        const auto& bank = presets::getFactoryPresets();
        for (int fam = 0; fam < 4; ++fam)
        {
            juce::PopupMenu subMenu;
            for (int i = 0; i < presets::PresetManager::kNumFactoryPresets; ++i)
            {
                const auto& p = bank[static_cast<size_t>(i)];
                if (static_cast<int>(p.family) == fam)
                    subMenu.addItem(i + 1, juce::String(p.id).paddedLeft('0', 3) + " - " + juce::String(p.name));
            }
            rootMenu->addSubMenu(presets::familyDisplayName(static_cast<presets::PresetFamily>(fam)), subMenu);
        }
        presetBox.setSelectedId(audioProcessor.getPresetManager().getCurrentPresetIndex() + 1, juce::dontSendNotification);
        presetBox.onChange = [this]()
        {
            const int id = presetBox.getSelectedId();
            if (id > 0)
                audioProcessor.getPresetManager().loadFactoryPreset(id - 1);
        };
        addAndMakeVisible(presetBox);

        prevPresetButton.onClick = [this]()
        {
            audioProcessor.getPresetManager().loadPreviousPreset();
            presetBox.setSelectedId(audioProcessor.getPresetManager().getCurrentPresetIndex() + 1, juce::dontSendNotification);
        };
        nextPresetButton.onClick = [this]()
        {
            audioProcessor.getPresetManager().loadNextPreset();
            presetBox.setSelectedId(audioProcessor.getPresetManager().getCurrentPresetIndex() + 1, juce::dontSendNotification);
        };
        addAndMakeVisible(prevPresetButton);
        addAndMakeVisible(nextPresetButton);

        auto& apvts = audioProcessor.getAPVTS();

        oscAWaveBox.addItemList({
            "Analog Saw (Diva VCO)",
            "MB SuperSaw (Anyma)",
            "Harmonic PWM Pulse",
            "Hard-Sync Screamer",
            "Vocal Formant Choir",
            "Acid Wavefold"
        }, 1);
        addAndMakeVisible(oscAWaveBox);
        oscAWaveAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, params::oscAWaveform, oscAWaveBox);

        oscBWaveBox.addItemList({
            "MB Triangle Metal",
            "Pure Sub Sine",
            "Analog Saw",
            "Inharmonic Bell FM",
            "Ring Mod Industrial"
        }, 1);
        addAndMakeVisible(oscBWaveBox);
        oscBWaveAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            apvts, params::oscBWaveform, oscBWaveBox);

        // Osc A
        initKnob(kOscAUnison, params::oscAUnisonVoices, "UNISON");
        initKnob(kOscADetune, params::oscAUnisonDetune, "DETUNE");
        initKnob(kOscASpread, params::oscAUnisonSpread, "SPREAD");
        initKnob(kOscALevel,  params::oscALevel,        "LEVEL");

        // Osc B, Sub-Body & Noise (6 knobs in 2x3 grid)
        initKnob(kOscBSemi,    params::oscBSemitones,  "SEMI");
        initKnob(kOscBFm,      params::oscBFmAmount,   "CROSS-FM", true);
        initKnob(kOscBLevel,   params::oscBLevel,      "OSC B");
        initKnob(kSubLevel,    params::subLevel,       "SUB -12", true);
        initKnob(kNoiseLevel,  params::noiseLevel,     "AIR NOISE");
        initKnob(kNoiseToFilt, params::noiseToFilter,  "N->FILT", true);

        // ADSR
        initKnob(kAttack,  params::ampAttack,  "ATTACK");
        initKnob(kDecay,   params::ampDecay,   "DECAY");
        initKnob(kSustain, params::ampSustain, "SUSTAIN");
        initKnob(kRelease, params::ampRelease, "RELEASE");

        // Kinetic Sweeper & Rhythmic Stutter Chopper
        initKnob(kInertia,      params::kineticInertia,  "INERTIA", true);
        initKnob(kReactive,     params::kineticReactive, "REACTIVE", true);
        initKnob(kCurve,        params::kineticCurve,    "CURVE", true);
        initKnob(kStutterDepth, params::stutterDepth,    "STUTTER", false);
        initKnob(kStutterRate,  params::stutterRate,     "STUT RATE", false);

        // ZDF Filter + Filter Envelope
        initKnob(kCutoff,    params::filterCutoff,    "CUTOFF");
        initKnob(kResonance, params::filterResonance, "RESONANCE");
        initKnob(kMorph,     params::filterMorph,     "MORPH");
        initKnob(kFilterEnv, params::filterEnvAmount, "ENV MOD", true);

        // Master FX & Output
        initKnob(kOtt,        params::ottAmount,   "OTT SHEEN");
        initKnob(kSatDrive,   params::satDrive,    "4X DRIVE", true);
        initKnob(kDelayMix,   params::delayMix,    "PING-PONG");
        initKnob(kRevMix,     params::reverbMix,   "DATTORRO");
        initKnob(kRevDecay,   params::reverbDecay, "REV DECAY");
        initKnob(kMasterGain, params::masterGain,  "MASTER", true);
    }

    AEVUMEditor::~AEVUMEditor()
    {
        setLookAndFeel(nullptr);
    }

    void AEVUMEditor::initKnob(KnobControl& ctrl, const char* paramId, const juce::String& title, bool amberAccent)
    {
        ctrl.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        ctrl.slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 14);
        ctrl.slider.setColour(juce::Slider::rotarySliderFillColourId,
                              amberAccent ? ui::CyberAnalogLookAndFeel::kAmberOled
                                          : ui::CyberAnalogLookAndFeel::kCyanNeon);
        addAndMakeVisible(ctrl.slider);

        ctrl.label.setText(title, juce::dontSendNotification);
        ctrl.label.setJustificationType(juce::Justification::centred);
        ctrl.label.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        ctrl.label.setColour(juce::Label::textColourId, ui::CyberAnalogLookAndFeel::kTextMuted);
        addAndMakeVisible(ctrl.label);

        ctrl.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            audioProcessor.getAPVTS(), paramId, ctrl.slider);
    }

    void AEVUMEditor::layoutKnobGrid(juce::Rectangle<int> area, std::initializer_list<KnobControl*> knobs, int cols)
    {
        const int count = static_cast<int>(knobs.size());
        const int rows = std::max(1, (count + cols - 1) / cols);
        const int cellW = area.getWidth() / cols;
        const int cellH = area.getHeight() / rows;

        int idx = 0;
        for (auto* k : knobs)
        {
            const int r = idx / cols;
            const int c = idx % cols;
            auto cell = juce::Rectangle<int>(area.getX() + c * cellW,
                                             area.getY() + r * cellH,
                                             cellW, cellH).reduced(3);
            k->label.setBounds(cell.removeFromTop(13));
            k->slider.setBounds(cell);
            ++idx;
        }
    }

    void AEVUMEditor::paint(juce::Graphics& g)
    {
        g.fillAll(ui::CyberAnalogLookAndFeel::kChassisDark);

        // Header Bar
        auto header = juce::Rectangle<float>(16.0f, 12.0f, static_cast<float>(getWidth() - 32), 60.0f);
        ui::CyberAnalogLookAndFeel::drawBrushedChassis(g, header, 6.0f);

        g.setColour(ui::CyberAnalogLookAndFeel::kCyanNeon);
        g.setFont(juce::FontOptions(26.0f, juce::Font::bold));
        g.drawText(juce::String::fromUTF8("\xc3\x86VUM"), 30, 16, 150, 32, juce::Justification::centredLeft);

        g.setColour(ui::CyberAnalogLookAndFeel::kTextMuted);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText("CYBER-ANALOG KINETIC SYNTHESIZER", 32, 46, 280, 16, juce::Justification::centredLeft);

        auto drawSection = [&](juce::Rectangle<int> r, const juce::String& title)
        {
            const auto rf = r.toFloat();
            ui::CyberAnalogLookAndFeel::drawBrushedChassis(g, rf, 6.0f);
            ui::CyberAnalogLookAndFeel::drawHexScrew(g, rf.getX() + 10.0f, rf.getY() + 10.0f, 3.8f);
            ui::CyberAnalogLookAndFeel::drawHexScrew(g, rf.getRight() - 10.0f, rf.getY() + 10.0f, 3.8f);

            g.setColour(ui::CyberAnalogLookAndFeel::kCyanNeon.withAlpha(0.85f));
            g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
            g.drawText(title, r.getX() + 22, r.getY() + 5, r.getWidth() - 44, 18, juce::Justification::centredLeft);
        };

        drawSection(getPanelOscA(),    "OSC A // SUPERSAW CARRIER & UNISON");
        drawSection(getPanelOscB(),    "OSC B // CROSS-FM, SUB -12 & AIR NOISE");
        drawSection(getPanelAdsr(),    "AMP & FILTER ENVELOPE // ADSR");
        drawSection(getPanelKinetic(), "KINETIC SWEEP & STUTTER CHOPPER");
        drawSection(getPanelFilter(),  "ZDF SVF // ANDY SIMPER TPT + ENV");
        drawSection(getPanelFx(),      "MASTER FX RACK & DIMENSION");
    }

    void AEVUMEditor::resized()
    {
        prevPresetButton.setBounds(336, 26, 28, 30);
        presetBox.setBounds(368, 26, 290, 30);
        nextPresetButton.setBounds(662, 26, 28, 30);

        oledDisplay.setBounds(getWidth() - 376, 18, 348, 48);

        // Osc A
        auto pOscA = getPanelOscA().reduced(10);
        pOscA.removeFromTop(22);
        oscAWaveBox.setBounds(pOscA.removeFromTop(26).reduced(2, 0));
        pOscA.removeFromTop(4);
        layoutKnobGrid(pOscA, { &kOscAUnison, &kOscADetune, &kOscASpread, &kOscALevel }, 4);

        // Osc B, Sub & Noise (2x3 grid)
        auto pOscB = getPanelOscB().reduced(10);
        pOscB.removeFromTop(22);
        oscBWaveBox.setBounds(pOscB.removeFromTop(26).reduced(2, 0));
        pOscB.removeFromTop(4);
        layoutKnobGrid(pOscB, { &kOscBSemi, &kOscBFm, &kOscBLevel, &kSubLevel, &kNoiseLevel, &kNoiseToFilt }, 3);

        // ADSR
        auto pAdsr = getPanelAdsr().reduced(10);
        pAdsr.removeFromTop(22);
        layoutKnobGrid(pAdsr, { &kAttack, &kDecay, &kSustain, &kRelease }, 4);

        // Kinetic XY Pad + Physics & Stutter Chopper Knobs (5 knobs)
        auto pKin = getPanelKinetic().reduced(10);
        pKin.removeFromTop(22);
        auto kinKnobs = pKin.removeFromBottom(102);
        pKin.removeFromBottom(6);
        kineticPad.setBounds(pKin);
        layoutKnobGrid(kinKnobs, { &kInertia, &kReactive, &kCurve, &kStutterDepth, &kStutterRate }, 5);

        // ZDF Filter + Filter Envelope (4 knobs)
        auto pFilt = getPanelFilter().reduced(10);
        pFilt.removeFromTop(22);
        layoutKnobGrid(pFilt, { &kCutoff, &kResonance, &kMorph, &kFilterEnv }, 4);

        // Master FX Rack
        auto pFx = getPanelFx().reduced(10);
        pFx.removeFromTop(22);
        layoutKnobGrid(pFx, { &kOtt, &kSatDrive, &kDelayMix, &kRevMix, &kRevDecay, &kMasterGain }, 2);
    }
} // namespace aevum
