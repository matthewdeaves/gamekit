# gk_music(VAR FOLDER): what compose, the composer's program, made for a game,
# as files for its add_application or add_executable; they are in the list VAR:
#   gk_music(MUSIC music)
#   add_application(Game main.c game.r ${MUSIC})
#   target_include_directories(Game PRIVATE ${MUSIC_DIR})
# FOLDER has macse, mac11, mac22 and modern. The folder VAR_DIR gets music.h with
# the numbers of the pieces, MUSIC_TITLE ..., and of the figures, FIGURE_GAIN ...
# Another tune or bank in FOLDER, and the next build has it.
set(GK_TUNE_H ${CMAKE_CURRENT_LIST_DIR}/../src/platform/gk_tune.h CACHE INTERNAL "")
function(gk_music var folder)
    set(dir ${CMAKE_CURRENT_BINARY_DIR}/music)
    get_filename_component(folder ${folder} ABSOLUTE)
    foreach(needed modern/music.h modern/music.c macse/band.bank mac11/band.bank mac22/band.bank)
        if(NOT EXISTS ${folder}/${needed})
            message(FATAL_ERROR "gk_music: ${folder}/${needed} is missing. Compose, the composer's program, makes the folder")
        endif()
    endforeach()
    # what is made below is made again when one of them changes, comes or goes
    file(GLOB made CONFIGURE_DEPENDS ${folder}/mac*/*.tune ${folder}/mac*/*.bank)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        ${made} ${folder}/modern/music.h ${folder}/modern/music.c)
    set(sums)                   # so that Rez sees another file too
    foreach(file ${made})
        file(SHA1 ${file} sum)
        string(APPEND sums "// ${sum}\n")
    endforeach()
    file(READ ${folder}/modern/music.h pieces)
    string(REGEX MATCHALL "MUSIC_[A-Z0-9_]+," pieces "${pieces}")
    list(REMOVE_ITEM pieces MUSIC_PIECES,)
    list(LENGTH pieces many)
    file(STRINGS ${GK_TUNE_H} most REGEX "define GK_TUNE_MOST")
    string(REGEX MATCH "[0-9]+" most "${most}")
    if(many GREATER most)
        message(FATAL_ERROR "gk_music: ${many} pieces in ${folder}, and GameKit has room for ${most}")
    endif()
    file(READ ${folder}/modern/music.c figures)
    string(REGEX MATCH "StudioFigure kFigure[^;]*" figures "${figures}")
    string(REGEX MATCHALL "{ \"[a-z0-9_]+" figures "${figures}")
    list(TRANSFORM figures REPLACE "{ \"(.*)" "FIGURE_\\1,")
    list(TRANSFORM figures TOUPPER)
    string(REPLACE ";" "\n    " enum "${pieces};MUSIC_PIECES")
    if(figures)
        string(REPLACE ";" "\n    " figures "${figures};FIGURES")
        string(APPEND enum "\n};\nenum {\n    ${figures}")
    endif()
    file(GENERATE OUTPUT ${dir}/music.h CONTENT
        "/* Written by gk_music() in GameKit's cmake/music.cmake. */\nenum {\n    ${enum}\n};\n")

    set(shape)
    set(id 0)
    set(rez "data 'TBNK' (128) { $$read(\"${folder}/macse/band.bank\") };
data 'TBNK' (129) { $$read(\"${folder}/mac11/band.bank\") };
data 'TBNK' (130) { $$read(\"${folder}/mac22/band.bank\") };\n${sums}")
    foreach(piece ${pieces})
        string(REGEX REPLACE "MUSIC_(.*)," "\\1" name ${piece})
        string(TOLOWER ${name} name)
        set(first 1000)
        foreach(kind macse mac11 mac22)
            math(EXPR at "${first} + ${id}")
            if(EXISTS ${folder}/${kind}/${name}.tune)
                string(APPEND rez "data 'TUNE' (${at}) { $$read(\"${folder}/${kind}/${name}.tune\") };\n")
            endif()
            math(EXPR first "${first} + 100")
        endforeach()
        # the sections of a take and the ticks of a bar: see src/core/tune.c
        file(READ ${folder}/mac22/${name}.tune head OFFSET 9 LIMIT 2 HEX)
        string(REGEX REPLACE "(..)(..)" "    { 0x\\1, 0x\\2 },\n" head ${head})
        string(APPEND shape "${head}")
        math(EXPR id "${id} + 1")
    endforeach()

    if(CMAKE_SYSTEM_NAME MATCHES "Retro68|RetroPPC")
        file(GENERATE OUTPUT ${dir}/music.r CONTENT "${rez}")
        set(${var} ${dir}/music.r PARENT_SCOPE)
    else()
        file(GENERATE OUTPUT ${dir}/tunes.c CONTENT "/* Written by gk_music() in GameKit's cmake/music.cmake. */
#include \"gk_tunes.h\"
#include \"${folder}/modern/music.h\"

static const GkTuneShape kShape[MUSIC_PIECES] = {
${shape}};
const GkTunes kGkTunes = { &kBand, kPiece, kShape, MUSIC_PIECES };\n")
        set(${var} ${folder}/modern/music.c ${dir}/tunes.c PARENT_SCOPE)
    endif()
    set(${var}_DIR ${dir} PARENT_SCOPE)
endfunction()
