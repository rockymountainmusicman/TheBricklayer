cmake_minimum_required(VERSION 3.22)

project(TheBricklayer VERSION 0.1.3 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.12
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(TheBricklayer
    COMPANY_NAME "Umberfield Audio"
    PLUGIN_MANUFACTURER_CODE Ufau
    PLUGIN_CODE Brik
    FORMATS VST3 Standalone AU
    PLUGIN_NAME "The Bricklayer"
    DESCRIPTION "True-peak brick wall limiter"
    PRODUCT_NAME "The Bricklayer"
    BUNDLE_ID com.umberfieldaudio.thebricklayer
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "The Bricklayer needs your audio input to process it."
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Dynamics
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/icons/icon-small.png")

# JUCE has just made an .ico or .icns from the PNGs. Use the hand-drawn ones instead: they have a simpler drawing for the
# smallest sizes.
get_target_property(APP_ICON_FILE TheBricklayer JUCE_ICON_FILE)
if(APP_ICON_FILE)
    get_filename_component(APP_ICON_EXT "${APP_ICON_FILE}" EXT)
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/icons/icon${APP_ICON_EXT}" "${APP_ICON_FILE}" COPYONLY)
endif()

target_sources(TheBricklayer PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/UserPresets.h
    Source/Fonts.h
    Source/Emblem.h
    Source/dsp/WallLimiter.h)

target_compile_definitions(TheBricklayer PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

# the standalone program's own window: maximize button, and a corner grip that stops at the edges of the screen
target_sources(TheBricklayer_Standalone PRIVATE Source/StandaloneApp.cpp)
target_compile_definitions(TheBricklayer_Standalone PRIVATE JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)

target_link_libraries(TheBricklayer
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# JUCE-free DSP test (no framework needed)
enable_testing()
add_executable(BricklayerDspTest tests/DspTest.cpp)
target_include_directories(BricklayerDspTest PRIVATE Source/dsp)
add_test(NAME BricklayerDspTest COMMAND BricklayerDspTest)

# ---- the panel to PNG, and the plugin's state, presets, bypass and mono checks ----
#   cmake --build build --target PluginTest, then run it with a folder to draw into (on Linux without a screen: xvfb-run)
juce_add_console_app(PluginTest PRODUCT_NAME "PluginTest")
set_target_properties(PluginTest PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_sources(PluginTest PRIVATE tests/PluginTest.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(PluginTest PRIVATE Source)
target_compile_definitions(PluginTest PRIVATE JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(PluginTest PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
