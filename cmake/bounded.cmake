# Text goes into its field through gk_text.h, which knows where the field ends. In any
# repo, whatever its health is made of:
#   include(${GAMEKIT_DIR}/cmake/bounded.cmake)
#   gk_bounded(src mac server)              after add_custom_target(health ...)
# A bare call in a .c or .h there fails health, with its line.
include_guard()

function(gk_bounded)
    add_custom_target(bounded
        COMMAND sh -c "! grep -rnE '\\b(strn?cpy|strn?cat|v?sprintf)[[:space:]]*\\(' --include='*.[ch]' \"$@\"" sh ${ARGN}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} VERBATIM)
    add_dependencies(health bounded)
endfunction()
