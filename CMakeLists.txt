cmake_minimum_required(VERSION 3.21)
project(WiggleFX VERSION 1.0.1 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "Windows x64 required.")
endif()

find_package(OpenGL REQUIRED)
find_package(GLEW REQUIRED)

set(FFGL_BUILD_EXAMPLE_PLUGINS OFF CACHE BOOL "" FORCE)

add_subdirectory(
    vendor/ffgl
    "${CMAKE_CURRENT_BINARY_DIR}/ffgl-sdk"
    EXCLUDE_FROM_ALL
)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/WiggleFX.vert" WIGGLE_VERTEX_SHADER)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/WiggleFX.frag" WIGGLE_FRAGMENT_SHADER)

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/WiggleShaders.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/WiggleShaders.h"
    @ONLY
)

add_library(WiggleFX MODULE
    src/WiggleFX.cpp
    src/WiggleFX.h
    src/WiggleFX.vert
    src/WiggleFX.frag
    "${CMAKE_CURRENT_BINARY_DIR}/generated/WiggleShaders.h"
)

target_compile_features(WiggleFX PRIVATE cxx_std_17)

target_include_directories(WiggleFX PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_BINARY_DIR}/generated"
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/ffgl/source/lib"
)

target_link_libraries(WiggleFX PRIVATE
    ffgl::sdk
    GLEW::GLEW
    OpenGL::GL
)

target_compile_definitions(WiggleFX PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
)

set_target_properties(WiggleFX PROPERTIES
    PREFIX ""
    OUTPUT_NAME "WiggleFX"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/dist/$<CONFIG>"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/dist/$<CONFIG>"
)

message(STATUS "WiggleFX configured successfully.")
