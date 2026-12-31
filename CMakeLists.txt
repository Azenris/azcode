cmake_minimum_required(VERSION 3.21)
project(azcode LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(azcode src/main.cpp)
target_include_directories(azcode PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
set_target_properties(azcode PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

if(WIN32)
    target_compile_definitions(azcode PRIVATE
        _CRT_SECURE_NO_WARNINGS
        _HAS_EXCEPTIONS=0
        OS_NAME="Windows"
    )
    target_link_libraries(azcode PRIVATE ws2_32)
    if(MSVC)
        target_compile_options(azcode PRIVATE
            /Zc:preprocessor
            /Zc:strictStrings
            /GR-
            /W4
            /wd4189
            /wd4201
            /wd4324
            /wd4505
        )
    endif()
else()
    target_compile_definitions(azcode PRIVATE OS_NAME="Linux")
endif()

enable_testing()
foreach(example IN ITEMS arithmetic arrays files functions imports looping objects printing misc net reflect scopes limits math hash base64 random ease sleep)
    add_test(
        NAME "example_${example}"
        COMMAND "$<TARGET_FILE:azcode>" "${CMAKE_CURRENT_SOURCE_DIR}/example/${example}.azc"
    )
    set_tests_properties("example_${example}" PROPERTIES
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
    )
endforeach()

set_tests_properties(example_printing PROPERTIES
    PASS_REGULAR_EXPRESSION "Message : 22, old : 6-22%"
)
