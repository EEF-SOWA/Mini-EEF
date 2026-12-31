cmake_minimum_required(VERSION 3.22)
project(EonMiniEEF VERSION 0.1.0)

include(CTest)
enable_testing()

include(FetchContent)
set(JUCE_SOURCE_DIR "" CACHE PATH "JUCE 8 source directory (optional)")
if (JUCE_SOURCE_DIR)
    add_subdirectory(${JUCE_SOURCE_DIR} ${CMAKE_BINARY_DIR}/juce)
else()
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.14
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

juce_add_plugin(EonMiniEEF
    COMPANY_NAME "EON Audio"
    COMPANY_COPYRIGHT "Copyright (c) 2026 EON Audio"
    BUNDLE_ID com.eeflabs.eefjp8000
    IS_SYNTH TRUE
    IS_MIDI_EFFECT FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE EEFL
    PLUGIN_CODE MnEf
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "EEF-JP8000"
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE)
juce_generate_juce_header(EonMiniEEF)

juce_add_binary_data(EonUiAssets
    SOURCES
        Assets/Fonts/IBMPlexSans-Regular.ttf
        Assets/Fonts/IBMPlexSans-SemiBold.ttf
        Assets/Fonts/OFL.txt
    NAMESPACE EonUiAssets)

target_sources(EonMiniEEF PRIVATE
    Source/PluginProcessor.cpp Source/PluginProcessor.h
    Source/PluginEditor.cpp Source/PluginEditor.h
    Source/FactoryPresets.cpp Source/FactoryPresets.h
    Source/UI/PanelStyle.cpp Source/UI/PanelStyle.h
    Source/UI/EonLookAndFeel.cpp Source/UI/EonLookAndFeel.h
    Source/UI/ControlBinder.h
    Source/UI/Sections/HeaderBar.cpp Source/UI/Sections/OscillatorSection.cpp
    Source/UI/Sections/FilterSection.cpp Source/UI/Sections/EnvelopeSection.cpp
    Source/UI/Sections/ModulationSection.cpp Source/UI/Sections/FxSection.cpp
    Source/Identifiers/ParamIDs.h)
