cmake_minimum_required(VERSION 3.22)

project(LJuno116 VERSION 0.99.70 LANGUAGES C CXX)

# Keep the Windows plug-in self-contained: all project and JUCE targets use
# the static MSVC C/C++ runtime instead of requiring the VC Redistributable.
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)

set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.15
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_binary_data(LJuno116PresetData
    SOURCES
        "LJuno-116.jsfx.rpl"
        "Help/LJuno116Help.html"
)

juce_add_plugin(LJuno116
    COMPANY_NAME "Lo-lo"
    BUNDLE_ID "org.lolo.ljuno116"
    PLUGIN_MANUFACTURER_CODE LoLo
    PLUGIN_CODE Lj16
    FORMATS VST3
    PRODUCT_NAME "LJuno-116"
    DESCRIPTION "Accessible polyphonic synthesizer"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(LJuno116 PRIVATE
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/IncrementalParameterSearch.h
    Source/ParameterSearchKey.h
    Source/ParameterKeyboardTheme.h
    Source/ShortcutPreferences.h
    Source/ShortcutEditorPanel.h
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/MidiStepEntryQueue.h
    Source/MidiCommandRouter.h
    Source/ParameterCatalog.cpp
    Source/ParameterCatalog.h
    Source/PresetManager.cpp
    Source/PresetManager.h
    Source/SynthEngine.cpp
    Source/SynthEngine.h
    Source/LinkedFilterCutoff.h
    Source/WarmFilter.h
    Source/Biscot/SidFilterCore.h
    Source/Biscot/SidLiveFilterCore.h
    Source/Biscot/SidExactMemo.h
    Source/ChipNoiseState.h
    Source/HostPlayLfoReset.h
    Source/FreeLfoRandom.h
    Source/KeyboardScale.h
    Source/TriangleTine.h
    Source/ScreenReaderAnnouncer.cpp
    Source/ScreenReaderAnnouncer.h
    Source/SequencerState.cpp
    Source/SequencerState.h
    Source/SongArrangement.cpp
    Source/SongArrangement.h
    Source/SongEditor.cpp
    Source/GeneratedParameters.h
    Source/GeneratedPages.h
)

target_compile_features(LJuno116 PRIVATE cxx_std_20)

target_compile_definitions(LJuno116
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(LJuno116
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        LJuno116PresetData
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(WIN32)
    target_link_libraries(LJuno116 PRIVATE Uiautomationcore OleAut32)
endif()

option(LJUNO_BUILD_SMOKE_TEST "Build the offline DSP smoke test" ON)

if(LJUNO_BUILD_SMOKE_TEST)
    juce_add_console_app(LJuno116SmokeTest PRODUCT_NAME "LJuno-116 DSP Smoke Test")
    target_sources(LJuno116SmokeTest PRIVATE Tests/SynthSmokeTest.cpp)
    target_compile_features(LJuno116SmokeTest PRIVATE cxx_std_20)
    target_link_libraries(LJuno116SmokeTest PRIVATE LJuno116 juce::juce_audio_utils)
endif()

# TEST120 search algorithm test: no JUCE, no audio runtime; exercises Windows
# headers and prevents the TEST165 min/max macro regression from returning.
add_executable(LJunoSearchTest Tests/IncrementalParameterSearchTests.cpp)
target_compile_features(LJunoSearchTest PRIVATE cxx_std_20)
if(WIN32)
    target_link_libraries(LJunoSearchTest PRIVATE User32)
endif()

# TEST121: transport-edge state machine; pure C++, no JUCE or host needed.
add_executable(LJunoFreeLfoTransportTest Tests/HostPlayLfoResetTests.cpp)
target_compile_features(LJunoFreeLfoTransportTest PRIVATE cxx_std_20)

# TEST122: sample-accurate FDN reverbs; pure C++ without JUCE or a DAW.
add_executable(LJunoSamplerReverbTest Tests/SamplerRoomReverbTests.cpp)
target_compile_features(LJunoSamplerReverbTest PRIVATE cxx_std_20)

# TEST127: bounded one-lane preview ranges, no JUCE or host dependency.
add_executable(LJunoStepAuditionTest Tests/SequencerStepAuditionRangeTest.cpp)
target_compile_features(LJunoStepAuditionTest PRIVATE cxx_std_20)

# TEST133: SID/AY register continuity (standalone; does not need JUCE).
add_executable(LJunoChipNoiseContinuityTest Tests/ChipNoiseContinuityTests.cpp)
target_compile_features(LJunoChipNoiseContinuityTest PRIVATE cxx_std_20)

# TEST135: linked cutoff mathematics and host-parameter write-through.
enable_testing()
add_executable(LJunoLinkedFilterTest Tests/LinkedFilterCutoffTests.cpp)
target_compile_features(LJunoLinkedFilterTest PRIVATE cxx_std_20)
add_test(NAME LJunoLinkedFilterMath COMMAND LJunoLinkedFilterTest)
if(LJUNO_BUILD_SMOKE_TEST)
    add_test(NAME LJunoLinkedFilterHost COMMAND LJuno116SmokeTest --linked-filter-test)
endif()

# TEST137: independent keyboard parameter-selection mathematics.
add_executable(LJunoParameterKeyboardTest Tests/ParameterKeyboardThemeTests.cpp)
target_compile_features(LJunoParameterKeyboardTest PRIVATE cxx_std_20)
add_test(NAME LJunoParameterKeyboardTest COMMAND LJunoParameterKeyboardTest)

if(LJUNO_BUILD_SMOKE_TEST)
    add_test(NAME LJunoShortcutSettings COMMAND LJuno116SmokeTest --shortcut-settings-test)
endif()

# TEST145: portable MIDI command decoder, scoped routing and paired note filtering.
add_executable(LJunoMidiCommandRouterTest Tests/MidiCommandRouterTests.cpp)
target_compile_features(LJunoMidiCommandRouterTest PRIVATE cxx_std_20)
add_test(NAME LJunoMidiCommandRouterTest COMMAND LJunoMidiCommandRouterTest)

# 0.99.70: original Biscot 8580 Warm core and independent source routing.
add_executable(LJunoWarmFilterCoreTest Tests/WarmFilterTests.cpp)
target_compile_features(LJunoWarmFilterCoreTest PRIVATE cxx_std_20)
add_test(NAME LJunoWarmFilterCore COMMAND LJunoWarmFilterCoreTest)
if(LJUNO_BUILD_SMOKE_TEST)
    add_test(NAME LJunoWarmFilterHost COMMAND LJuno116SmokeTest --warm-filter-test)
endif()
