cmake_minimum_required(VERSION 3.16)
project(statapp VERSION 1.0.0 LANGUAGES CXX)

option(STATAPP_BUILD_TESTS "Build tests" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(statlib
    src/stat_parser.cpp
    src/renderer.cpp
)

target_include_directories(statlib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

add_executable(statapp
    src/main.cpp
)

target_link_libraries(statapp PRIVATE statlib)

if (STATAPP_BUILD_TESTS)
    include(CTest)
    enable_testing()
    add_executable(statapp_tests
        tests/test_stat_parser.cpp
    )
    target_link_libraries(statapp_tests PRIVATE statlib)
    add_test(NAME statapp_tests COMMAND statapp_tests)
endif()
