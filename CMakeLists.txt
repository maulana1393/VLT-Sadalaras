cmake_minimum_required(VERSION 3.22)

# Satu sumber versi untuk seluruh rilis: metadata plugin, aplikasi Standalone, dan installer.
# Ubah HANYA di sini saat menaikkan versi rilis.
set(VLT_VERSION "1.6.5")

project(VLTSadalaras VERSION ${VLT_VERSION} LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build macOS Universal Binary")
endif()

# Windows: runtime C++ ditanam ke dalam exe/VST3, jadi komputer pengguna
# tidak perlu memasang Visual C++ Redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(JUCE)

set(PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND PLUGIN_FORMATS AU)
elseif(UNIX AND NOT APPLE)
    list(APPEND PLUGIN_FORMATS LV2)
endif()

juce_add_plugin(VLTSadalaras
    COMPANY_NAME "VLT"
    PRODUCT_NAME "VLT Sadalaras"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE VLTs
    PLUGIN_CODE Sdlr
    FORMATS ${PLUGIN_FORMATS}
    LV2URI "https://vlt.local/plugins/sadalaras"
)

target_sources(VLTSadalaras
    PRIVATE
        Source/AudioDemoPlayer.h
        Source/InstrumentDisplay.cpp
        Source/InstrumentDisplay.h
        Source/InstrumentModel.h
        Source/LarasKeyboard.cpp
        Source/LarasKeyboard.h
        Source/MidiDemoPlayer.h
        Source/PianoKeyboardGeometry.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PresetManager.cpp
        Source/PresetManager.h
        Source/SadalarasPalette.h
        Source/SampleBank.cpp
        Source/SampleBank.h
        Source/SamplerEngine.cpp
        Source/SamplerEngine.h
        Source/SessionEditorWindow.cpp
        Source/SessionEditorWindow.h
        Source/SessionTemplate.cpp
        Source/SessionTemplate.h
        Source/StudioMeters.h
        Source/TimeStretch.h
        Source/TutorialOverlay.cpp
        Source/TutorialOverlay.h
        Source/VariationPanel.cpp
        Source/VariationPanel.h
)

target_compile_definitions(VLTSadalaras
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1
)

# Aplikasi Standalone kustom: aktifkan semua perangkat MIDI input otomatis saat dibuka.
if(TARGET VLTSadalaras_Standalone)
    target_sources(VLTSadalaras_Standalone PRIVATE Source/StandaloneApp.cpp)
endif()

target_link_libraries(VLTSadalaras
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

option(VLT_BUILD_TESTS "Build headless unit tests" OFF)
if(VLT_BUILD_TESTS)
    juce_add_console_app(VLTSadalarasTests
        PRODUCT_NAME "VLTSadalarasTests"
    )
    target_sources(VLTSadalarasTests
        PRIVATE
            Tests/SadalarasTests.cpp
            Source/SampleBank.cpp
            Source/SampleBank.h
            Source/SamplerEngine.cpp
            Source/SamplerEngine.h
            Source/SessionTemplate.cpp
            Source/SessionTemplate.h
            Source/InstrumentModel.h
            Source/AudioDemoPlayer.h
            Source/MidiDemoPlayer.h
            Source/PianoKeyboardGeometry.h
            Source/TimeStretch.h
            Source/TutsColourRule.h
            Source/PluginProcessor.cpp
            Source/PluginProcessor.h
            Source/PluginEditor.cpp
            Source/PluginEditor.h
            Source/LarasKeyboard.cpp
            Source/LarasKeyboard.h
            Source/VariationPanel.cpp
            Source/VariationPanel.h
            Source/InstrumentDisplay.cpp
            Source/InstrumentDisplay.h
            Source/SessionEditorWindow.cpp
            Source/SessionEditorWindow.h
            Source/TutorialOverlay.cpp
            Source/TutorialOverlay.h
            Source/PresetManager.cpp
            Source/PresetManager.h
            Source/SadalarasPalette.h
    )
    target_include_directories(VLTSadalarasTests PRIVATE Source)
    target_compile_definitions(VLTSadalarasTests
        PRIVATE
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JucePlugin_Name="VLT Sadalaras"
            JucePlugin_Manufacturer="VLT"
            JucePlugin_ManufacturerCode=VLTs
            JucePlugin_PluginCode=Sdlr
            JucePlugin_IsSynth=0
            JucePlugin_WantsMidiInput=1
            JucePlugin_ProducesMidiOutput=1
            JucePlugin_IsMidiEffect=0
            JucePlugin_EditorRequiresKeyboardFocus=0
            JucePlugin_Version="${VLT_VERSION}"
            JucePlugin_VersionString="${VLT_VERSION}"
    )
    target_link_libraries(VLTSadalarasTests
        PRIVATE
            juce::juce_audio_formats
            juce::juce_audio_basics
            juce::juce_audio_processors
            juce::juce_audio_utils
            juce::juce_gui_basics
            juce::juce_dsp
            juce::juce_graphics
            juce::juce_core
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
    )
endif()