target_compile_features(EonMiniEEF PRIVATE cxx_std_20)
target_compile_definitions(EonMiniEEF PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(EonMiniEEF PRIVATE EonUiAssets juce::juce_audio_utils juce::juce_dsp)
target_link_libraries(EonMiniEEF PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# OFL.txt is embedded in BinaryData for the UI, but the notice must also ship
# as a readable file next to the built bundles. JUCE only bundles on Apple.
if(APPLE)
    foreach(_eef_bundle_target EonMiniEEF_VST3 EonMiniEEF_AU EonMiniEEF_Standalone)
        if(TARGET ${_eef_bundle_target})
            add_custom_command(TARGET ${_eef_bundle_target} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory
                    "$<TARGET_BUNDLE_CONTENT_DIR:${_eef_bundle_target}>/Resources"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/Assets/Fonts/OFL.txt"
                    "$<TARGET_BUNDLE_CONTENT_DIR:${_eef_bundle_target}>/Resources/OFL.txt"
                COMMENT "Embedding IBM Plex Sans OFL license in ${_eef_bundle_target}"
                VERBATIM)
        endif()
    endforeach()
endif()

function(add_eef_tool target_name source_file)
    add_executable(${target_name} ${source_file})
    target_compile_features(${target_name} PRIVATE cxx_std_20)
    target_compile_definitions(${target_name} PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_include_directories(${target_name} PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/EonMiniEEF_artefacts/JuceLibraryCode)
    target_link_libraries(${target_name} PRIVATE EonMiniEEF EonUiAssets juce::juce_audio_utils juce::juce_dsp ${ARGN})
endfunction()

# Small offline renderer used by CI/design reviews to verify the editor skin
# without opening a DAW. It never participates in the plugin targets.
# Renders the editor at an arbitrary window size passed on the command line, so
# any supported size can be checked without adding a target per size.  It exits
# with 2 when the requested size is below the editor's resize limits, so a
# clamped render can never be mistaken for a passing one.
add_eef_tool(EonMiniEEF_UISnapshotAt tools/UiSnapshotAt.cpp)
add_eef_tool(EonMiniEEF_UIStyleTile tools/UiStyleTile.cpp)

# Headless checks for factory patch state and an exporter for versioned
# .eonpreset files distributed with the source tree.
add_eef_tool(EonMiniEEF_PresetSmoke tools/PresetSmoke.cpp)

add_eef_tool(EonMiniEEF_FactoryPresetExport tools/ExportFactoryPresets.cpp)

# Fast, headless regression checks.  These are intentionally registered with
# CTest so CI can run `ctest --test-dir Build -C Release --output-on-failure`
# without launching a host or opening a plugin window.
add_test(NAME preset_state_and_audio_smoke
    COMMAND $<TARGET_FILE:EonMiniEEF_PresetSmoke>)
set_tests_properties(preset_state_and_audio_smoke PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# Guard the audio callback against accidentally falling back to JUCE
# Synthesiser entry points that acquire a CriticalSection internally.
add_test(NAME realtime_audio_contract
    COMMAND ${CMAKE_COMMAND}
        -DPROCESSOR_SOURCE=${CMAKE_CURRENT_SOURCE_DIR}/Source/PluginProcessor.cpp
        -P ${CMAKE_CURRENT_SOURCE_DIR}/tools/RealtimeAudioContract.cmake)

find_package(Python3 COMPONENTS Interpreter QUIET)
if (Python3_Interpreter_FOUND)
    add_test(NAME dsp_numeric_sanity
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/run_dsp_sanity.py")
    set_tests_properties(dsp_numeric_sanity PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endif()

# Sweeps a sine through the real voice and measures how much of it folds back
# below Nyquist, per sample rate and per oversampling mode.  This is the
# measurement DESIGN.md asks for under "음질 계측": it quantifies the PolyBLEP
# response instead of asserting it.  Not registered with CTest: it prints a
# table, and the numbers move with every DSP change, so it belongs to a report
# rather than to a pass/fail gate.
add_eef_tool(EonMiniEEF_SawSweep tools/SawSweep.cpp)

# Times the real processBlock() under a worst-case voice load.  The older
# cpu-smoke in run_dsp_sanity.py times a Python re-implementation, which says
# nothing about the shipping code; this one calls the processor.
add_eef_tool(EonMiniEEF_CpuProbe tools/CpuProbe.cpp)

# Offline WAV renderer for ears-on verification without a DAW.  Renders a
# 4-note chord through the selected factory preset so users can listen to the
# synth offline.  Run: EonMiniEEF_RenderWav <preset 0-33> <out.wav>
add_eef_tool(EonMiniEEF_RenderWav tools/RenderWav.cpp juce::juce_audio_formats)

# Roadmap step A: drive-stage THD/harmonic baseline.  Run directly:
#   ./Build-Git2/EonMiniEEF_ThdProbe
add_eef_tool(EonMiniEEF_ThdProbe tools/ThdProbe.cpp)

# Per-waveform harmonic baseline.  Unlike ThdProbe, which drives a sine to
# isolate the saturation stage, this one renders each oscillator shape on its
# own so the saw / square / triangle spectra have a recorded reference.  The
# gates only assert that the measurement is sound and reproducible; the
# numbers are the baseline that later waveform work is compared against.
add_eef_tool(EonMiniEEF_WaveHarmonics tools/WaveHarmonics.cpp)

add_test(NAME wave_harmonic_baseline
    COMMAND $<TARGET_FILE:EonMiniEEF_WaveHarmonics>)

# Pitch bend +/-2 semitones and CC64 sustain. Headless processor render.
add_eef_tool(EonMiniEEF_MidiContract tools/MidiContract.cpp)
add_test(NAME midi_contract COMMAND $<TARGET_FILE:EonMiniEEF_MidiContract>)
set_tests_properties(wave_harmonic_baseline PROPERTIES
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")

# Editor geometry, caption fit and value text at every supported window size.
add_eef_tool(EonMiniEEF_EditorContract tools/EditorContract.cpp)
add_test(NAME editor_contract COMMAND $<TARGET_FILE:EonMiniEEF_EditorContract>)
