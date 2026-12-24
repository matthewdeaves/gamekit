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

foreach(name bits1 pic font wire name dirty)
    gk_test(${name})
endforeach()

# The Mac's own files over a pretended Toolbox (tests/fake_mac)
#   gk_mac_test(NAME files of src/platform/mac...)
function(gk_mac_test name)
    cmake_parse_arguments(A "" "SOURCE" "FROM;WITH" ${ARGN})
    list(TRANSFORM A_FROM PREPEND src/platform/mac/)
    gk_test(${name} SOURCE ${A_SOURCE} FROM ${A_FROM} WITH ${A_WITH}
        SEES tests/fake_mac src/platform src/platform/mac)
endfunction()
gk_mac_test(mac_time SOURCE mac_time FROM gk_time.c gk_stack.c)
gk_mac_test(old_mac_time SOURCE mac_time FROM gk_time.c gk_stack.c WITH OLD_MAC)
# the sanitizer would else put locals on a stack of its own
set_tests_properties(mac_time old_mac_time PROPERTIES
    ENVIRONMENT ASAN_OPTIONS=detect_stack_use_after_return=0)
