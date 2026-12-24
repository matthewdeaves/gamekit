# gk_sounds(VAR FIRST file.wav ...): the game's sounds, FIRST being the id that
# GkSound_Open gets, as sources for its add_application or add_executable:
#   gk_sounds(SOUNDS 1000 sounds/step.wav sounds/bang.wav)
#   add_application(Game main.c game.r ${SOUNDS})
# On a PC they are files in the folder `data` beside the program.
find_program(GK_HOST_CC NAMES gcc cc HINTS /usr/bin REQUIRED)
set(GK_WAV2SND ${CMAKE_CURRENT_LIST_DIR}/../tools/wav2snd.c CACHE INTERNAL "")
function(gk_sounds var first)
    set(dir ${CMAKE_CURRENT_BINARY_DIR}/${var})
    set(data ${CMAKE_CURRENT_BINARY_DIR}/data)
    file(MAKE_DIRECTORY ${dir} ${data})
    set(waves)
    foreach(wave ${ARGN})
        get_filename_component(wave ${wave} ABSOLUTE)
        list(APPEND waves ${wave})
    endforeach()
    add_custom_command(OUTPUT ${dir}/sounds.r DEPENDS ${waves} ${GK_WAV2SND}
        COMMAND ${GK_HOST_CC} -O1 -o ${dir}/wav2snd ${GK_WAV2SND}
        COMMAND ${dir}/wav2snd ${first} ${data} ${dir}/sounds.r ${waves} VERBATIM)
    set(${var} ${dir}/sounds.r PARENT_SCOPE)
endfunction()
