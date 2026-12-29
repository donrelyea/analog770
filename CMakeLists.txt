cmake_minimum_required(VERSION 3.22)

project(Analog770 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_library(analog770_engine STATIC
    Source/Synth/Engine.cpp
    Source/Synth/Presets.cpp
    Source/Synth/UserPresets.cpp
    Source/WindowPlacement.cpp)
target_include_directories(analog770_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Source)
target_compile_features(analog770_engine PUBLIC cxx_std_17)
if(MSVC)
    target_compile_options(analog770_engine PRIVATE /W4)
else()
    target_compile_options(analog770_engine PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

enable_testing()
add_executable(Analog770Tests Tests/TestMain.cpp)
target_link_libraries(Analog770Tests PRIVATE analog770_engine)
add_test(NAME engine COMMAND Analog770Tests)

add_executable(Analog770Render Source/RenderMain.cpp)
target_link_libraries(Analog770Render PRIVATE analog770_engine)

set(JUCE_BUILD_EXTRAS OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(JUCE_WEB_BROWSER OFF CACHE BOOL "" FORCE)
set(JUCE_USE_CURL OFF CACHE BOOL "" FORCE)
set(JUCE_JACK OFF CACHE BOOL "" FORCE)

if(ANALOG770_JUCE_PATH)
    add_subdirectory(${ANALOG770_JUCE_PATH} ${CMAKE_BINARY_DIR}/juce EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.6
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    enable_language(OBJCXX)
    set(ANALOG770_FORMATS VST3 AU Standalone)
else()
    set(ANALOG770_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Analog770
    COMPANY_NAME "Relyea"
    BUNDLE_ID com.relyea.analog770
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Rlya
    PLUGIN_CODE An77
    FORMATS ${ANALOG770_FORMATS}
    PRODUCT_NAME "Analog770"
    PLUGIN_NAME "Analog770"
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    NEEDS_WEB_BROWSER FALSE)

set(ANALOG770_UI_SOURCES
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

if(APPLE)
    list(APPEND ANALOG770_UI_SOURCES Source/WindowPlacement_mac.mm)
elseif(WIN32)
    list(APPEND ANALOG770_UI_SOURCES Source/WindowPlacement_windows.cpp)
else()
    list(APPEND ANALOG770_UI_SOURCES Source/WindowPlacement_stub.cpp)
endif()

target_sources(Analog770 PRIVATE ${ANALOG770_UI_SOURCES})

target_compile_definitions(Analog770 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(Analog770
    PRIVATE
        analog770_engine
        juce::juce_audio_utils
        juce::juce_gui_extra
        juce::juce_recommended_config_flags)

add_executable(Analog770Shot
    Source/ShotMain.cpp
    ${ANALOG770_UI_SOURCES})
target_compile_definitions(Analog770Shot PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)
target_link_libraries(Analog770Shot PRIVATE
    analog770_engine
    juce::juce_audio_utils
    juce::juce_gui_extra
    juce::juce_recommended_config_flags)

add_executable(Analog770PresetTests
    Tests/PresetRoundTrip.cpp
    ${ANALOG770_UI_SOURCES})
target_compile_definitions(Analog770PresetTests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)
target_link_libraries(Analog770PresetTests PRIVATE
    analog770_engine
    juce::juce_audio_utils
    juce::juce_gui_extra
    juce::juce_recommended_config_flags)
add_test(NAME preset-roundtrip COMMAND Analog770PresetTests)

if(APPLE)
    set_target_properties(Analog770 Analog770Shot Analog770PresetTests PROPERTIES
        XCODE_ATTRIBUTE_CLANG_LINK_OBJC_RUNTIME YES)
endif()
