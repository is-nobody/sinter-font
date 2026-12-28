# CMakeLists.txt
# Implementation of CMakeLists for Sinter Font
# https://github.com/is-nobody/sinter-font
# MIT license

cmake_minimum_required(VERSION 3.13)
project(SinterFont VERSION 27.03 LANGUAGES C)

# strict C99, as the builder is written against the standard library only
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# options
option(SINTERFONT_NATIVE_ARCH "Build with -march=native (faster, not portable)" OFF)

# portable engine sources (every module under source/)
set(SINTERFONT_SOURCES
    source/geometry/geom.c
    source/geometry/region.c
    source/geometry/outline.c

    source/poly/grid.c
    source/poly/union.c
    source/poly/overlay.c
    source/poly/morph.c
    source/poly/chain.c
    source/poly/simplify.c

    source/glyph/glyphs.c
    source/glyph/compose.c
    source/glyph/extended.c
    source/glyph/symbols.c
    source/glyph/cyrillic.c

    source/layout/layout.c

    source/ttf/ttf.c
)

set(SINTERFONT_INCLUDE_DIRS
    ${CMAKE_CURRENT_SOURCE_DIR}/source
    ${CMAKE_CURRENT_SOURCE_DIR}/source/common
    ${CMAKE_CURRENT_SOURCE_DIR}/source/geometry
    ${CMAKE_CURRENT_SOURCE_DIR}/source/poly
    ${CMAKE_CURRENT_SOURCE_DIR}/source/glyph
    ${CMAKE_CURRENT_SOURCE_DIR}/source/table
    ${CMAKE_CURRENT_SOURCE_DIR}/source/layout
    ${CMAKE_CURRENT_SOURCE_DIR}/source/ttf
)

# engine: outlines, layout and TrueType writer. Compiled once, linked into both targets.
add_library(sinter-font-engine OBJECT ${SINTERFONT_SOURCES})
target_include_directories(sinter-font-engine PRIVATE ${SINTERFONT_INCLUDE_DIRS})

# library: the public API (sinter_font.h). main() is compiled out of this copy of sinter_font.c.
add_library(sinter-font STATIC $<TARGET_OBJECTS:sinter-font-engine> sinter_font.c)
target_include_directories(sinter-font PRIVATE ${SINTERFONT_INCLUDE_DIRS})
target_include_directories(sinter-font PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>)
target_compile_definitions(sinter-font PRIVATE SINTER_FONT_NO_MAIN=1)

# command-line tool: the same engine, plus main() from sinter_font.c
add_executable(sinter-font-bin sinter_font.c $<TARGET_OBJECTS:sinter-font-engine>)
set_target_properties(sinter-font-bin PROPERTIES OUTPUT_NAME sinter-font)
target_include_directories(sinter-font-bin PRIVATE ${SINTERFONT_INCLUDE_DIRS})

# warning flags
if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    foreach(t sinter-font-engine sinter-font sinter-font-bin)
        target_compile_options(${t} PRIVATE -Wall -Wextra -pedantic $<$<CONFIG:Release>:-O3>)
        if(SINTERFONT_NATIVE_ARCH)
            target_compile_options(${t} PRIVATE -march=native)
        endif()
    endforeach()
endif()

# the outline stages use the C math library (not needed by Windows' CRT)
if(NOT WIN32)
    target_link_libraries(sinter-font PUBLIC m)
    target_link_libraries(sinter-font-bin PRIVATE m)
endif()

# install rules: the builder and its public header
include(GNUInstallDirs)
install(TARGETS sinter-font
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES sinter_font.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

#[[
# standard build command
cmake -S . -B build/ -DCMAKE_BUILD_TYPE=Release
cmake --build build/ --parallel
]]