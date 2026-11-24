cmake_minimum_required(VERSION 3.22)

# Platforms
#   macOS:   cmake -B build -G Xcode                      -> AU + VST3 + Standalone (universal, macOS 10.13+)
#   Windows: cmake -B build                               -> VST3 + Standalone
#   iOS:     cmake -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS -> AUv3 + its container app
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(FRAZZLER_IOS TRUE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "")
else()
    set(FRAZZLER_IOS FALSE)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
    # Oldest macOS the plug-in runs on: 10.13 High Sierra, the oldest that current Xcode can build
    # for. (The Apple Silicon half always needs macOS 11, which Xcode applies to it automatically.)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
endif()

project(Frazzler VERSION 1.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(FRAZZLER_TESTS_ONLY "Build only the JUCE-free DSP tests" OFF)

if(NOT FRAZZLER_TESTS_ONLY)
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)

    if(FRAZZLER_IOS)
        set(FRAZZLER_FORMATS AUv3 Standalone CACHE STRING "Plug-in formats to build")
        set(FRAZZLER_COPY FALSE)
    else()
        set(FRAZZLER_FORMATS AU VST3 Standalone CACHE STRING "Plug-in formats to build")
        set(FRAZZLER_COPY TRUE)
    endif()

    juce_add_plugin(Frazzler
        COMPANY_NAME "Humble Bexar Audio"
        PLUGIN_MANUFACTURER_CODE Hmbx
        PLUGIN_CODE Frzl
        FORMATS ${FRAZZLER_FORMATS}
        PRODUCT_NAME "Frazzler"
        BUNDLE_ID com.humblebexaraudio.frazzler
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT FALSE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        AU_MAIN_TYPE kAudioUnitType_Effect
        VST3_CATEGORIES Fx Dynamics
        COPY_PLUGIN_AFTER_BUILD ${FRAZZLER_COPY}
        # iOS: the container app can process the microphone/interface input on its own
        MICROPHONE_PERMISSION_ENABLED TRUE
        MICROPHONE_PERMISSION_TEXT "Frazzler processes audio from your microphone or audio interface."
        BACKGROUND_AUDIO_ENABLED TRUE
        IPHONE_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight
        IPAD_SCREEN_ORIENTATIONS UIInterfaceOrientationLandscapeLeft UIInterfaceOrientationLandscapeRight)

    target_sources(Frazzler PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)

    # --- Panel fonts (SIL Open Font License): downloaded once and embedded in the plug-in. ---
    # If the download fails, the panel falls back to similar system fonts.
    set(FRAZZLER_FONT_DIR ${CMAKE_BINARY_DIR}/fonts)
    file(MAKE_DIRECTORY ${FRAZZLER_FONT_DIR})

    function(frazzler_fetch_font out_name)
        set(dest ${FRAZZLER_FONT_DIR}/${out_name})
        if(EXISTS ${dest})
            file(SIZE ${dest} sz)
            if(sz GREATER 10000)
                return()
            endif()
        endif()
        foreach(url IN LISTS ARGN)
            file(DOWNLOAD ${url} ${dest} STATUS st TLS_VERIFY ON)
            list(GET st 0 code)
            if(code EQUAL 0)
                file(SIZE ${dest} sz)
                if(sz GREATER 10000)
                    message(STATUS "Frazzler: got font ${out_name}")
                    return()
                endif()
            endif()
        endforeach()
        file(REMOVE ${dest})
        message(STATUS "Frazzler: could not download ${out_name}, using a system font instead")
    endfunction()

    set(GF https://raw.githubusercontent.com/google/fonts/main/ofl)
    set(OS https://raw.githubusercontent.com/googlefonts/OswaldFont/main/fonts/ttf)
    frazzler_fetch_font(Oswald.ttf     ${OS}/Oswald-SemiBold.ttf ${GF}/oswald/Oswald%5Bwght%5D.ttf)
    frazzler_fetch_font(OswaldBold.ttf ${OS}/Oswald-Bold.ttf     ${OS}/Oswald-SemiBold.ttf ${GF}/oswald/Oswald%5Bwght%5D.ttf)

    # Faceplate finishes (always) + fonts (when downloaded), compiled into the plug-in.
    set(FRAZZLER_ASSETS
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/orange.jpg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/gunmetal.jpg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/silver.jpg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/vintage.jpg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/glacier.jpg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/pecan.jpg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/cream.jpg
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/black.jpg)
    if(EXISTS ${FRAZZLER_FONT_DIR}/Oswald.ttf AND EXISTS ${FRAZZLER_FONT_DIR}/OswaldBold.ttf)
        list(APPEND FRAZZLER_ASSETS
            ${FRAZZLER_FONT_DIR}/Oswald.ttf
            ${FRAZZLER_FONT_DIR}/OswaldBold.ttf)
        target_compile_definitions(Frazzler PRIVATE FRAZZLER_HAS_FONTS=1)
    else()
        target_compile_definitions(Frazzler PRIVATE FRAZZLER_HAS_FONTS=0)
    endif()
    juce_add_binary_data(FrazzlerAssets SOURCES ${FRAZZLER_ASSETS})
    set_target_properties(FrazzlerAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)
    # Humble Bexar bear head logo for the faceplate label (Source/BexarLogo.h)
    juce_add_binary_data(FrazzlerBexarLogoData HEADER_NAME BexarLogoData.h NAMESPACE BexarLogoData SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head.png
        ${CMAKE_CURRENT_SOURCE_DIR}/Resources/logo/humble-bexar-bear-head-cream.png)
    set_target_properties(FrazzlerBexarLogoData PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_link_libraries(Frazzler PRIVATE FrazzlerBexarLogoData)

    target_link_libraries(Frazzler PRIVATE FrazzlerAssets)

    target_compile_definitions(Frazzler PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0)

    target_link_libraries(Frazzler
        PRIVATE
            juce::juce_audio_utils
            juce::juce_dsp
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)
endif()

# JUCE-free DSP tests: cmake -B build-tests -DFRAZZLER_TESTS_ONLY=ON && cmake --build build-tests && ./build-tests/frazzler_tests
if(NOT FRAZZLER_IOS)
    add_executable(frazzler_tests tests/core_test.cpp)
    target_include_directories(frazzler_tests PRIVATE Source)
endif()
