#!/bin/sh
# How many lines each part has, and whether that is more than CLAUDE.md, rule 10,
# allows it. The font's table counts nowhere.
set -eu
cd "$(dirname "$0")/.."
over=0

part() {
    name=$1 most=$2
    shift 2
    lines=$(cat "$@" | wc -l)
    echo "$name: $lines of $most"
    [ "$lines" -lt "$most" ] || over=1
}

music=$(ls src/studio/* src/core/tune*.[ch] src/core/chord.h src/platform/gk_tune.h \
    src/platform/mac/gk_tune.c src/platform/mac/gk_channel.c src/platform/mac/gk_music.h \
    src/platform/mac/gk_se*)
all=$(ls src/core/*.[ch] src/platform/*.[ch] src/platform/mac/*)
# shellcheck disable=SC2046,SC2086
{
    part "the plain part and the Mac" 3450 \
        $(echo $all $music | tr ' ' '\n' | sort | uniq -u | grep -v '^src/studio\|font8x8')
    part "music" 2200 $music
    part "SDL2" 1000 src/platform/sdl/*
    part "for a 68000" 1200 src/core/*.S
}
exit $over
