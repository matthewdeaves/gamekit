# In the 68000 toolchain's build: the plain layer's tests once more, on a
# simulated 68000, where the assembler runs, and what the busy routines cost.
#   ctest --output-on-failure
if(NOT CMAKE_SYSTEM_NAME MATCHES "Retro68")
    return()
endif()
find_program(GK_HOST_CC NAMES gcc cc HINTS /usr/bin REQUIRED)
string(REGEX REPLACE "gcc$" "ld.real" GK_LD ${CMAKE_C_COMPILER})
set(GK_SIM_DIR ${CMAKE_CURRENT_SOURCE_DIR}/tools/sim68k)
set(GK_SIM ${CMAKE_CURRENT_BINARY_DIR}/sim68k)
add_custom_command(OUTPUT ${GK_SIM} DEPENDS ${GK_SIM_DIR}/sim.c
    COMMAND ${GK_HOST_CC} -O2 -Wall -Wextra -o ${GK_SIM} ${GK_SIM_DIR}/sim.c)
add_custom_target(simulator ALL DEPENDS ${GK_SIM})

foreach(lib c gcc)
    execute_process(COMMAND ${CMAKE_C_COMPILER} -print-file-name=lib${lib}.a
        OUTPUT_VARIABLE GK_LIB_${lib} OUTPUT_STRIP_TRAILING_WHITESPACE)
endforeach()

# A program for the simulator: no Mac about it, so it is linked by hand
#   gk_simulated(NAME file.c)
function(gk_simulated name source)
    add_library(sim_${name} OBJECT ${source})
    target_link_libraries(sim_${name} PRIVATE gk_core)
    target_include_directories(sim_${name} PRIVATE ${GK_SIM_DIR})
    target_compile_definitions(sim_${name} PRIVATE SIMULATED)
    target_compile_options(sim_${name} PRIVATE -std=gnu89 -O1 -Wall -Wextra -Werror)
    set(elf ${CMAKE_CURRENT_BINARY_DIR}/${name}.elf)
    add_custom_command(OUTPUT ${elf} COMMAND_EXPAND_LISTS
        DEPENDS sim_${name} $<TARGET_OBJECTS:sim_${name}> gk_core ${GK_SIM_DIR}/link.ld
        COMMAND ${GK_LD} -T ${GK_SIM_DIR}/link.ld -o ${elf}
            $<TARGET_OBJECTS:sim_${name}> $<TARGET_FILE:gk_core> ${GK_LIB_c} ${GK_LIB_gcc})
    add_custom_target(${name}_elf ALL DEPENDS ${elf})
endfunction()

foreach(name bits1 pic font wire name dirty voice snd tune)
    gk_simulated(test_${name} tests/test_${name}.c)
    add_test(NAME ${name}_on_68000 COMMAND ${GK_SIM} test_${name}.elf)
    set_tests_properties(${name}_on_68000 PROPERTIES
        PASS_REGULAR_EXPRESSION "[1-9][0-9]* checks, 0 failed")
endforeach()

# What they cost, against tests/cycles.txt. A new table is written to
# out/68k/cycles.txt: look at the difference, then copy it over the old one.
gk_simulated(cycles tests/cycles.c)
add_test(NAME cycles COMMAND ${CMAKE_COMMAND} -DSIM=${GK_SIM} -DELF=cycles.elf
    -DWANT=${CMAKE_CURRENT_SOURCE_DIR}/tests/cycles.txt -DGOT=cycles.txt
    -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/same_output.cmake)

#   WHERE=GkDirty_Add cmake --build <dir> --target profile
add_custom_target(profile COMMAND ${CMAKE_COMMAND} -E env PROFILE=1 ${GK_SIM} cycles.elf
    DEPENDS ${GK_SIM} cycles_elf USES_TERMINAL)
