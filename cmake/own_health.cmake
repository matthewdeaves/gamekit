# cmake --build <dir> --target health, for this repo: see health.cmake. No part past its
# lines, and no call that we know to be broken.
include(cmake/health.cmake)
file(GLOB plain RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/core/*.c src/platform/*.c
    src/platform/mac/*.c src/platform/mac/enter/*.c tests/help/*.c tools/*.c tools/sim68k/*.c)
file(GLOB scripts RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} tools/*.sh)
file(GLOB sdl RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} src/platform/sdl/*.c
    src/studio/*.c demo/demo.c)
set(se src/platform/mac/gk_se.c)
list(REMOVE_ITEM plain ${se})
set(mac -Isrc/core -Isrc/platform -Isrc/platform/mac -Itests/fake_mac -Wno-multichar)
gk_tidy(FROM ${plain} SEES ${mac})
gk_tidy(FROM ${se} SEES ${mac} -DOLD_MAC)       # there is none of it on others
gk_tidy(FROM ${sdl} SEES -Isrc/core -Isrc/platform -Isrc/studio -I${GK_DEMO_MUSIC_DIR} ${SDL2_CFLAGS})
gk_health(SOURCES src tests demo tools SCRIPTS ${scripts} STYLE src LEAVE "demo/music/**"
    SEES -Isrc/core -Isrc/platform -Isrc/platform/mac -Isrc/studio -Itests/help
    FIRST COMMAND tools/parts.sh
        COMMAND sh -c "! grep -rnw GetGWorldPixMap src demo tools"      # broken up to 32-Bit QuickDraw 1.2
        COMMAND sh -c "! grep -rnwE 'str(n?cpy|n?cat)|v?sprintf' src demo"      # gk_text.h knows the end
    ALLOW -itests/twins.c               # the assembler's twins, a second time
        --suppress=unusedFunction:tests/cycles.c        # its own main
        --suppress=staticFunction:src/studio/studio.c   # the composer's program calls them
        --suppress=staticFunction:tests/test_mac_screen.c)      # the system's header names them
