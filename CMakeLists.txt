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

# Your test executable
add_executable(sound_module_tests tests/tests.cxx src/FileSystem.cpp
        include/reflect_json.hpp)
target_compile_features(sound_module_tests PRIVATE cxx_std_26)
set_target_properties(sound_module_tests PROPERTIES CXX_EXTENSIONS OFF)
if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(sound_module_tests PRIVATE -freflection)
endif ()
target_include_directories(sound_module_tests PRIVATE include)
target_link_libraries(sound_module_tests PRIVATE Catch2::Catch2WithMain ArduinoJson)
target_compile_definitions(sound_module_tests PRIVATE
        $<$<CONFIG:Debug>:TESTS_ENABLED=1>
        ARDUINOJSON_ENABLE_PROGMEM=0
)

include(Catch)
catch_discover_tests(sound_module_tests)