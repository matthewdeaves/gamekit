cmake_minimum_required(VERSION 3.15)

if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    project(gamekit VERSION 0.9.0 LANGUAGES C)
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

include(cmake/layers.cmake)     # gk_layer(), for a game too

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

# What several games have besides: in a program that links them, and in no other. Pages
# need no machine; GkRecord alone calls gk_file.h, which a test without one pretends, and
# so it sees that header.
file(GLOB GK_PAGES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/extra/*.c)
gk_layer(gk_pages FROM ${GK_PAGES} SEES ${CMAKE_CURRENT_SOURCE_DIR}/src/extra ON gk_core)
target_include_directories(gk_pages PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src/platform)
if(TARGET gk_platform)
    file(GLOB GK_EXTRA CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/extra/${GK_PLATFORM}/*.c)
    gk_layer(gk_extra FROM ${GK_EXTRA} ON gk_pages gk_platform)
    # for a game's bench: no program for players links it
    file(GLOB GK_BENCH CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/bench/*.c
        ${CMAKE_CURRENT_SOURCE_DIR}/src/bench/${GK_PLATFORM}/*.c)
    gk_layer(gk_bench FROM ${GK_BENCH} ON gk_platform SEES
        ${CMAKE_CURRENT_SOURCE_DIR}/src/bench ${CMAKE_CURRENT_SOURCE_DIR}/src/bench/${GK_PLATFORM})
endif()

# Help for a game's tests: a pretended network, and whether a habit is worth more than
# play. Not there in a build for a Mac, and nothing but a test or a tool links it.
if(GK_PLATFORM STREQUAL "sdl")
    file(GLOB GK_HELP CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/help/*.c)
    gk_layer(gk_help FROM ${GK_HELP} SEES ${CMAKE_CURRENT_SOURCE_DIR}/tests/help ON gk_core)
    set_target_properties(gk_help PROPERTIES EXCLUDE_FROM_ALL ON)
endif()

include(cmake/sounds.cmake)     # gk_sounds() and gk_music(), for a game too
include(cmake/program.cmake)      # gk_program()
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
