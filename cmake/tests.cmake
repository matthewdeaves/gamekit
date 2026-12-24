# The tests on a PC.   ctest --output-on-failure
option(SANITIZE "The address and undefined sanitizers" OFF)
if(SANITIZE)
    foreach(layer gk_core gk_platform)
        if(TARGET ${layer})
            target_compile_options(${layer} PUBLIC -g -fsanitize=address,undefined
                -fno-sanitize-recover=undefined)
            target_link_options(${layer} PUBLIC -fsanitize=address,undefined)
        endif()
    endforeach()
    # its business is to read all of the stack, the sanitizer's marks too
    set_source_files_properties(src/platform/mac/gk_stack.c PROPERTIES
        COMPILE_OPTIONS -fno-sanitize=address)
endif()

#   gk_test(NAME [FROM more files...] [ON library...] [SEES folder...] [WITH definition...])
function(gk_test name)
    cmake_parse_arguments(A "" "SOURCE" "FROM;ON;SEES;WITH" ${ARGN})
    if(NOT A_SOURCE)
        set(A_SOURCE ${name})
    endif()
    add_executable(test_${name} tests/test_${A_SOURCE}.c ${A_FROM})
    target_include_directories(test_${name} PRIVATE ${A_SEES})
    target_compile_definitions(test_${name} PRIVATE ${A_WITH})
    target_compile_options(test_${name} PRIVATE -std=gnu89 -O1 -Wall -Wextra -Werror
        -Wno-multichar)
    target_link_libraries(test_${name} gk_core ${A_ON})
    add_test(NAME ${name} COMMAND test_${name})
endfunction()

foreach(name bits1 pic font wire name dirty voice)
    gk_test(${name})
endforeach()

# The Mac's own files over a pretended Toolbox (tests/fake_mac)
#   gk_mac_test(NAME files of src/platform/mac...)
function(gk_mac_test name)
    cmake_parse_arguments(A "" "SOURCE" "FROM;WITH" ${ARGN})
    list(TRANSFORM A_FROM PREPEND src/platform/mac/)
    if(NOT A_SOURCE)
        set(A_SOURCE ${name})
    endif()
    gk_test(${name} SOURCE ${A_SOURCE} FROM ${A_FROM} WITH ${A_WITH}
        SEES tests/fake_mac src/platform src/platform/mac)
endfunction()
gk_mac_test(mac_time SOURCE mac_time FROM gk_time.c gk_stack.c)
gk_mac_test(old_mac_time SOURCE mac_time FROM gk_time.c gk_stack.c WITH OLD_MAC)
gk_mac_test(mac_app FROM gk_app.c)
gk_mac_test(old_mac_app SOURCE mac_app FROM gk_app.c WITH OLD_MAC)
gk_mac_test(mac_input FROM gk_input.c)
gk_mac_test(mac_file FROM gk_file.c)
gk_mac_test(mac_sound FROM gk_sound.c gk_data.c)
gk_mac_test(old_mac_sound SOURCE mac_sound FROM gk_sound.c gk_data.c WITH OLD_MAC)
# the sanitizer would else put locals on a stack of its own
set_tests_properties(mac_time old_mac_time PROPERTIES
    ENVIRONMENT ASAN_OPTIONS=detect_stack_use_after_return=0)

# The SDL platform, with either picture
if(TARGET gk_platform)
    foreach(screen big se)
        set(dir ${CMAKE_CURRENT_BINARY_DIR}/sdl_${screen})
        file(MAKE_DIRECTORY ${dir})
        set(env SDL_VIDEODRIVER=dummy SDL_RENDER_DRIVER=software SDL_AUDIODRIVER=disk
            SDL_DISKAUDIOFILE=${dir}/sound.raw GAMEKIT_DATA=${dir} GAMEKIT_SAVES=${dir}
            USER=Tester ASAN_OPTIONS=detect_leaks=0)
        if(screen STREQUAL "se")
            list(APPEND env GAMEKIT_SCREEN=se)
        endif()
        if(NOT TARGET test_sdl)
            gk_test(sdl ON gk_platform)
            set_tests_properties(sdl PROPERTIES ENVIRONMENT "${env}")
        else()
            add_test(NAME sdl_${screen} COMMAND test_sdl)
            set_tests_properties(sdl_${screen} PROPERTIES ENVIRONMENT "${env}")
        endif()
    endforeach()
endif()
