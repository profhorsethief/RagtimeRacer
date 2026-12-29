cmake_minimum_required(VERSION 3.16)

project(TuxRacer8020
    VERSION 0.2.0
    LANGUAGES C CXX
)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_SKIP_RPATH TRUE)

set(ENGINE_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/src/engine"
)

set(UPSTREAM_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/upstream/tuxracer-sdl2"
)

set(DEPS_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/build/dependencies"
)

set(SDL_RUNTIME_DIR
    "${DEPS_DIR}/sdl-runtime"
)

set(TCL_SOURCE_DIR
    "${DEPS_DIR}/tcl/official-source"
)

set(TCL_STATIC_LIBRARY
    "${DEPS_DIR}/tcl/official-build/libtcl8.5.a"
)

option(
    TR8020_BUILD_ENGINE
    "Enable compilation of the adapted native engine"
    OFF
)

if(NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
    message(FATAL_ERROR
        "An AArch64 Sailfish build environment is required"
    )
endif()

file(GLOB ENGINE_C_SOURCES CONFIGURE_DEPENDS
    "${ENGINE_DIR}/*.c"
)

file(GLOB ENGINE_CXX_SOURCES CONFIGURE_DEPENDS
    "${ENGINE_DIR}/*.cpp"
)

list(LENGTH ENGINE_C_SOURCES ENGINE_C_COUNT)
list(LENGTH ENGINE_CXX_SOURCES ENGINE_CXX_COUNT)

message(STATUS "Engine C sources: ${ENGINE_C_COUNT}")
message(STATUS "Engine C++ sources: ${ENGINE_CXX_COUNT}")

if(NOT ENGINE_C_COUNT EQUAL 74)
    message(FATAL_ERROR "Unexpected C source inventory")
endif()

if(NOT ENGINE_CXX_COUNT EQUAL 2)
    message(FATAL_ERROR "Unexpected C++ source inventory")
endif()

set(REQUIRED_RESOURCES
    "${UPSTREAM_DIR}/deps/sdl/include/SDL.h"
    "${UPSTREAM_DIR}/deps/sdl_image/SDL_image.h"
    "${UPSTREAM_DIR}/deps/sdl_mixer/SDL_mixer.h"
    "${UPSTREAM_DIR}/deps/glm/glm/glm.hpp"
    "${TCL_SOURCE_DIR}/generic/tcl.h"
    "${TCL_SOURCE_DIR}/library/init.tcl"
    "${TCL_STATIC_LIBRARY}"
    "${SDL_RUNTIME_DIR}/libSDL2.so"
    "${SDL_RUNTIME_DIR}/libSDL2_image.so"
    "${SDL_RUNTIME_DIR}/libSDL2_mixer.so"
)

foreach(RESOURCE IN LISTS REQUIRED_RESOURCES)
    if(NOT EXISTS "${RESOURCE}")
        message(FATAL_ERROR
            "Missing dependency: ${RESOURCE}"
        )
    endif()
endforeach()

find_library(GLES2_LIBRARY NAMES GLESv2)
find_library(EGL_LIBRARY NAMES EGL)

if(NOT GLES2_LIBRARY OR NOT EGL_LIBRARY)
    message(FATAL_ERROR "Missing native GLES/EGL libraries")
endif()

find_package(Threads REQUIRED)

add_library(tr8020_dependencies INTERFACE)

target_include_directories(tr8020_dependencies INTERFACE
    "${ENGINE_DIR}"
    "${UPSTREAM_DIR}"
    "${UPSTREAM_DIR}/deps/sdl/include"
    "${UPSTREAM_DIR}/deps/sdl_image"
    "${UPSTREAM_DIR}/deps/sdl_mixer"
    "${UPSTREAM_DIR}/deps/glm"
    "${UPSTREAM_DIR}/deps/glm/glm/detail"
    "${TCL_SOURCE_DIR}/generic"
)

target_compile_definitions(tr8020_dependencies INTERFACE
    STATIC_BUILD
)

target_link_libraries(tr8020_dependencies INTERFACE
    "${TCL_STATIC_LIBRARY}"
    "${SDL_RUNTIME_DIR}/libSDL2_image.so"
    "${SDL_RUNTIME_DIR}/libSDL2_mixer.so"
    "${SDL_RUNTIME_DIR}/libSDL2.so"
    "${GLES2_LIBRARY}"
    "${EGL_LIBRARY}"
    Threads::Threads
    ${CMAKE_DL_LIBS}
    m
)

target_link_options(tr8020_dependencies INTERFACE
    "-Wl,--allow-shlib-undefined"
)

add_executable(tr8020-dependency-probe
    tools/native-build/dependency-probe.cpp
)

target_link_libraries(tr8020-dependency-probe PRIVATE
    tr8020_dependencies
)

if(TR8020_BUILD_ENGINE)

    add_executable(tuxracer8020
        ${ENGINE_C_SOURCES}
        ${ENGINE_CXX_SOURCES}
    )

    target_compile_definitions(tuxracer8020 PRIVATE
        TR8020_SAILFISH=1
        HAVE_SDL=1
        HAVE_SDL_MIXER=1
        HAVE_SDL_JOYSTICKOPEN=1
    )

    target_link_libraries(tuxracer8020 PRIVATE
        tr8020_dependencies
    )

else()

    message(STATUS
        "Engine compilation deferred until platform adaptation"
    )

endif()

message(STATUS "Native dependency configuration complete")
