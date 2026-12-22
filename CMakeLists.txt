# ENDEGELAENDE - the plugin (VST3; AU on the Mac, LV2 on Linux) and the standalone app, with JUCE 8.
#   cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release
# JUCE comes from GitHub (or -DHZ_JUCE_DIR=/path/to/JUCE).
cmake_minimum_required(VERSION 3.22)

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
    endif()
endif()
# Windows: build the MSVC runtime into the plugin (no MSVCP140.dll needed). Must be set before project(),
# and MSVC is not known yet there, so check WIN32. Otherwise hosts with an older runtime DLL fail to scan it.
if(WIN32)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# the version: the one in VERSION (the release's, the downloads', the one the DAW shows)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" HZ_VERSION)
string(STRIP "${HZ_VERSION}" HZ_VERSION)
project(HZ VERSION ${HZ_VERSION} LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(HZ_JUCE_DIR "" CACHE PATH "a JUCE checkout (empty: from GitHub)")
if(HZ_JUCE_DIR)
    add_subdirectory(${HZ_JUCE_DIR} juce)
else()
    include(FetchContent)
    FetchContent_Declare(juce
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(juce)
endif()

# HZ_LOCAL_TEST: the VST3 alone, without ALSA, JACK or the X extensions (a build machine without them)
set(HZ_FORMATS VST3 Standalone)
if(HZ_LOCAL_TEST)
    set(HZ_FORMATS VST3)
endif()
if(APPLE)
    list(APPEND HZ_FORMATS AU)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT HZ_LOCAL_TEST)
    list(APPEND HZ_FORMATS LV2)
endif()

juce_add_plugin(Endegelaende
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.png"    # the app icon (tools/icon/make_icon.py in swtd-common)
    PRODUCT_NAME "ENDEGELAENDE"
    PLUGIN_NAME "ENDEGELAENDE"
    COMPANY_NAME "swtdr34mz"
    BUNDLE_ID "com.swtdr34mz.endegelaende"
    LV2URI "https://github.com/swtdr34mz-afk/ENDEGELAENDE"
    PLUGIN_MANUFACTURER_CODE Swtd
    PLUGIN_CODE EnGl
    FORMATS ${HZ_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Drum
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    MICROPHONE_PERMISSION_ENABLED FALSE
    # the standalone's Audio/MIDI settings have a "Bluetooth MIDI" button; without this text macOS kills the app
    BLUETOOTH_PERMISSION_ENABLED TRUE
    BLUETOOTH_PERMISSION_TEXT "ENDEGELAENDE uses Bluetooth to connect Bluetooth MIDI keyboards and controllers.")

juce_add_binary_data(EndegelaendeData SOURCES
    fonts/FiraSans-SemiBold.ttf
    fonts/FiraSans-Bold.ttf
    fonts/Inter-Medium.otf
    fonts/Inter-SemiBold.otf
    res/swtdr34mz-tag.png)

set(HZ_SOURCES
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
    src/ui/Panel.cpp
    src/ui/Poly.cpp
    src/ui/Render.cpp
    src/ui/Art.cpp
    src/ui/Studio.cpp
    src/ui/Edit.cpp
    src/Presets.cpp
    dsp/Engine.cpp
    dsp/Machines.cpp
    dsp/Params.cpp)
target_sources(Endegelaende PRIVATE ${HZ_SOURCES})
target_include_directories(Endegelaende PRIVATE dsp src)

target_compile_definitions(Endegelaende PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
if(HZ_LOCAL_TEST)
    target_compile_definitions(Endegelaende PUBLIC JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0
        JUCE_USE_XCURSOR=0 JUCE_USE_XSHM=0)
endif()

target_link_libraries(Endegelaende PRIVATE
    EndegelaendeData
    juce::juce_audio_utils
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# a picture of the editor, without a window (tools/snapshot.cpp): -DHZ_SNAPSHOT=ON
option(HZ_SNAPSHOT "build EndegelaendeShot, the editor's picture" OFF)
if(HZ_SNAPSHOT)
    juce_add_console_app(EndegelaendeShot PRODUCT_NAME "EndegelaendeShot")
    target_sources(EndegelaendeShot PRIVATE tools/snapshot.cpp ${HZ_SOURCES})
    target_include_directories(EndegelaendeShot PRIVATE dsp src)
    target_compile_definitions(EndegelaendeShot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
        JucePlugin_Build_Standalone=0 JUCE_ALSA=0 JUCE_JACK=0 JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0)
    target_link_libraries(EndegelaendeShot PRIVATE EndegelaendeData juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()

# the plugin standard's own test: cmake -DSWTD_STANDARD=ON, target StandardTest (run by the build's job "standard")
include(common/tools/standard.cmake)
