cmake_minimum_required(VERSION 3.22)

project(CHUVE_DYNATONE VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED JUCE_DIR OR NOT EXISTS "${JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "Set JUCE_DIR to the JUCE source folder, for example: "
        "cmake -S . -B build -DJUCE_DIR=/path/to/JUCE")
endif()

set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")

set(CHUVE_PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    # Logic Pro needs Audio Units; VST3 remains available for other Mac DAWs.
    list(APPEND CHUVE_PLUGIN_FORMATS AU)
endif()

juce_add_plugin(CHUVE_DYNATONE
    COMPANY_NAME "Chuve Plugins"
    PRODUCT_NAME "CHUVE DYNATONE"
    BUNDLE_ID "com.chuveplugins.dynatone"
    PLUGIN_MANUFACTURER_CODE Manu
    PLUGIN_CODE Lmpm
    FORMATS ${CHUVE_PLUGIN_FORMATS}
    DESCRIPTION "Dynamic EQ and saturation"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx
    AU_MAIN_TYPE kAudioUnitType_Effect)

juce_generate_juce_header(CHUVE_DYNATONE)

target_sources(CHUVE_DYNATONE PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/AudioChuveLogoData.h)

target_include_directories(CHUVE_DYNATONE PRIVATE Source)

target_compile_definitions(CHUVE_DYNATONE PUBLIC
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(CHUVE_DYNATONE
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
    PRIVATE
        juce::juce_recommended_warning_flags)

