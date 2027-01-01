# A test: another tune in a game's music folder, or another order of the pieces, and
# the next build has it; and what gk_music says when the folder is not all there.
#   cmake -DGAMEKIT_DIR=.. -DDIR=.. -DOUT=what is built [-DTOOLCHAIN=..] -P music_again.cmake
file(REMOVE_RECURSE ${DIR})
file(COPY ${GAMEKIT_DIR}/tests/music_again/ DESTINATION ${DIR})
file(COPY ${GAMEKIT_DIR}/demo/music/ DESTINATION ${DIR}/music PATTERN scores EXCLUDE)

function(build sum)
    if(CMAKE_HOST_APPLE)                # its make sees whole seconds only
        execute_process(COMMAND ${CMAKE_COMMAND} -E sleep 1.1)
    endif()
    execute_process(COMMAND ${CMAKE_COMMAND} --build ${DIR}/b OUTPUT_QUIET COMMAND_ERROR_IS_FATAL ANY)
    file(SHA1 ${DIR}/b/${OUT} made)
    set(${sum} ${made} PARENT_SCOPE)
endfunction()
function(configure result said)
    execute_process(COMMAND ${CMAKE_COMMAND} -S ${DIR} -B ${DIR}/b -DGAMEKIT_DIR=${GAMEKIT_DIR}
        -DCMAKE_TOOLCHAIN_FILE=${TOOLCHAIN} OUTPUT_QUIET RESULT_VARIABLE is ERROR_VARIABLE why)
    set(${result} ${is} PARENT_SCOPE)
    set(${said} "${why}" PARENT_SCOPE)
endfunction()

configure(failed why)
if(failed)
    message(FATAL_ERROR "${why}")
endif()
build(first)
build(same)
file(COPY_FILE ${DIR}/music/mac22/end.tune ${DIR}/music/mac22/ball.tune)
build(tune)
file(READ ${DIR}/music/modern/music.h pieces)
string(REGEX REPLACE "(MUSIC_[A-Z]+),([ \n]*)(MUSIC_[A-Z]+)," "\\3,\\2\\1," pieces "${pieces}")
file(WRITE ${DIR}/music/modern/music.h "${pieces}")
build(order)
if(NOT first STREQUAL same OR first STREQUAL tune OR tune STREQUAL order)
    message(FATAL_ERROR "built: ${first}, again ${same}, another tune ${tune}, another order ${order}")
endif()
file(REMOVE ${DIR}/music/modern/music.h)
configure(failed why)
if(NOT failed OR NOT why MATCHES "modern/music.h[ \n]+is[ \n]+missing")     # CMake breaks the line anywhere
    message(FATAL_ERROR "without music.h: ${failed} ${why}")
endif()
