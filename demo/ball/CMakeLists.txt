cmake_minimum_required(VERSION 3.15)
project(Ball C)
set(GAMEKIT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../.. CACHE PATH "GameKit's folder")
if(CMAKE_SYSTEM_NAME STREQUAL "Retro68")    # GCC 16.1 for the 68000 has a fault
    add_compile_options($<$<COMPILE_LANGUAGE:C>:-fno-fold-mem-offsets>)
endif()
add_subdirectory(${GAMEKIT_DIR} ${CMAKE_BINARY_DIR}/gamekit)
if(COMMAND add_application)             # Retro68: a Mac program
    add_application(Ball ball.c ball.r CREATOR Ball)
else()
    add_executable(Ball ball.c)
endif()
target_link_libraries(Ball gk_platform)
