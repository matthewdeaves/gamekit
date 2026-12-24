# cmake --build <dir> --target health: limits that fail, over the hand-written
# source. Complexity 15, 80 lines a function, 7 parameters (as many as a copy
# between two pictures has); no function that nothing calls, tests included; no
# finding of cppcheck, clang-tidy or shellcheck; no clone,
# a .c against a .h too. The composer's program calls Studio_Sum and
# Studio_DrumSamples as well.
set(mac -Itests/fake_mac -Isrc/platform/mac -Wno-multichar)
file(GLOB plain RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/core/*.c src/platform/*.c
    src/platform/mac/*.c tests/help/*.c tools/sim68k/*.c)
file(GLOB sdl RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/platform/sdl/*.c
    src/studio/*.c demo/demo.c)
set(tidy)
foreach(file ${plain} ${sdl})
    set(sees ${mac})
    if(file IN_LIST sdl)
        set(sees -Isrc/studio -I${GK_DEMO_MUSIC_DIR} ${SDL2_CFLAGS})
    endif()
    # strcpy and the like are not wrong by themselves, and C89 has no others
    list(APPEND tidy COMMAND clang-tidy --quiet --warnings-as-errors=*
        --checks=-clang-analyzer-security.insecureAPI.* ${file}
        -- -std=gnu99 -Isrc/core -Isrc/platform ${sees})
endforeach()
add_custom_target(health
    COMMAND lizard -C 15 -L 80 -a 7 --warnings_only src tests demo tools
    COMMAND cppcheck --quiet --error-exitcode=1 --enable=unusedFunction
        --check-level=exhaustive --suppress=unusedFunction:tests/cycles.c
        --suppress=staticFunction:src/studio/studio.c --std=c89 -Isrc/core -Isrc/platform -Isrc/platform/mac -Isrc/studio -Itests/help src tests tools
    COMMAND cppcheck --quiet --error-exitcode=1 --enable=warning,performance,portability
        --check-level=exhaustive --suppress=missingIncludeSystem --std=c89
        -Isrc/core -Isrc/platform -Isrc/platform/mac -Isrc/studio -Itests/help src tests demo tools
    ${tidy}
    COMMAND shellcheck --severity=warning tools/box.sh tools/check.sh
    COMMAND jscpd --min-lines 8 --min-tokens 50 --threshold 0 --reporters console
        --formats-exts c:c,h --ignore "demo/music/**" src tests cmake demo tools
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    VERBATIM)
