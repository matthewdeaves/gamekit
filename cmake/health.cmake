# What a repo is measured by, one for all our games. Whatever is over a limit fails.
#   include(${GAMEKIT_DIR}/cmake/health.cmake)
#   gk_tidy([ANALYZE] FROM file.c... SEES -Ifolder...)      as often as the flags differ;
#                                                   ANALYZE: gcc -fanalyzer too
#   gk_health(SOURCES src tests tools SCRIPTS tools/box.sh...)
# and cmake --build <dir> --target health: complexity 15, 80 lines a function, 7
# parameters (as many as a copy between two pictures has); no function that nothing
# calls, tests included; no finding of cppcheck, clang-tidy or shellcheck; no clone, a
# .c against a .h too; no processor's name that no compiler of ours defines.
# More words for gk_health:
#   SEES    -I... for cppcheck
#   ALLOW   --suppress=... for cppcheck; say why beside it
#   STYLE   folders where a finding of cppcheck about style fails too, unless
#           "cppcheck-suppress NAME ; why" stands there
#   LEAVE   patterns of files that may repeat themselves
#   FIRST   COMMAND ...    what this repo alone is measured by
include_guard()
set(GK_CPU_NAMES ${CMAKE_CURRENT_LIST_DIR}/../tools/cpu_names.sh CACHE INTERNAL "")

# A file is looked at again when it or a header is another than the last time.
function(gk_tidy)
    cmake_parse_arguments(A "ANALYZE" "" "FROM;SEES" ${ARGN})
    file(GLOB_RECURSE headers CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/*.h
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.h)
    foreach(file ${A_FROM})
        set(analyze)
        if(A_ANALYZE)
            set(analyze COMMAND gcc -std=gnu99 -O1 -fanalyzer -Werror -c -o /dev/null ${A_SEES} ${file})
        endif()
        string(REPLACE "/" "_" done ${file})
        set(done ${CMAKE_CURRENT_BINARY_DIR}/tidy_${done}.ok)
        # strcpy and the like are not wrong by themselves, and C89 has no others
        add_custom_command(OUTPUT ${done} DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${file} ${headers}
            COMMAND clang-tidy --quiet --warnings-as-errors=*
                --checks=-clang-analyzer-security.insecureAPI.* ${file} -- -std=gnu99 ${A_SEES}
            ${analyze}
            COMMAND ${CMAKE_COMMAND} -E touch ${done}
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} VERBATIM)
        set_property(DIRECTORY APPEND PROPERTY GK_TIDIED ${done})
    endforeach()
endfunction()

function(gk_health)
    cmake_parse_arguments(A "" "" "SOURCES;SCRIPTS;SEES;ALLOW;STYLE;LEAVE;FIRST" ${ARGN})
    get_property(tidied DIRECTORY PROPERTY GK_TIDIED)
    set(check cppcheck --quiet --error-exitcode=1 --check-level=exhaustive --std=c89 --inline-suppr
        --suppress=missingIncludeSystem --suppress=unmatchedSuppression ${A_ALLOW} ${A_SEES})
    foreach(folder ${A_STYLE})
        list(APPEND A_FIRST COMMAND ${check} --enable=style --inconclusive --suppress=funcArgNamesDifferent ${folder})
    endforeach()
    if(A_LEAVE)                 # an empty pattern leaves out everything, and all is well
        list(JOIN A_LEAVE "," A_LEAVE)
        list(PREPEND A_LEAVE --ignore)
    endif()
    add_custom_target(health DEPENDS ${tidied}
        ${A_FIRST}
        COMMAND ${GK_CPU_NAMES} ${A_SOURCES}
        COMMAND lizard -l cpp -C 15 -L 80 -a 7 --warnings_only ${A_SOURCES}
        COMMAND ${check} --enable=unusedFunction -U__mc68000__ ${A_SOURCES}
        COMMAND ${check} --enable=warning,performance,portability ${A_SOURCES}
        COMMAND shellcheck ${A_SCRIPTS}
        COMMAND jscpd --min-lines 6 --min-tokens 50 --threshold 0 --reporters console
            --formats-exts c:c,h ${A_LEAVE} ${A_SOURCES} cmake
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        VERBATIM)
endfunction()
