cmake_minimum_required(VERSION 3.22)
project(PichonH3500 VERSION 0.1.0)

# JUCE 7 is selected for older macOS compatibility. The Mac build must be
# performed on the target Mac; this source package is not a prebuilt binary.
include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 7.0.12
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)

juce_add_plugin(PichonH3500
    COMPANY_NAME "Pichon"
    BUNDLE_ID "com.pichon.h3500"
    PLUGIN_MANUFACTURER_CODE Pich
    PLUGIN_CODE H350
    FORMATS VST3
    PRODUCT_NAME "Pichon Rack H3500"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_generate_juce_header(PichonH3500)

target_sources(PichonH3500 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)
target_compile_features(PichonH3500 PRIVATE cxx_std_17)
target_compile_definitions(PichonH3500 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(PichonH3500 PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_extra
    PUBLIC juce::juce_recommended_config_flags
           juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
