# cmake --build <dir> --target health, for this repo: see health.cmake. No part past its
# lines, no routine slower without a reason, and no call that we know to be broken.
include(cmake/health.cmake)
file(GLOB plain RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/core/*.c src/platform/*.c
    src/platform/mac/*.c src/platform/mac/enter/*.c src/extra/*.c src/extra/mac/*.c src/bench/*.c src/bench/mac/*.c tests/help/*.c tools/*.c tools/release/*.c tools/sim68k/*.c)
file(GLOB scripts RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} tools/*.sh tools/release/*.sh tests/*.sh)
file(GLOB sdl RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/platform/sdl/*.c src/extra/sdl/*.c
    src/studio/*.c demo/demo.c)
set(se src/platform/mac/gk_se.c)
list(REMOVE_ITEM plain ${se} tools/seprof.c)
set(mac -Isrc/core -Isrc/platform -Isrc/extra -Isrc/bench -Isrc/bench/mac -Isrc/platform/mac -Itests/fake_mac -Wno-multichar)
gk_tidy(ANALYZE FROM ${plain} SEES ${mac})
gk_tidy(FROM tools/seprof.c)    # gcc takes the realloc of a list in a loop for a second free
gk_tidy(ANALYZE FROM ${se} SEES ${mac} -DOLD_MAC)       # there is none of it on others
gk_tidy(ANALYZE FROM ${sdl} SEES -Isrc/core -Isrc/platform -Isrc/extra -Isrc/bench -Isrc/studio -I${GK_DEMO_MUSIC_DIR} ${SDL2_CFLAGS})
gk_health(SOURCES src tests demo tools SCRIPTS ${scripts} STYLE src LEAVE "demo/music/**" "**/cycles*.txt"
    SEES -Isrc/core -Isrc/platform -Isrc/extra -Isrc/bench -Isrc/platform/mac -Isrc/studio -Itests/help
    FIRST COMMAND tools/parts.sh
        COMMAND tools/cycles.sh
        COMMAND sh -c "! grep -rnw GetGWorldPixMap src demo tools"      # broken up to 32-Bit QuickDraw 1.2
    ALLOW -itests/twins.c               # the assembler's twins, a second time
        --suppress=unusedFunction:tests/cycles.c        # its own main
        --suppress=staticFunction:src/studio/studio.c   # the composer's program calls them
        --suppress=staticFunction:tests/test_mac_screen.c)      # the system's header names them
include(cmake/bounded.cmake)
gk_bounded(src demo)
