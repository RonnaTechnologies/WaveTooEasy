cmake_minimum_required(VERSION 3.20)
project(sound_module LANGUAGES CXX VERSION 0.1.0)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif ()

# Find Catch2
find_package(Catch2 REQUIRED)
list(APPEND CMAKE_MODULE_PATH ${Catch2_DIR}/extras)

# Fetch ArduinoJson (header-only, no build step needed)
include(FetchContent)
FetchContent_Declare(
        ArduinoJson
        GIT_REPOSITORY https://github.com/bblanchon/ArduinoJson.git
        GIT_TAG v7.4.3
)
FetchContent_MakeAvailable(ArduinoJson)

enable_testing()

add_subdirectory(tests)
