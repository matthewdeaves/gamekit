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
elseif(TARGET gk_platform)
    add_executable(GameKitDemo demo/demo.c ${GK_DEMO_SOUNDS} ${GK_DEMO_MUSIC})
endif()
if(TARGET GameKitDemo)
    target_include_directories(GameKitDemo PRIVATE ${GK_DEMO_MUSIC_DIR})
    target_compile_options(GameKitDemo PRIVATE -std=c89 -O2 -Wall -Wextra -Werror ${GK_68K_C})
    target_link_libraries(GameKitDemo gk_platform)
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

# The game in README.md, built as a reader would
file(READ README.md page)
foreach(part c cmake rez)
    string(REGEX MATCH "```${part}\n([^`]*)```" found "${page}")
    set(${part} "${CMAKE_MATCH_1}")
endforeach()
file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/ball/ball.c CONTENT "${c}")
# word for word: its generator expression is for the reader's own build
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/ball/CMakeLists.txt "${cmake}")
file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/ball/ball.r CONTENT "${rez}")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS README.md)
add_test(NAME readme COMMAND ${CMAKE_CTEST_COMMAND}
    --build-and-test ${CMAKE_CURRENT_BINARY_DIR}/ball ${CMAKE_CURRENT_BINARY_DIR}/ball/build
    --build-generator ${CMAKE_GENERATOR} --build-project Ball --build-options
    -DCMAKE_TOOLCHAIN_FILE=${CMAKE_TOOLCHAIN_FILE} -DGAMEKIT_DIR=${CMAKE_CURRENT_SOURCE_DIR}
    "-DCMAKE_C_FLAGS=-Wall -Wextra -Werror")
gk_limit(readme)

# Another tune in the folder is in the next build
set(again libAgain.a)
if(GK_PLATFORM STREQUAL "mac")
    set(again Again.bin)
endif()
add_test(NAME music_again COMMAND ${CMAKE_COMMAND} -DGAMEKIT_DIR=${CMAKE_CURRENT_SOURCE_DIR}
    -DDIR=${CMAKE_CURRENT_BINARY_DIR}/music_again -DOUT=${again}
    -DTOOLCHAIN=${CMAKE_TOOLCHAIN_FILE} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/music_again.cmake)
gk_limit(music_again)
