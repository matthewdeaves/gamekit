# The tests on a PC.   ctest --output-on-failure
option(SANITIZE "The address and undefined sanitizers" OFF)
if(SANITIZE)
    foreach(layer gk_core gk_studio gk_platform gk_pages gk_extra gk_bench gk_help)
        if(TARGET ${layer})
            target_compile_options(${layer} PUBLIC -g -fsanitize=address,undefined
                -fno-sanitize-recover=undefined
                # what was never set is never 0 by luck
                -ftrivial-auto-var-init=pattern)
            target_link_options(${layer} PUBLIC -fsanitize=address,undefined)
        endif()
    endforeach()
    # Homebrew's SDL2 is a layer over SDL3, which it does not find by itself in such a program:
    # it opens a box, and waits for a click
    if(APPLE AND TARGET gk_platform)
        pkg_check_modules(SDL3 QUIET sdl3)
        if(SDL3_FOUND)
            target_link_options(gk_core PUBLIC "LINKER:-rpath,${SDL3_LIBDIR}")
        endif()
    endif()
endif()

#   gk_test(NAME [FROM more files...] [ON library...] [SEES folder...] [WITH definition...])
function(gk_test name)
    cmake_parse_arguments(A "" "SOURCE" "FROM;ON;SEES;WITH" ${ARGN})
    if(NOT A_SOURCE)
        set(A_SOURCE ${name})
    endif()
    add_executable(test_${name} tests/test_${A_SOURCE}.c ${A_FROM})
    target_include_directories(test_${name} PRIVATE tests/help
        ${GK_DEMO_MUSIC_DIR} ${A_SEES})
    target_compile_definitions(test_${name} PRIVATE GK_DEBUG ${A_WITH})
    target_compile_options(test_${name} PRIVATE -std=gnu89 -O1 -Wall -Wextra -Werror
        -Wno-multichar)
    target_link_libraries(test_${name} gk_core ${A_ON})
    add_test(NAME ${name} COMMAND test_${name})
    gk_limit(${name})
endfunction()

foreach(name bits1 pic font wire name text dirty voice tune)
    gk_test(${name})
