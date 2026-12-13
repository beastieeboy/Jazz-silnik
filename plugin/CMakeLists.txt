cmake_minimum_required(VERSION 3.22)
project(SekcjaKrzemowaJazz VERSION 0.10.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")

# JUCE: ./JUCE, albo zmienna środowiskowa JUCE_DIR, albo pobranie 8.0.4
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt)
    add_subdirectory(JUCE)
elseif(DEFINED ENV{JUCE_DIR} AND EXISTS $ENV{JUCE_DIR}/CMakeLists.txt)
    add_subdirectory($ENV{JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(SKJ_FORMATS VST3)
if(APPLE)
    list(APPEND SKJ_FORMATS AU)
endif()

# Instrument (nie „MIDI effect”): REAPER najpewniej przepuszcza wyjście MIDI z VSTi do wysyłek i dalszych FX.
juce_add_plugin(SekcjaKrzemowaJazz
    COMPANY_NAME "Sekcja Krzemowa"
    PRODUCT_NAME "Sekcja Krzemowa Jazz"
    BUNDLE_ID "com.sekcjakrzemowa.jazz"
    PLUGIN_MANUFACTURER_CODE SkKz
    PLUGIN_CODE SkJz
    FORMATS ${SKJ_FORMATS}
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Generator
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

set(SKJ_SOURCES Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_sources(SekcjaKrzemowaJazz PRIVATE ${SKJ_SOURCES})
target_include_directories(SekcjaKrzemowaJazz PRIVATE Source ${CMAKE_CURRENT_SOURCE_DIR}/../include)
target_compile_definitions(SekcjaKrzemowaJazz PUBLIC SKJ_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(SekcjaKrzemowaJazz
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

# Test wtyczki offline: symuluje REAPER-a (transport, bębny MIDI), sprawdza wyjście i robi zrzut okna do PNG.
option(SKJ_BUILD_TESTS "Test wtyczki + zrzut UI" ON)
if(SKJ_BUILD_TESTS)
    juce_add_console_app(SKJ_PluginTest PRODUCT_NAME "SKJ_PluginTest")
    target_sources(SKJ_PluginTest PRIVATE tests/PluginTest.cpp ${SKJ_SOURCES})
    target_include_directories(SKJ_PluginTest PRIVATE Source ${CMAKE_CURRENT_SOURCE_DIR}/../include)
    target_compile_definitions(SKJ_PluginTest PRIVATE SKJ_VERSION="${PROJECT_VERSION}" SKJ_NO_PLUGIN_ENTRY=1
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_STANDALONE_APPLICATION=0)
    target_link_libraries(SKJ_PluginTest PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
endif()
