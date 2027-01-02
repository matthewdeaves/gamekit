# The demo, for each platform: GameKitDemo and its sound
add_custom_command(OUTPUT bell.wav DEPENDS demo/bell.c
    COMMAND ${GK_HOST_CC} -O1 -Wall -o bell ${CMAKE_CURRENT_SOURCE_DIR}/demo/bell.c -lm
    COMMAND ./bell bell.wav VERBATIM)
gk_sounds(GK_DEMO_SOUNDS 1000 ${CMAKE_CURRENT_BINARY_DIR}/bell.wav)
gk_music(GK_DEMO_MUSIC ${CMAKE_CURRENT_SOURCE_DIR}/demo/music)
if(GK_PLATFORM STREQUAL "mac")
    add_application(GameKitDemo demo/demo.c demo/demo.r ${GK_DEMO_SOUNDS}
        ${GK_DEMO_MUSIC} CREATOR GKdm)
    gk_enter(GameKitDemo)
    add_executable(own_se tests/own_se.c)
    target_include_directories(own_se PRIVATE src/platform/mac)
    target_link_libraries(own_se gk_platform)
elseif(TARGET gk_platform)
    add_executable(GameKitDemo demo/demo.c ${GK_DEMO_SOUNDS} ${GK_DEMO_MUSIC})
endif()
if(TARGET GameKitDemo)
    target_include_directories(GameKitDemo PRIVATE ${GK_DEMO_MUSIC_DIR})
    target_compile_options(GameKitDemo PRIVATE -std=c89 -O2 -Wall -Wextra -Werror ${GK_68K_C})
    target_link_libraries(GameKitDemo gk_extra gk_bench)
endif()

# The demo's music as arrays, for tests/test_tune.c, which reads no files
set(bytes)
foreach(part BandSe=macse/band.bank BallSe=macse/ball.tune Band22=mac22/band.bank
        Ball22=mac22/ball.tune End22=mac22/end.tune)
    string(REGEX MATCH "(.*)=(.*)" part ${part})
    set(name k${CMAKE_MATCH_1})
    file(READ ${CMAKE_CURRENT_SOURCE_DIR}/demo/music/${CMAKE_MATCH_2} hex HEX)
    string(REGEX REPLACE "(..)" "0x\\1," hex ${hex})
    string(APPEND bytes "static const unsigned char ${name}[] = {${hex}};\n")
endforeach()
file(GENERATE OUTPUT ${GK_DEMO_MUSIC_DIR}/demo_tunes.h CONTENT "${bytes}")

# The two small programs of the README, built as a reader would
foreach(small Ball Catch)
    string(TOLOWER ${small} dir)
    add_test(NAME ${dir} COMMAND ${CMAKE_CTEST_COMMAND}
        --build-and-test ${CMAKE_CURRENT_SOURCE_DIR}/demo/${dir} ${CMAKE_CURRENT_BINARY_DIR}/${dir}
        --build-generator ${CMAKE_GENERATOR} --build-project ${small} --build-options
        -DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE}
        "-DCMAKE_C_FLAGS=-Wall -Wextra -Werror" -DCMAKE_EXPORT_COMPILE_COMMANDS=ON)
    gk_limit(${dir})
endforeach()
# quick, though that reader says nothing of it
add_test(NAME ball_is_quick COMMAND grep -- "-O2 .*gk_pic.c" ${CMAKE_CURRENT_BINARY_DIR}/ball/compile_commands.json)
set_tests_properties(ball_is_quick PROPERTIES DEPENDS ball)

# Another tune in the folder is in the next build
set(again libAgain.a)
if(GK_PLATFORM STREQUAL "mac")
    set(again Again.bin)
endif()
add_test(NAME music_again COMMAND ${CMAKE_COMMAND} -DGAMEKIT_DIR=${CMAKE_CURRENT_SOURCE_DIR}
    -DDIR=${CMAKE_CURRENT_BINARY_DIR}/music_again -DOUT=${again}
    -DTOOLCHAIN=${CMAKE_TOOLCHAIN_FILE} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/music_again.cmake)
gk_limit(music_again)
