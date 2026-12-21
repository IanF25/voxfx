cmake_minimum_required(VERSION 3.22)
project(VoxFX VERSION 3.0.0)

# JUCE: usa la carpeta local si existe; si no (por ejemplo en el build en la nube), la descarga.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt")
    add_subdirectory(JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

# Windows: VST3 + programa. Mac: ademas Audio Unit (Logic, GarageBand).
set(VOXFX_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND VOXFX_FORMATS AU)
endif()

juce_add_plugin(VoxFX
    COMPANY_NAME "VoxFX"
    BUNDLE_ID "com.voxfx.voxfx"
    PLUGIN_MANUFACTURER_CODE Vxfx
    PLUGIN_CODE Vfx1
    FORMATS ${VOXFX_FORMATS}
    PRODUCT_NAME "VoxFX"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx "Pitch Shift"
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "VoxFX necesita el microfono para procesar tu voz en vivo."
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(VoxFX PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(VoxFX PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(VoxFX
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
