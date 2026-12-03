cmake_minimum_required(VERSION 3.21.0)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
  set(CMAKE_OSX_ARCHITECTURES "arm64")
else()
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()

set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(jukebox VERSION 3.9.1)

# osxcross builds break with LTO + universal build apparently
if(NOT APPLE)
  set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
endif()

file(GLOB SOURCES
    jukebox/jukebox/ui/*.cpp
    jukebox/jukebox/ui/list/*.cpp
    jukebox/jukebox/managers/*.cpp
    jukebox/jukebox/hooks/*.cpp
    jukebox/jukebox/events/*.cpp
    jukebox/jukebox/download/*.cpp
    jukebox/jukebox/utils/*.cpp
    jukebox/jukebox/compat/*.cpp
    jukebox/jukebox/nong/*.cpp
    jukebox/jukebox/*.cpp
)

add_library(${PROJECT_NAME} SHARED ${SOURCES})
target_include_directories(${PROJECT_NAME} PUBLIC jukebox)


if(NOT DEFINED ENV{GEODE_SDK})
  message(FATAL_ERROR "Unable to find Geode SDK! Please define GEODE_SDK environment variable to point to Geode")
else()
  message(STATUS "Found Geode: $ENV{GEODE_SDK}")
endif()

# trick clang-format / clang-tidy to include geode as <Geode/...>
set(GEODE_SET_TARGET_AS_SYSTEM ON)

add_subdirectory($ENV{GEODE_SDK} $ENV{GEODE_SDK}/build)

target_link_libraries(${PROJECT_NAME} geode-sdk)
setup_geode_mod(${PROJECT_NAME})
