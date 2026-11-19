cmake_minimum_required(VERSION 3.22)

project(AEVUM VERSION 1.0.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Option to use a local JUCE checkout instead of downloading via FetchContent
set(JUCE_DIR "" CACHE PATH "Optional path to a local JUCE repository")

if(JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(STATUS "Using local JUCE at: ${JUCE_DIR}")
    add_subdirectory("${JUCE_DIR}" JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    message(STATUS "Fetching JUCE 9.0.5 via FetchContent...")
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        9.0.5
        GIT_SHALLOW    TRUE
        GIT_SUBMODULES ""
    )
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(AEVUM
    COMPANY_NAME                "AEVUM Audio"
    BUNDLE_ID                   "com.aevumaudio.aevum"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    Aevm
    PLUGIN_CODE                 Aev1
    FORMATS                     VST3 Standalone
    VST3_AUTO_MANIFEST          FALSE
    PRODUCT_NAME                "AEVUM"
)

target_sources(AEVUM
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
        Source/Audio/SynthSound.h
        Source/Audio/SynthVoice.h
        Source/Audio/SynthVoice.cpp
        Source/Audio/DSP/DSPUtils.h
        Source/Audio/DSP/OscillatorEngine.h
        Source/Audio/DSP/ZeroDelaySVF.h
        Source/Audio/DSP/MultibandOTT.h
        Source/Audio/DSP/OversampledSaturator.h
        Source/Audio/DSP/PingPongDelay.h
        Source/Audio/DSP/DattorroReverb.h
        Source/Audio/DSP/MasterFXRack.h
        Source/Sweeper/KineticSweeper.h
        Source/Sweeper/KineticSweeper.cpp
        Source/UI/CyberAnalogLookAndFeel.h
        Source/UI/CyberAnalogLookAndFeel.cpp
        Source/UI/KineticXYPadComponent.h
        Source/UI/KineticXYPadComponent.cpp
        Source/UI/OLEDDisplayComponent.h
        Source/Presets/PresetSchema.h
        Source/Presets/FactoryPresets.h
        Source/Presets/PresetManager.h
        Source/Presets/PresetManager.cpp
        Source/Parameters/ParameterIDs.h
        Source/Parameters/ParameterLayout.h
        Source/Parameters/ParameterLayout.cpp
)

target_include_directories(AEVUM
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(AEVUM
    PUBLIC
        JUCE_ASIO=1
        JUCE_WASAPI=1
        JUCE_DIRECTSOUND=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_PLUGIN_IS_SYNTH=1
        NEEDS_MIDI_INPUT=1
        IS_AUTOMATABLE=1
)

if(MSVC)
    target_compile_options(AEVUM
        PRIVATE
            $<$<CONFIG:Release>:/O2 /fp:fast /arch:AVX2>
            $<$<CONFIG:RelWithDebInfo>:/O2 /fp:fast /arch:AVX2>
            /W4
            /MP
    )
else()
    target_compile_options(AEVUM
        PRIVATE
            $<$<CONFIG:Release>:-O3 -ffast-math -mavx2>
            -Wall
            -Wextra
    )
endif()

target_link_libraries(AEVUM
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_opengl
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Real-time CPU & Zero-Allocation Benchmark + Factory Preset Exporter
add_executable(AEVUM_Benchmark
    Source/Benchmark/RealtimeBenchmark.cpp
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
    Source/Audio/SynthSound.h
    Source/Audio/SynthVoice.h
    Source/Audio/SynthVoice.cpp
    Source/Audio/DSP/DSPUtils.h
    Source/Audio/DSP/OscillatorEngine.h
    Source/Audio/DSP/ZeroDelaySVF.h
    Source/Audio/DSP/MultibandOTT.h
    Source/Audio/DSP/OversampledSaturator.h
    Source/Audio/DSP/PingPongDelay.h
    Source/Audio/DSP/DattorroReverb.h
    Source/Audio/DSP/MasterFXRack.h
    Source/Sweeper/KineticSweeper.h
    Source/Sweeper/KineticSweeper.cpp
    Source/UI/CyberAnalogLookAndFeel.h
    Source/UI/CyberAnalogLookAndFeel.cpp
    Source/UI/KineticXYPadComponent.h
    Source/UI/KineticXYPadComponent.cpp
    Source/UI/OLEDDisplayComponent.h
    Source/Presets/PresetSchema.h
    Source/Presets/FactoryPresets.h
    Source/Presets/PresetManager.h
    Source/Presets/PresetManager.cpp
    Source/Parameters/ParameterIDs.h
    Source/Parameters/ParameterLayout.h
    Source/Parameters/ParameterLayout.cpp
)

target_include_directories(AEVUM_Benchmark PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Source)

target_compile_definitions(AEVUM_Benchmark PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_STANDALONE_APPLICATION=1
    JucePlugin_Name="AEVUM"
)

if(MSVC)
    target_compile_options(AEVUM_Benchmark PRIVATE
        $<$<CONFIG:Release>:/O2 /fp:fast /arch:AVX2>
        /W4 /MP
    )
endif()

target_link_libraries(AEVUM_Benchmark PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_opengl
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
)
