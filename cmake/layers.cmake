# The layers of a game or of GameKit. Each is a library that finds only the headers of
# those it stands on, so that a file which reaches further does not compile.
#   include(${GAMEKIT_DIR}/cmake/layers.cmake)
#   gk_layer(NAME FROM folder [ON library...])            its .c files; others see its .h
#   gk_layer(NAME FROM file... SEES folder... [ON library...])
# C89, and no warning is let through in a repo that is built for itself.
include_guard()

# GCC 16.1 for the 68000, from -O2 on, moves an offset out of an address into the
# accesses and forgets it where memory is copied to memory: they write elsewhere. Every C
# file for a 68000 needs this; a game says it for its files outside a layer.
if(CMAKE_SYSTEM_NAME STREQUAL "Retro68")
    set(GK_68K_C $<$<COMPILE_LANGUAGE:C>:-fno-fold-mem-offsets>)
endif()

function(gk_layer name)
    cmake_parse_arguments(A "" "" "FROM;SEES;ON" ${ARGN})
    if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${A_FROM}")
        set(A_SEES ${CMAKE_CURRENT_SOURCE_DIR}/${A_FROM} ${A_SEES})
        file(GLOB A_FROM CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${A_FROM}/*.c)
    endif()
    add_library(${name} STATIC ${A_FROM})
    target_include_directories(${name} PUBLIC ${A_SEES})
    target_link_libraries(${name} PUBLIC ${A_ON})
    set_target_properties(${name} PROPERTIES
        C_STANDARD 90 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wshadow
        -Wstrict-prototypes -Wmissing-prototypes)
    set(own OFF)                # not taken in by another
    if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
        set(own ON)
        target_compile_options(${name} PRIVATE -Werror)
    endif()
    if(CMAKE_SYSTEM_NAME MATCHES "Retro68|RetroPPC")
        # what a game does not call is not in it
        target_compile_options(${name} PRIVATE -O2 -ffunction-sections -fdata-sections
            ${GK_68K_C})
    elseif(own OR CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_definitions(${name} PRIVATE GK_DEBUG)    # see gk_given.h
    elseif(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_C_FLAGS MATCHES "-O")
        target_compile_options(${name} PRIVATE -O2)             # nobody has said anything
    endif()
endfunction()
