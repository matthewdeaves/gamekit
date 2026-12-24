# cmake --build <dir> --target health: limits that fail, over the hand-written
# source. Complexity 15, 80 lines a function, 7 parameters (as many as a copy
# between two pictures has); no function that nothing calls, tests included; no
# finding of cppcheck, clang-tidy or shellcheck; no clone. gk_full.c and
# gk_screen.c of the Mac need more of the Toolbox than tests/fake_mac has:
# cppcheck reads them as text, clang-tidy not at all.
set(mac -Itests/fake_mac -Isrc/platform/mac -Wno-multichar)
file(GLOB plain RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/core/*.c src/platform/mac/*.c)
list(FILTER plain EXCLUDE REGEX "gk_(full|screen)\\.c$")
file(GLOB sdl RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/platform/sdl/*.c demo/demo.c)
set(tidy)
foreach(file ${plain} ${sdl})
    set(sees ${mac})
    if(file IN_LIST sdl)
        set(sees ${SDL2_CFLAGS})
    endif()
    # strcpy and the like are not wrong by themselves, and C89 has no others
    list(APPEND tidy COMMAND clang-tidy --quiet --warnings-as-errors=*
        --checks=-clang-analyzer-security.insecureAPI.* ${file}
        -- -std=gnu89 -Isrc/core -Isrc/platform ${sees})
endforeach()
add_custom_target(health
    COMMAND lizard -C 15 -L 80 -a 7 --warnings_only src tests demo
    COMMAND cppcheck --quiet --error-exitcode=1 --enable=unusedFunction
        --check-level=exhaustive --suppress=unusedFunction:tests/cycles.c --std=c89 -Isrc/core -Isrc/platform -Isrc/platform/mac src tests
    COMMAND cppcheck --quiet --error-exitcode=1 --enable=warning,performance,portability
        --check-level=exhaustive --suppress=missingIncludeSystem --std=c89
        -Isrc/core -Isrc/platform -Isrc/platform/mac src tests demo
    ${tidy}
    COMMAND shellcheck --severity=warning tools/box.sh tools/check.sh
    COMMAND jscpd --min-lines 8 --min-tokens 50 --threshold 0 --reporters console
        src tests cmake demo
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    VERBATIM)
