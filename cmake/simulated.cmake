# The plain layer's tests once more, on the simulated 68000, where the assembler
# runs, and what the busy routines cost.   ctest --output-on-failure
if(NOT CMAKE_SYSTEM_NAME MATCHES "Retro68")
    return()
endif()
include(cmake/sim68k.cmake)
set(plain bits1 pic font wire name text dirty voice tune)
foreach(name ${plain})
    gk_simulated_test(${name} FROM tests/test_${name}.c ON gk_core)
endforeach()
gk_simulated_test(snd FROM tests/test_snd.c src/platform/mac/gk_se_words.c ON gk_core)
target_include_directories(sim_snd PRIVATE src/platform/mac)

target_include_directories(sim_tune PRIVATE ${GK_DEMO_MUSIC_DIR})

# A long at an odd address stops a 68000, and not what is for a 68020
gk_simulated_test(odd FOR_68020 FROM tests/odd.c ON gk_core)
add_test(NAME odd_stops COMMAND ${GK_SIM} odd.elf)
set_tests_properties(odd_stops PROPERTIES PASS_REGULAR_EXPRESSION "odd address read")

# What they cost, against tests/cycles.txt. A new table is written to
# out/68k/cycles.txt: look at the difference, then copy it over the old one.
gk_simulated(cycles LACKS FROM tests/cycles.c tests/twins.c src/platform/gk_sound.c
    tests/cycles_mac.c tests/cycles_input.c src/platform/mac/gk_se_words.c ON gk_core)
set_source_files_properties(tests/twins.c src/platform/gk_sound.c src/platform/mac/gk_se_words.c PROPERTIES COMPILE_OPTIONS -O2)    # as gk_core
# a Mac SE's, over a pretended Toolbox that does nothing
set_source_files_properties(tests/cycles_mac.c tests/cycles_input.c PROPERTIES
    COMPILE_OPTIONS "-O2;-ffunction-sections;-Upascal;-Wno-multichar;-I${CMAKE_CURRENT_SOURCE_DIR}/tests/fake_mac;-I${CMAKE_CURRENT_SOURCE_DIR}/src/platform/mac"
    COMPILE_DEFINITIONS OLD_MAC)
target_include_directories(sim_cycles PRIVATE ${GK_DEMO_MUSIC_DIR} src/platform src/platform/mac)
add_test(NAME cycles COMMAND ${CMAKE_COMMAND} -DSIM=${GK_SIM} -DELF=cycles.elf
    -DWANT=${CMAKE_CURRENT_SOURCE_DIR}/tests/cycles.txt -DGOT=cycles.txt
    -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/same_output.cmake)
gk_limit(cycles)

# All of these and none of the Mac's own files, which need Apple's headers:
#   cmake --build <dir> --target simulated && ctest --test-dir <dir> -R "68000|cycles"
add_custom_target(simulated DEPENDS simulator cycles_elf snd_elf)
foreach(name ${plain})
    add_dependencies(simulated ${name}_elf)
endforeach()

#   WHERE=GkDirty_Add cmake --build <dir> --target profile
add_custom_target(profile COMMAND ${CMAKE_COMMAND} -E env PROFILE=1 ${GK_SIM} cycles.elf
    DEPENDS ${GK_SIM} cycles_elf USES_TERMINAL)
