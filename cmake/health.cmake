# cmake --build <dir> --target health: limits that fail, over the hand-written
# source. Complexity 15, 80 lines a function, 7 parameters (as many as a copy
# between two pictures has); no function that nothing
# calls, tests included; no clone. The mac folder is read as text: no compiler for it here.
add_custom_target(health
    COMMAND lizard -C 15 -L 80 -a 7 --warnings_only src tests
    COMMAND cppcheck --quiet --error-exitcode=1 --enable=unusedFunction
        --check-level=exhaustive --suppress=unusedFunction:tests/cycles.c --std=c89 -Isrc/core -Isrc/platform -Isrc/platform/mac src tests
    COMMAND jscpd --min-lines 8 --min-tokens 50 --threshold 0 --reporters console
        src tests cmake
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    VERBATIM)