endforeach()
gk_test(snd FROM src/platform/mac/gk_se_words.c SEES src/platform/mac)
add_test(NAME text_not_a_pointer COMMAND ${CMAKE_C_COMPILER} -fsyntax-only -DA_POINTER
    -Isrc/core -Itests/help tests/test_text.c WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
set_tests_properties(text_not_a_pointer PROPERTIES PASS_REGULAR_EXPRESSION "negative")
gk_test(help ON gk_help)
gk_test(net ON gk_help)
gk_test(record ON gk_pages)
gk_test(buttons ON gk_pages)
gk_test(report FROM src/bench/gk_report.c SEES src/platform src/bench)
gk_test(quiet FROM src/bench/gk_quiet.c SEES src/platform src/bench)

# The Mac's own files over a pretended Toolbox (tests/fake_mac)
#   gk_mac_test(NAME files of src/platform/mac...)
function(gk_mac_test name)
    cmake_parse_arguments(A "" "SOURCE" "FROM;WITH" ${ARGN})
    list(TRANSFORM A_FROM PREPEND src/platform/mac/)
    if(NOT A_SOURCE)
        set(A_SOURCE ${name})
    endif()
    gk_test(${name} SOURCE ${A_SOURCE} FROM ${A_FROM} WITH ${A_WITH}
        SEES tests/fake_mac src/platform src/platform/mac src/extra)
endfunction()
gk_mac_test(mac_time SOURCE mac_time FROM gk_time.c gk_trap.c)
gk_mac_test(old_mac_time SOURCE mac_time FROM gk_time.c gk_trap.c WITH OLD_MAC)
gk_mac_test(mac_app FROM gk_app.c gk_owner.c gk_trap.c)
gk_mac_test(old_mac_app SOURCE mac_app FROM gk_app.c gk_owner.c gk_trap.c WITH OLD_MAC)
gk_mac_test(mac_input FROM gk_input.c)
gk_mac_test(mac_leave FROM gk_leave.c)
gk_mac_test(mac_enter FROM enter/gk_enter.c WITH _start=Retro_Start)
gk_mac_test(mac_file FROM gk_file.c gk_trap.c)
gk_mac_test(mac_into FROM ../../extra/mac/gk_into.c)
gk_mac_test(mac_mem FROM ../../extra/mac/gk_mem.c)
gk_test(mac_stack FROM src/bench/mac/gk_stack.c SEES tests/fake_mac src/bench/mac)
# it reads all of the stack, the sanitizer's marks too, which would else put locals on one
# of its own
set_source_files_properties(src/bench/mac/gk_stack.c PROPERTIES COMPILE_OPTIONS -fno-sanitize=address)
set_tests_properties(mac_stack PROPERTIES ENVIRONMENT ASAN_OPTIONS=detect_stack_use_after_return=0)
gk_mac_test(mac_sound FROM ../gk_sound.c gk_speaker.c gk_manager.c gk_data.c gk_trap.c)
gk_mac_test(mac_68k_sound SOURCE mac_sound FROM ../gk_sound.c gk_speaker.c gk_manager.c gk_data.c gk_trap.c WITH MAC_68K)
gk_mac_test(old_mac_sound SOURCE mac_sound FROM ../gk_sound.c gk_speaker.c gk_manager.c gk_data.c gk_trap.c WITH OLD_MAC)
gk_mac_test(mac_tune FROM gk_tune.c gk_channel.c gk_leave.c gk_trap.c)
gk_mac_test(mac_68k_tune SOURCE mac_tune FROM gk_tune.c gk_channel.c gk_leave.c gk_trap.c WITH MAC_68K)
gk_mac_test(old_mac_tune SOURCE mac_tune FROM gk_tune.c gk_se.c gk_se_words.c gk_leave.c gk_speaker.c gk_manager.c gk_trap.c
    WITH OLD_MAC)
gk_mac_test(mac_screen FROM gk_screen.c gk_full.c gk_leave.c gk_trap.c)
gk_mac_test(old_mac_screen SOURCE mac_screen FROM gk_screen.c gk_full.c gk_leave.c gk_trap.c WITH OLD_MAC)

# The SDL platform, with either picture
if(TARGET gk_platform)
    # the test has functions of its own in the place of SDL's
    gk_test(sdl_sound FROM src/platform/gk_sound.c src/platform/sdl/gk_speaker.c ON PkgConfig::SDL2 SEES src/platform)
    # and with the demo's music; the studio is C11
    gk_test(sdl_tune FROM src/platform/sdl/gk_tune.c ${GK_DEMO_MUSIC} ON gk_studio PkgConfig::SDL2
        SEES src/platform ${GK_DEMO_MUSIC_DIR})
    gk_test(sdl_takes FROM src/platform/sdl/gk_tune.c ON gk_studio PkgConfig::SDL2 SEES src/platform)
    foreach(screen big se)
        set(dir ${CMAKE_CURRENT_BINARY_DIR}/sdl_${screen})
        file(MAKE_DIRECTORY ${dir})
        set(env SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=dummy
            GAMEKIT_DATA=${dir} GAMEKIT_SAVES=${dir}
            USER=Tester)
        list(APPEND env GAMEKIT_SCREEN=${screen})       # "big" is no name it knows
        # two programs: Mull takes one that it has seen as done
        gk_test(sdl_${screen} SOURCE sdl ON gk_extra ${CMAKE_DL_LIBS})
        set_tests_properties(sdl_${screen} PROPERTIES ENVIRONMENT "${env}")
    endforeach()
endif()

# A processor's name that no compiler of ours has
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/names/right.c "#if defined(__ppc__) || \\\n  defined(__mc68000__)\n")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/names/wrong.c "#if defined(__ppc__) || \\\n  defined(__powerpc__)\n")
add_test(NAME cpu_names COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tools/cpu_names.sh names
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
set_tests_properties(cpu_names PROPERTIES PASS_REGULAR_EXPRESSION "^names/wrong.c:2: __powerpc__ is no name[^\n]*\n$")

# The profiler for programs on an emulated Mac SE
add_executable(seprof tools/seprof.c)
target_compile_options(seprof PRIVATE -std=gnu99 -O2 -Wall -Wextra -Werror)
gk_test(seprof WITH SEPROF="$<TARGET_FILE:seprof>")

# The downloads of a game: tools/release, but for what needs Apple
add_test(NAME release COMMAND ${CMAKE_COMMAND} -E env CC=${CMAKE_C_COMPILER}
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/release.sh ${CMAKE_CURRENT_BINARY_DIR}/release)
gk_limit(release)
