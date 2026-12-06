cmake_minimum_required(VERSION 3.22)

project(MadBoyPrakash VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

set(JUCE_CACHE_DIR "${CMAKE_BINARY_DIR}/_juce_fetch" CACHE PATH "JUCE FetchContent directory")

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    SOURCE_DIR "${JUCE_CACHE_DIR}/src"
    BINARY_DIR "${JUCE_CACHE_DIR}/build"
)

set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
set(JUCE_ENABLE_MODULE_SOURCE_GROUPS ON CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(JUCE)

juce_add_plugin(MadBoyPrakash
    COMPANY_NAME "Prakash Sahu Studio"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE MbpS
    PLUGIN_CODE Mbp1
    FORMATS VST3 Standalone
    PRODUCT_NAME "Mad-Boy-Prakash"
    BUNDLE_ID "com.prakashsahustudio.madboyprakash"
)

juce_generate_juce_header(MadBoyPrakash)

target_sources(MadBoyPrakash
    PRIVATE
        Source/PluginProcessor.h
        Source/PluginProcessor.cpp
        Source/PluginEditor.h
        Source/PluginEditor.cpp
        Source/Spine/CommonTypes.h
        Source/Spine/MasterMonitor.h
        Source/Spine/StudioBus.h
        Source/Soundworks/PadDeck40.h
        Source/Soundworks/PadDeck40.cpp
        Source/Soundworks/TrackGrid10.h
        Source/Soundworks/TrackGrid10.cpp
        Source/Soundworks/PhraseSmith.h
        Source/Stagecraft/StageLookAndFeel.h
        Source/Stagecraft/StageShell.h
        Source/Stagecraft/StagePages.h
)

target_compile_definitions(MadBoyPrakash
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
)

target_link_libraries(MadBoyPrakash
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
