cmake_minimum_required(VERSION 3.22)
project(KassadinVoiceOfTheVoid VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Statikusan linkelt VC++ runtime (/MT): a plugin nem fugg a gepen telepitett
# (vagy az FL Studio mappajaban levo, regi) msvcp140.dll / vcruntime140.dll-tol.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.6
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(KassadinVoiceOfTheVoid
    COMPANY_NAME "Void Audio"
    BUNDLE_ID "com.voidaudio.kassadinvoice"
    PLUGIN_MANUFACTURER_CODE VdAu
    PLUGIN_CODE KVoV
    FORMATS VST3
    PRODUCT_NAME "KASSADIN - VOICE OF THE VOID"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(KassadinVoiceOfTheVoid)

target_sources(KassadinVoiceOfTheVoid PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
)

target_compile_definitions(KassadinVoiceOfTheVoid PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(KassadinVoiceOfTheVoid PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
