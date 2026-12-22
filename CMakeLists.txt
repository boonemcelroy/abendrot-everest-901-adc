cmake_minimum_required(VERSION 3.22)
project(Fuji VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Oldest supported macOS")

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# Pass -DJUCE_SOURCE=/path/to/JUCE to use a local copy. Otherwise it is downloaded.
set(JUCE_SOURCE "" CACHE PATH "Local JUCE checkout")
if(JUCE_SOURCE)
    add_subdirectory("${JUCE_SOURCE}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Fuji
    COMPANY_NAME "Fuji"
    BUNDLE_ID com.fuji.adc
    PLUGIN_MANUFACTURER_CODE Fuji
    PLUGIN_CODE Fuj1
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "Fuji"
    DESCRIPTION "Multi-bit converter model"
    VST3_CATEGORIES Fx Mastering
    AU_MAIN_TYPE kAudioUnitType_Effect
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "The standalone version processes audio from your input device."
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(FujiAssets
    HEADER_NAME FujiAssets.h
    NAMESPACE FujiAssets
    SOURCES Assets/BarlowCondensed-Medium.ttf Assets/BarlowCondensed-SemiBold.ttf)

target_sources(Fuji PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(Fuji PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Fuji
    PRIVATE FujiAssets juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

add_executable(fuji_bench Tests/bench.cpp)
if(NOT MSVC)
    target_compile_options(fuji_bench PRIVATE -O3)
endif()

# Loads the built VST3 the way a host does: cmake -DFUJI_HOST_TEST=ON
option(FUJI_HOST_TEST "Build the plugin loading test" OFF)
if(FUJI_HOST_TEST)
    juce_add_console_app(fuji_host_test PRODUCT_NAME "fuji_host_test")
    target_sources(fuji_host_test PRIVATE Tests/host_test.cpp)
    target_compile_definitions(fuji_host_test PRIVATE
        JUCE_PLUGINHOST_VST3=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(fuji_host_test PRIVATE
        juce::juce_audio_processors juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
