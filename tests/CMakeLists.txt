# Host-side test suites. One executable per .cxx file, found by glob so adding
# a new *_tests.cxx registers its own target automatically.
#
# Disabled suites live in tests/disabled/ and are deliberately not picked up.

file(GLOB _test_sources CONFIGURE_DEPENDS *_tests.cxx)

foreach (_test_source IN LISTS _test_sources)
    get_filename_component(_test_name "${_test_source}" NAME_WE)

    add_executable(${_test_name} ${_test_source}
            ${CMAKE_SOURCE_DIR}/src/FileSystem.cpp
            ${CMAKE_SOURCE_DIR}/include/reflect_json.hpp)
    target_compile_features(${_test_name} PRIVATE cxx_std_26)
    set_target_properties(${_test_name} PROPERTIES CXX_EXTENSIONS OFF)
    if (CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        target_compile_options(${_test_name} PRIVATE -freflection)
    endif ()
    target_include_directories(${_test_name} PRIVATE ${CMAKE_SOURCE_DIR}/include)
    target_link_libraries(${_test_name} PRIVATE Catch2::Catch2WithMain ArduinoJson)
    target_compile_definitions(${_test_name} PRIVATE
            $<$<CONFIG:Debug>:TESTS_ENABLED=1>
            ARDUINOJSON_ENABLE_PROGMEM=0
    )

    include(Catch)
    catch_discover_tests(${_test_name}
            PROPERTIES LABELS ${_test_name}
            TEST_PREFIX "${_test_name}::")
endforeach ()
