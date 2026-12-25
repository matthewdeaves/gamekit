# The plain layer's tests once more, on the simulated 68000, where the assembler
# runs, and what the busy routines cost.   ctest --output-on-failure
if(NOT CMAKE_SYSTEM_NAME MATCHES "Retro68")
    return()
endif()
include(cmake/sim68k.cmake)
foreach(name bits1 moves1 pic font wire name dirty voice clock snd tune)
    gk_simulated_test(${name} FROM tests/test_${name}.c ON gk_core)
endforeach()

target_include_directories(sim_tune PRIVATE ${GK_DEMO_MUSIC_DIR})

# What they cost, against tests/cycles.txt. A new table is written to
# out/68k/cycles.txt: look at the difference, then copy it over the old one.
gk_simulated(cycles FROM tests/cycles.c tests/twins.c src/platform/gk_sound.c ON gk_core)
set_source_files_properties(tests/twins.c src/platform/gk_sound.c PROPERTIES COMPILE_OPTIONS -O2)    # as gk_core
target_include_directories(sim_cycles PRIVATE ${GK_DEMO_MUSIC_DIR} src/platform)
add_test(NAME cycles COMMAND ${CMAKE_COMMAND} -DSIM=${GK_SIM} -DELF=cycles.elf
    -DWANT=${CMAKE_CURRENT_SOURCE_DIR}/tests/cycles.txt -DGOT=cycles.txt
    -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/same_output.cmake)
gk_limit(cycles)

#   WHERE=GkDirty_Add cmake --build <dir> --target profile
add_custom_target(profile COMMAND ${CMAKE_COMMAND} -E env PROFILE=1 ${GK_SIM} cycles.elf
    DEPENDS ${GK_SIM} cycles_elf USES_TERMINAL)
