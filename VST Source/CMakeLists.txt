cmake_minimum_required(VERSION 3.22)

project(SBXStyleUpmix VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

option(SBX_ENABLE_TESTS "Build pure DSP smoke tests" ON)
set(JUCE_PATH "" CACHE PATH "Path to a local JUCE checkout. If empty, FetchContent will be used.")

if (JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.13
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(SBXStyleUpmix
    VERSION ${PROJECT_VERSION}
    COMPANY_NAME "Gaku Inoue"
    BUNDLE_ID "jp.gakuinoue.sbxstyleupmix"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE GkIn
    PLUGIN_CODE SbxU
    FORMATS VST3 Standalone
    PRODUCT_NAME "SBX Style Upmix"
)

juce_generate_juce_header(SBXStyleUpmix)

target_sources(SBXStyleUpmix
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/Dsp/Biquad.h
        Source/Dsp/DelayLine.h
        Source/Dsp/SbxUpmixEngine.cpp
        Source/Dsp/SbxUpmixEngine.h
)

target_compile_definitions(SBXStyleUpmix
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

# Treat source and string literals as UTF-8 on MSVC so non-ASCII
# characters (e.g. the "→" in the editor) are not mangled (fixes C4819).
target_compile_options(SBXStyleUpmix PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

target_link_libraries(SBXStyleUpmix
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if (SBX_ENABLE_TESTS)
    add_executable(SBXStyleUpmix_DspSmokeTest
        Tests/DspSmokeTest.cpp
        Source/Dsp/SbxUpmixEngine.cpp
    )
    target_include_directories(SBXStyleUpmix_DspSmokeTest PRIVATE Source)
    target_compile_features(SBXStyleUpmix_DspSmokeTest PRIVATE cxx_std_17)
endif()
