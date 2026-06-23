cmake_minimum_required(VERSION 3.16)
project(Clipboard LANGUAGES CXX)

add_executable(Clipboard main.cpp)
target_compile_features(Clipboard PRIVATE cxx_std_17)

set_target_properties(Clipboard PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_CURRENT_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_CURRENT_SOURCE_DIR}"
)

if(MSVC)
    target_compile_options(Clipboard PRIVATE /W4 /utf-8)
endif()
