cmake_minimum_required(VERSION 3.21)
project(WiggleFX VERSION 1.0.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "Wiggle FX is currently configured for Windows x64 / Resolume Arena 7.")
endif()

set(FFGL_BUILD_EXAMPLE_PLUGINS OFF CACHE BOOL "Do not build the SDK example plugins" FORCE)
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/vendor/ffgl/CMakeLists.txt")
    message(FATAL_ERROR "Resolume FFGL SDK not found. Run .\\bootstrap.ps1 first.")
endif()

# The official Resolume FFGL SDK supplies the FFGL entry point, OpenGL helpers,
# shader wrapper, screen quad, and plugin manager used by this module.
add_subdirectory(vendor/ffgl "${CMAKE_CURRENT_BINARY_DIR}/ffgl-sdk" EXCLUDE_FROM_ALL)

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
target_link_libraries(WiggleFX PRIVATE ffgl::sdk)
target_compile_definitions(WiggleFX PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)

set_target_properties(WiggleFX PROPERTIES
    PREFIX ""
    OUTPUT_NAME "WiggleFX"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/dist/$<CONFIG>"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/dist/$<CONFIG>"
)

message(STATUS "Wiggle FX configured. Build target: WiggleFX (x64)")
