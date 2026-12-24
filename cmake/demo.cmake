# The demo, for each platform: GameKitDemo and its sound
find_program(GK_HOST_CC NAMES gcc cc HINTS /usr/bin REQUIRED)
set(GK_BELL "${CMAKE_CURRENT_BINARY_DIR}/data/snd -1000")
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/data)
add_custom_command(OUTPUT "${GK_BELL}" bell.r DEPENDS demo/bell.c
    COMMAND ${GK_HOST_CC} -O1 -Wall -o bell ${CMAKE_CURRENT_SOURCE_DIR}/demo/bell.c -lm
    COMMAND ./bell "${GK_BELL}" bell.r VERBATIM)
add_custom_target(demo_bell DEPENDS "${GK_BELL}")
if(GK_PLATFORM STREQUAL "mac")
    add_application(GameKitDemo demo/demo.c demo/demo.r ${CMAKE_CURRENT_BINARY_DIR}/bell.r CREATOR GKdm)
elseif(TARGET gk_platform)
    add_executable(GameKitDemo demo/demo.c)
endif()
if(TARGET GameKitDemo)
    add_dependencies(GameKitDemo demo_bell)
    target_compile_options(GameKitDemo PRIVATE -std=c89 -O2 -Wall -Wextra -Werror)
    target_link_libraries(GameKitDemo gk_platform)
endif()

# The program in README.md, so that it stays right
if(TARGET gk_platform AND GK_PLATFORM STREQUAL "sdl")
    file(READ README.md GK_README)
    string(REGEX MATCH "```c\n([^`]*)```" GK_README "${GK_README}")
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/readme.c "${CMAKE_MATCH_1}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS README.md)
    add_executable(readme ${CMAKE_CURRENT_BINARY_DIR}/readme.c)
    target_compile_options(readme PRIVATE -std=c89 -pedantic -Wall -Wextra -Werror)
    target_link_libraries(readme gk_platform)
endif()
