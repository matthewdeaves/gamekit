cmake_minimum_required(VERSION 3.15)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    project(gamekit VERSION 0.1.0 LANGUAGES C)
    set(GK_OWN ON)              # not taken in by a game
else()
    set(GK_OWN OFF)
endif()
option(GAMEKIT_SDL "The SDL2 platform, where the Mac's does not apply" ON)

if(CMAKE_SYSTEM_NAME MATCHES "Retro68|RetroPPC")
    set(GK_PLATFORM mac)
else()
    set(GK_PLATFORM sdl)
endif()

# GCC 16.1 for the 68000, from -O2 on, moves an offset out of an address into the
# accesses and forgets it where memory is copied to memory: they write elsewhere.
# Every C file for a 68000 needs this; a game says it for its own.
if(CMAKE_SYSTEM_NAME STREQUAL "Retro68")
    set(GK_68K_C $<$<COMPILE_LANGUAGE:C>:-fno-fold-mem-offsets>)
endif()

# ---- The layers ----
# Each is a library that finds only the headers of those it stands on, so that
# a file which reaches further does not compile.
#   gk_layer(NAME FROM file... SEES folder... [ON library...])
function(gk_layer name)
    cmake_parse_arguments(A "" "" "FROM;SEES;ON" ${ARGN})
    add_library(${name} STATIC ${A_FROM})
    target_include_directories(${name} PUBLIC ${A_SEES})
    target_link_libraries(${name} PUBLIC ${A_ON})
    set_target_properties(${name} PROPERTIES
        C_STANDARD 90 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wshadow
        -Wstrict-prototypes -Wmissing-prototypes)
    if(GK_OWN)
        target_compile_options(${name} PRIVATE -Werror)
    endif()
    if(GK_PLATFORM STREQUAL "sdl" AND (GK_OWN OR CMAKE_BUILD_TYPE STREQUAL "Debug"))
        target_compile_definitions(${name} PRIVATE GK_DEBUG)    # see gk_given.h
    endif()
    if(GK_PLATFORM STREQUAL "mac")
        # what a game does not call is not in it
        target_compile_options(${name} PRIVATE -O2 -ffunction-sections -fdata-sections
            ${GK_68K_C})
    endif()
endfunction()

# Plain C: no Toolbox, no SDL
file(GLOB GK_CORE CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.c)
if(CMAKE_SYSTEM_NAME MATCHES "Retro68")
    enable_language(ASM)        # the inner loops for a 68000; the C beside them is the reference
    file(GLOB GK_68000 CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/core/*.S)
    list(APPEND GK_CORE ${GK_68000})
endif()
gk_layer(gk_core FROM ${GK_CORE} SEES ${CMAKE_CURRENT_SOURCE_DIR}/src/core)
target_compile_options(gk_core PRIVATE -pedantic)

# The same calls on a classic Mac and over SDL2
file(GLOB GK_FILES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/${GK_PLATFORM}/*.c)
if(GK_PLATFORM STREQUAL "mac")
    gk_layer(gk_platform FROM ${GK_FILES} ON gk_core SEES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/platform
        ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/mac)
elseif(GAMEKIT_SDL)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
    # makes a game's music from its notes; its shelf needs C11's atomics
    file(GLOB GK_STUDIO CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/studio/*.c)
    gk_layer(gk_studio FROM ${GK_STUDIO} ON gk_core m SEES ${CMAKE_CURRENT_SOURCE_DIR}/src/studio)
    set_target_properties(gk_studio PROPERTIES C_STANDARD 11)
    set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/src/platform/sdl/gk_tune.c
        PROPERTIES COMPILE_OPTIONS -std=c11)
    gk_layer(gk_platform FROM ${GK_FILES} ON gk_core gk_studio PkgConfig::SDL2 SEES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/platform)
endif()

# Help for a game's tests: is a habit worth more than play. Not there in
# a build for a Mac, and nothing but a test or a tool links it.
if(GK_PLATFORM STREQUAL "sdl")
    file(GLOB GK_HELP CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/help/*.c)
    gk_layer(gk_help FROM ${GK_HELP} SEES ${CMAKE_CURRENT_SOURCE_DIR}/tests/help ON gk_core)
    set_target_properties(gk_help PROPERTIES EXCLUDE_FROM_ALL ON)
endif()

include(cmake/sounds.cmake)     # gk_sounds() and gk_music(), for a game too
include(cmake/music.cmake)
include(cmake/enter.cmake)      # gk_enter(), for a 68000 program

if(NOT GK_OWN)
    # which GameKit this is: a folder being worked in is not one state of it
    # (in a container it often belongs to another user, which git else refuses)
    execute_process(COMMAND git -c safe.directory=* -C ${CMAKE_CURRENT_SOURCE_DIR}
            describe --always --dirty
        OUTPUT_VARIABLE at ERROR_QUIET OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT at)
        set(at "of a commit that git cannot tell here,")
    endif()
    message(STATUS "GameKit ${at} in ${CMAKE_CURRENT_SOURCE_DIR}")
    if(at MATCHES "-dirty$")
        message(WARNING "This GameKit has changes that are in no commit.")
    endif()
endif()

if(GK_OWN)
    enable_testing()
    # One that hangs is found in 15 minutes: bits1 on the simulated 68000 takes 4
    # on a busy machine. Mull runs a test for each mutant, with limits of its own.
    function(gk_limit test)
        if(NOT CMAKE_TEST_LAUNCHER)
            set_tests_properties(${test} PROPERTIES TIMEOUT 900)
        endif()
    endfunction()
    include(cmake/demo.cmake)
    if(GK_PLATFORM STREQUAL "mac")
        include(cmake/simulated.cmake)
    else()
        include(cmake/tests.cmake)
        include(cmake/own_health.cmake)
        # cmake --build <dir> --target mutants: mutation testing
        add_custom_target(mutants COMMAND ${CMAKE_COMMAND}
            -DBIN=${CMAKE_BINARY_DIR}/mutants -DMIN=80 -P tools/mutants.cmake
            WORKING_DIRECTORY ${CMAKE_SOURCE_DIR} USES_TERMINAL)
    endif()
endif()
