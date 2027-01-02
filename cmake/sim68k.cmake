# A plain C program run on a simulated 68000 that counts its cycles, for a game
# too, in the 68000 toolchain's build:
#   include(${GAMEKIT_DIR}/cmake/sim68k.cmake)
#   gk_simulated(NAME FROM file.c... ON library...)     NAME.elf, see ask.h
#   gk_simulated_test(NAME FROM file.c... ON library...)
#   gk_simulated_budget(NAME FROM file.c... ON library...)
# the second for a test with TESTS() of check.h: `ctest` runs it as NAME_on_68000; the
# third for a program that ends with "all within the budget", or it fails: budget_NAME.
# FOR_68020: of a test, whose words and longs may be at odd addresses. Of a 68020's
# instructions the simulator knows none.
# DATA file... : what the program's own assembler takes in (.incbin), which no compiler
# tells CMake; AFTER target... makes them.
# LACKS: names that nothing defines are 0, for a Mac's file whose Toolbox calls the
# program never reaches; one that it does reach stops the simulator.
# ${GK_SIM} is the simulator, for a test that looks at the cycles. Where they go:
#   PROFILE=1 [WHERE=Function] ./sim68k NAME.elf
include_guard()
find_program(GK_HOST_CC NAMES gcc cc HINTS /usr/bin REQUIRED)
string(REGEX REPLACE "gcc$" "ld.real" GK_LD ${CMAKE_C_COMPILER})
set(GK_SIM_DIR ${CMAKE_CURRENT_LIST_DIR}/../tools/sim68k)
set(GK_CHECK_DIR ${CMAKE_CURRENT_LIST_DIR}/../tests/help)
set(GK_SIM ${CMAKE_CURRENT_BINARY_DIR}/sim68k)
add_custom_command(OUTPUT ${GK_SIM} DEPENDS ${GK_SIM_DIR}/sim.c
    COMMAND ${GK_HOST_CC} -O2 -Wall -Wextra -o ${GK_SIM} ${GK_SIM_DIR}/sim.c)
add_custom_target(simulator ALL DEPENDS ${GK_SIM})
foreach(lib c gcc)
    execute_process(COMMAND ${CMAKE_C_COMPILER} -print-file-name=lib${lib}.a
        OUTPUT_VARIABLE GK_LIB_${lib} OUTPUT_STRIP_TRAILING_WHITESPACE)
endforeach()

# There is no Mac about it, so it is linked by hand.
function(gk_simulated name)
    cmake_parse_arguments(A "LACKS;FOR_68020" "" "FROM;ON;DATA;AFTER" ${ARGN})
    add_library(sim_${name} OBJECT ${A_FROM})
    if(A_DATA)
        set_source_files_properties(${A_FROM} PROPERTIES OBJECT_DEPENDS "${A_DATA}")
    endif()
    if(A_AFTER)
        add_dependencies(sim_${name} ${A_AFTER})
    endif()
    target_link_libraries(sim_${name} PRIVATE ${A_ON})
    target_include_directories(sim_${name} PRIVATE ${GK_SIM_DIR} ${GK_CHECK_DIR})
    target_compile_definitions(sim_${name} PRIVATE SIMULATED)
    target_compile_options(sim_${name} PRIVATE -std=gnu89 -O1 -Wall -Wextra -Werror
        -fno-fold-mem-offsets)
    set(elf ${CMAKE_CURRENT_BINARY_DIR}/${name}.elf)
    set(libs)
    foreach(lib ${A_ON})
        list(APPEND libs $<TARGET_FILE:${lib}>)
    endforeach()
    add_custom_command(OUTPUT ${elf} COMMAND_EXPAND_LISTS
        DEPENDS sim_${name} $<TARGET_OBJECTS:sim_${name}> ${A_ON} ${GK_SIM_DIR}/link.ld
        COMMAND ${GK_LD} --gc-sections -e Begin -T ${GK_SIM_DIR}/link.ld -o ${elf}
            $<$<BOOL:${A_LACKS}>:--unresolved-symbols=ignore-all>
            $<TARGET_OBJECTS:sim_${name}> ${libs} ${GK_LIB_c} ${GK_LIB_gcc})
    add_custom_target(${name}_elf ALL DEPENDS ${elf})
endfunction()

function(gk_simulated_test name)
    gk_simulated(${name} ${ARGN})
    set(how)
    if(FOR_68020 IN_LIST ARGN)
        set(how ${CMAKE_COMMAND} -E env FOR_68020=1)
    endif()
    add_test(NAME ${name}_on_68000 COMMAND ${how} ${GK_SIM} ${name}.elf)
    set_tests_properties(${name}_on_68000 PROPERTIES
        TIMEOUT 900 PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed")
endfunction()

function(gk_simulated_budget name)
    gk_simulated(${name} ${ARGN})
    add_test(NAME budget_${name} COMMAND ${GK_SIM} ${name}.elf)
    set_tests_properties(budget_${name} PROPERTIES
        TIMEOUT 900 PASS_REGULAR_EXPRESSION "all within the budget")
endfunction()
