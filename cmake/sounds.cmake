# gk_sounds(VAR FIRST file.wav ...): the game's sounds, FIRST being the id that
# GkSound_Open gets, as sources for its add_application or add_executable:
#   gk_sounds(SOUNDS 1000 sounds/step.wav sounds/bang.wav)
#   add_application(Game main.c game.r ${SOUNDS})
# The game gets their numbers and how many they are from sounds.h, named as VAR:
#   enum { SOUND_STEP, SOUND_BANG, SOUND_COUNT };
# Two programs with the same sounds each wait for them, or both make them at once:
#   add_dependencies(Game make_SOUNDS)
#   add_dependencies(Bench make_SOUNDS)
# On a PC they are files in the folder `data` beside the program.
find_program(GK_HOST_CC NAMES gcc cc HINTS /usr/bin REQUIRED)
set(GK_WAV2SND ${CMAKE_CURRENT_LIST_DIR}/../tools/wav2snd.c CACHE INTERNAL "")
function(gk_sounds var first)
    set(dir ${CMAKE_CURRENT_BINARY_DIR}/${var})
    set(data ${CMAKE_CURRENT_BINARY_DIR}/data)
    file(MAKE_DIRECTORY ${dir} ${data})
    set(waves)
    set(names)
    foreach(wave ${ARGN})
        get_filename_component(name ${wave} NAME_WE)
        string(MAKE_C_IDENTIFIER SOUND_${name} name)
        string(APPEND names "${name}, ")
        get_filename_component(wave ${wave} ABSOLUTE)
        list(APPEND waves ${wave})
    endforeach()
    string(TOUPPER "${names}" names)
    string(TOLOWER ${var} header)
    file(GENERATE OUTPUT ${dir}/${header}.h CONTENT "enum { ${names}SOUND_COUNT };\n")
    include_directories(${dir})
    add_custom_command(OUTPUT ${dir}/sounds.r DEPENDS ${waves} ${GK_WAV2SND}
        COMMAND ${GK_HOST_CC} -O1 -o ${dir}/wav2snd ${GK_WAV2SND}
        COMMAND ${dir}/wav2snd ${first} ${data} ${dir}/sounds.r ${waves} VERBATIM)
    add_custom_target(make_${var} DEPENDS ${dir}/sounds.r)
    set(${var} ${dir}/sounds.r PARENT_SCOPE)
endfunction()
