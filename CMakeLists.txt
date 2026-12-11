cmake_minimum_required(VERSION 3.22)

# Mac builds must run on macOS 10.13+ (and the user's Monterey) - set before project()
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version" FORCE)

project(SYNSONICS VERSION 1.1.0 LANGUAGES C CXX)

# Windows: static runtime so the plugin needs no Visual C++ redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

set(SYN_FORMATS VST3)
if(APPLE)
    list(APPEND SYN_FORMATS AU)
endif()

juce_add_plugin(SYNSONICS
    COMPANY_NAME "Transistor Labs"
    COMPANY_WEBSITE "https://ticcoross.gumroad.com/"
    COMPANY_EMAIL "ticcoross@gmail.com"
    BUNDLE_ID com.transistorlabs.synsonics
    PLUGIN_MANUFACTURER_CODE Tlab
    PLUGIN_CODE Syns
    PRODUCT_NAME "SYNSONICS"
    DESCRIPTION "Mattel Synsonics Drums model"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    FORMATS ${SYN_FORMATS})

juce_add_binary_data(SynsonicsData SOURCES
    Resources/panel.png
    Resources/knob.png
    Resources/key_lit.png
    Resources/fader_cap.png
    Resources/RobotoCondensed-Bold.ttf)

target_sources(SYNSONICS PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(SYNSONICS PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(SYNSONICS
    PRIVATE
        SynsonicsData
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

option(SYN_BUILD_TESTS "Build the offline host test" OFF)
if(SYN_BUILD_TESTS)
    juce_add_console_app(host_test PRODUCT_NAME "host_test")
    target_sources(host_test PRIVATE tests/host_test.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_compile_definitions(host_test PRIVATE JucePlugin_Name="SYNSONICS" JucePlugin_VersionString="${PROJECT_VERSION}"
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(host_test PRIVATE SynsonicsData juce::juce_audio_utils juce::juce_gui_extra)
endif()
