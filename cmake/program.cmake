# gk_program(NAME CREATOR file ...): a small game for the machine that CMake builds for, a
# Mac program with the memory that program.r gives it, or one for a PC. CREATOR: the four
# letters that the game also gives to GkFile_Open.
#   gk_program(Game Gcre main.c ${SOUNDS})
# A game with an icon, or that needs other memory, calls add_application with an .r of its own.
set(GK_PROGRAM_R ${CMAKE_CURRENT_LIST_DIR}/program.r CACHE INTERNAL "")
function(gk_program name creator)
    if(COMMAND add_application)         # Retro68
        add_application(${name} ${ARGN} ${GK_PROGRAM_R} CREATOR ${creator})
    else()
        add_executable(${name} ${ARGN})
    endif()
    target_compile_options(${name} PRIVATE -Wall -Wextra)
    if(CMAKE_SYSTEM_NAME STREQUAL "Retro68")    # GCC 16.1 for the 68000 has a fault
        target_compile_options(${name} PRIVATE $<$<COMPILE_LANGUAGE:C>:-fno-fold-mem-offsets>)
    endif()
endfunction()
