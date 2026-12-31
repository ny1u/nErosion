cmake_minimum_required(VERSION 3.22)
project(QA LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_MSVC_RUNTIME_LIBRARY MultiThreaded)
get_filename_component(root ../.. ABSOLUTE)
add_executable(qa qa.cpp)
add_executable(controls controls.cpp)
add_executable(profile profile.cpp)
foreach(target qa controls profile)
    target_include_directories(${target} PRIVATE "${root}/src" "${root}/deps/JUCE/modules")
    target_compile_definitions(${target} PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0 JUCE_STANDALONE_APPLICATION=0 JucePlugin_Name="nErosion" JUCE_MODULE_AVAILABLE_juce_audio_processors=1
        JUCE_USE_FLAC=0 JUCE_USE_OGGVORBIS=0 JUCE_USE_OPUS=0)
    target_link_libraries(${target} PRIVATE "${root}/build/final/Grain_artefacts/Release/nErosion_SharedCode.lib"
        "${root}/build/final/font/Release/InterfaceFont.lib" psapi)
endforeach()

add_executable(viewcost viewcost.cpp)
target_include_directories(viewcost PRIVATE "${root}/deps/JUCE/modules/juce_audio_processors_headless/format_types/VST3_SDK")
target_link_libraries(viewcost PRIVATE psapi)
