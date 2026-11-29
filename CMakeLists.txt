
cmake_minimum_required(VERSION 3.22)
project(MixRVerb VERSION 0.1.0)

find_package(JUCE CONFIG REQUIRED)

juce_add_plugin(MixRVerb
    COMPANY_NAME "Mix-R Audio"
    BUNDLE_ID "com.mixraudio.mixrverb"
    PLUGIN_MANUFACTURER_CODE MxRv
    PLUGIN_CODE MxVb
    FORMATS VST3 Standalone
    PRODUCT_NAME "Mix-R Verb"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

# Ugradnja grafike uređaja u plugin
juce_add_binary_data(MixRVerbAssets
    SOURCES
        Source/MixRVerbPanel.png
)

juce_generate_juce_header(MixRVerb)

target_sources(MixRVerb PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_features(MixRVerb PRIVATE cxx_std_17)

target_compile_definitions(MixRVerb PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(MixRVerb PRIVATE
    MixRVerbAssets
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
