cmake_minimum_required(VERSION 3.22)
project(Shitway VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
    add_compile_options(/utf-8 /bigobj)
endif()

set(JUCE_SOURCE "" CACHE PATH "Local JUCE 8.0.18-security checkout")
if(NOT JUCE_SOURCE AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/juce/CMakeLists.txt")
    set(JUCE_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/juce")
endif()
if(JUCE_SOURCE)
    add_subdirectory("${JUCE_SOURCE}" JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG e929d107f59a7d14d826236bbe66fcc4ee46fdc8)
    FetchContent_MakeAvailable(JUCE)
endif()

set(formats VST3)
if(APPLE)
    list(APPEND formats AU Standalone)
endif()
juce_add_plugin(Shitway
    COMPANY_NAME "Brown Note Audio"
    BUNDLE_ID "audio.brownnote.shitway"
    PLUGIN_MANUFACTURER_CODE Brwn
    PLUGIN_CODE Shit
    PRODUCT_NAME "Shitway and Sons"
    PLUGIN_NAME "Shitway & Sons"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Source/Grand.png"
    IS_SYNTH TRUE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    NEEDS_MIDI_INPUT TRUE
    VST3_CATEGORIES Instrument Piano
    FORMATS ${formats}
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(Shitway PRIVATE Source/Plugin.cpp)
target_compile_definitions(Shitway PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Shitway PRIVATE juce::juce_audio_utils)
juce_add_console_app(ScreenTest PRODUCT_NAME "ScreenTest")
target_sources(ScreenTest PRIVATE Source/ScreenTest.cpp)
target_compile_definitions(ScreenTest PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(ScreenTest PRIVATE juce::juce_audio_utils)
add_executable(Audition Source/Audition.cpp)

enable_testing()
add_test(NAME LoadAndPlay COMMAND ScreenTest "$<GENEX_EVAL:$<TARGET_PROPERTY:Shitway_VST3,JUCE_PLUGIN_ARTEFACT_FILE>>")
