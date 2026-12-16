cmake_minimum_required(VERSION 3.20)

project(ZhorikDLC VERSION 0.2.0 LANGUAGES CXX)

include(CTest)

add_library(zhorik_core INTERFACE)
target_include_directories(zhorik_core INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
target_compile_features(zhorik_core INTERFACE cxx_std_20)

function(zhorik_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_executable(zhorik_demo
    src/main.cpp
)
target_link_libraries(zhorik_demo PRIVATE zhorik_core)
zhorik_enable_warnings(zhorik_demo)

if(BUILD_TESTING)
    add_executable(box_esp_tests
        tests/box_esp_tests.cpp
    )
    target_include_directories(box_esp_tests PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/stubs"
    )
    target_link_libraries(box_esp_tests PRIVATE zhorik_core)
    zhorik_enable_warnings(box_esp_tests)
    add_test(NAME box_esp_tests COMMAND box_esp_tests)

    add_executable(demo_tests
        tests/demo_tests.cpp
    )
    target_link_libraries(demo_tests PRIVATE zhorik_core)
    zhorik_enable_warnings(demo_tests)
    add_test(NAME demo_tests COMMAND demo_tests)

    add_test(NAME demo_smoke_test COMMAND zhorik_demo)
    set_tests_properties(demo_smoke_test PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
endif()
