# cmake --build <dir> --target health: limits that fail, over the hand-written
# source. Complexity 15, 80 lines a function, 7 parameters (as many as a copy
# between two pictures has); no part past its lines; no
# call that we know to be broken; no function that nothing calls, tests included; no
# finding of cppcheck (what only the 68000 assembler calls is left out), clang-tidy or shellcheck; no clone,
# a .c against a .h too. The composer's program calls Studio_Sum and
# Studio_DrumSamples as well, and the system's header names what test_mac_screen.c alone calls.
set(mac -Itests/fake_mac -Isrc/platform/mac -Wno-multichar)
file(GLOB plain RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/core/*.c src/platform/*.c
    src/platform/mac/*.c tests/help/*.c tools/*.c tools/sim68k/*.c)
file(GLOB scripts RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} tools/*.sh)
file(GLOB sdl RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/platform/sdl/*.c
    src/studio/*.c demo/demo.c)
file(GLOB_RECURSE headers CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.h)
set(tidied)             # side by side, and only what is another since the last time
foreach(file ${plain} ${sdl})
    set(sees ${mac})
    if(file MATCHES "gk_se.c")
        list(APPEND sees -DOLD_MAC)     # there is none of it on others
    endif()
    if(file IN_LIST sdl)
        set(sees -Isrc/studio -I${GK_DEMO_MUSIC_DIR} ${SDL2_CFLAGS})
    endif()
    # strcpy and the like are not wrong by themselves, and C89 has no others
    string(REPLACE "/" "_" done ${file})
    set(done ${CMAKE_CURRENT_BINARY_DIR}/tidy_${done}.ok)
    add_custom_command(OUTPUT ${done} DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${file} ${headers}
        COMMAND clang-tidy --quiet --warnings-as-errors=*
            --checks=-clang-analyzer-security.insecureAPI.* ${file}
            -- -std=gnu99 -Isrc/core -Isrc/platform ${sees}
        COMMAND ${CMAKE_COMMAND} -E touch ${done}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} VERBATIM)
    list(APPEND tidied ${done})
endforeach()
add_custom_target(health DEPENDS ${tidied}
    COMMAND tools/parts.sh
    COMMAND sh -c "! grep -rnw GetGWorldPixMap src demo tools"  # broken up to 32-Bit QuickDraw 1.2
    COMMAND lizard -C 15 -L 80 -a 7 --warnings_only src tests demo tools
    COMMAND cppcheck --quiet --error-exitcode=1 --enable=unusedFunction -U__mc68000__ -itests/twins.c
        --check-level=exhaustive --suppress=unusedFunction:tests/cycles.c
        --suppress=staticFunction:src/studio/studio.c --suppress=staticFunction:tests/test_mac_screen.c
        --std=c89 -Isrc/core -Isrc/platform -Isrc/platform/mac -Isrc/studio -Itests/help src tests tools
    COMMAND cppcheck --quiet --error-exitcode=1 --enable=warning,performance,portability
        --check-level=exhaustive --suppress=missingIncludeSystem --std=c89
        -Isrc/core -Isrc/platform -Isrc/platform/mac -Isrc/studio -Itests/help src tests demo tools
    COMMAND shellcheck --severity=warning ${scripts}
    COMMAND jscpd --min-lines 8 --min-tokens 50 --threshold 0 --reporters console
        --formats-exts c:c,h --ignore "demo/music/**" src tests cmake demo tools
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    VERBATIM)
