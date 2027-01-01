cmake_minimum_required(VERSION 3.21)
project(azcode VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(ZLIB QUIET)
if(NOT ZLIB_FOUND AND WIN32 AND DEFINED ENV{VCPKG_ROOT})
    file(GLOB ZLIB_VCPKG_ROOTS
        "$ENV{VCPKG_ROOT}/installed/x64-windows-static"
        "$ENV{VCPKG_ROOT}/installed/x64-windows"
        "$ENV{VCPKG_ROOT}/installed/x86-windows-static"
        "$ENV{VCPKG_ROOT}/installed/x86-windows"
    )
    find_path(ZLIB_INCLUDE_DIR zlib.h PATHS ${ZLIB_VCPKG_ROOTS} PATH_SUFFIXES include)
    find_library(ZLIB_LIBRARY_RELEASE NAMES zlib zlibstatic libz PATHS ${ZLIB_VCPKG_ROOTS} PATH_SUFFIXES lib)
    find_library(ZLIB_LIBRARY_DEBUG NAMES zlibd zlibstaticd libz PATHS ${ZLIB_VCPKG_ROOTS} PATH_SUFFIXES debug/lib lib)
    if(ZLIB_INCLUDE_DIR AND ZLIB_LIBRARY_RELEASE)
        add_library(ZLIB::ZLIB UNKNOWN IMPORTED)
        set_target_properties(ZLIB::ZLIB PROPERTIES
            IMPORTED_LOCATION "${ZLIB_LIBRARY_RELEASE}"
            INTERFACE_INCLUDE_DIRECTORIES "${ZLIB_INCLUDE_DIR}"
        )
        if(ZLIB_LIBRARY_DEBUG)
            set_target_properties(ZLIB::ZLIB PROPERTIES
                IMPORTED_LOCATION_DEBUG "${ZLIB_LIBRARY_DEBUG}"
            )
        endif()
        set(ZLIB_FOUND TRUE)
    endif()
endif()
if(NOT ZLIB_FOUND)
    message(FATAL_ERROR "zlib was not found. Install zlib or set ZLIB_ROOT / CMAKE_PREFIX_PATH.")
endif()

add_executable(azcode src/main.cpp)
target_include_directories(azcode PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(azcode PRIVATE ZLIB::ZLIB)
target_compile_definitions(azcode PRIVATE AZCODE_VERSION="${PROJECT_VERSION}")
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
foreach(example IN ITEMS arithmetic arrays files functions imports looping objects printing misc net reflect scopes limits math hash base64 zlib binary random ease azcode sleep enums)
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
