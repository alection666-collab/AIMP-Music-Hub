cmake_minimum_required(VERSION 3.20)
project(AIMP_Music_Hub LANGUAGES CXX)

if(NOT WIN32)
  message(FATAL_ERROR "AIMP Music Hub plugin is Windows-only.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "Build this plugin for x64. AIMP 5.40 x64 cannot load x86 plugins.")
endif()

set(AIMP_SDK_DIR "" CACHE PATH "Path to AIMP SDK Sources/Cpp folder")
if(NOT EXISTS "${AIMP_SDK_DIR}/apiPlugin.h")
  message(FATAL_ERROR "Set AIMP_SDK_DIR to the AIMP SDK Sources/Cpp directory.")
endif()

add_library(AIMP_Music_Hub SHARED
  AIMP_Music_Hub.cpp
  AIMP_Music_Hub.def
)

target_include_directories(AIMP_Music_Hub PRIVATE "${AIMP_SDK_DIR}")
target_compile_features(AIMP_Music_Hub PRIVATE cxx_std_17)
target_compile_definitions(AIMP_Music_Hub PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
target_link_libraries(AIMP_Music_Hub PRIVATE Shell32)
set_target_properties(AIMP_Music_Hub PROPERTIES
  OUTPUT_NAME "AIMP-Music-Hub"
  PREFIX ""
  CXX_EXTENSIONS OFF
)
