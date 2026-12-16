cmake_minimum_required(VERSION 3.20)

project(ZhorikDLC LANGUAGES CXX)

include(CTest)

add_executable(box_esp_tests
    tests/box_esp_tests.cpp
)

target_compile_features(box_esp_tests PRIVATE cxx_std_20)
target_include_directories(box_esp_tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/stubs"
)

if(MSVC)
    target_compile_options(box_esp_tests PRIVATE /W4 /permissive-)
else()
    target_compile_options(box_esp_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME box_esp_tests COMMAND box_esp_tests)
