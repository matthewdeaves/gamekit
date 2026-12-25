# gk_enter(TARGET): a Mac program for a 68000 that looks, before all else, whether it has
# the memory that its 'SIZE' (-1) names as the least. If not, it shows the game's alert
# 128 (ALRT and DITL, as in demo/demo.r) and ends. System 6 without MultiFinder starts it
# with whatever there is, and Retro68's own start then ends in a system error. Elsewhere
# it does nothing: a Power Mac goes by 'SIZE' itself.
set(GK_ENTER ${CMAKE_CURRENT_LIST_DIR}/../src/platform/mac/enter/gk_enter.c CACHE INTERNAL "")
function(gk_enter target)
    if(CMAKE_SYSTEM_NAME STREQUAL "Retro68")
        add_library(${target}_enter OBJECT ${GK_ENTER})
        target_compile_options(${target}_enter PRIVATE -O2 -Wall -Wextra -Wno-multichar
            -mpcrel -fno-fold-mem-offsets)
        target_link_libraries(${target} $<TARGET_OBJECTS:${target}_enter>)
        target_link_options(${target} PRIVATE LINKER:-e,GkEnter)
    endif()
endfunction()
