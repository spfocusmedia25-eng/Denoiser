cmake_minimum_required(VERSION 3.22)
project(NoiseRemover VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)

set(FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND FORMATS AU)
endif()

juce_add_plugin(NoiseRemover
  PLUGIN_MANUFACTURER_CODE Mine
  PLUGIN_CODE Nrmv
  FORMATS ${FORMATS}
  PRODUCT_NAME "Noise Remover"
  MICROPHONE_PERMISSION_ENABLED TRUE
  COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(NoiseRemover PRIVATE Source/Plugin.cpp)
target_compile_definitions(NoiseRemover PUBLIC JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(NoiseRemover PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
