#!/bin/sh
# How many lines each part has, and whether that is more than CLAUDE.md, rule 10,
# allows it. The font's table counts nowhere.
#   tools/parts.sh users FOLDER@BRANCH...
# a table of which games call which functions, from their git repos (rule 1).
set -eu
cd "$(dirname "$0")/.."

users() {
    for header in src/core/gk_*.h src/platform/gk_*.h src/platform/mac/gk_full.h src/platform/mac/gk_leave.h \
        src/platform/mac/gk_mac.h src/extra/gk_*.h src/bench/gk_*.h tests/help/gk_*.h; do
        sed 's|^ \*.*||; s|/\*.*||' "$header" | grep -oE '\bGk[A-Za-z0-9]+_[A-Za-z0-9_]+\(' | tr -d '(' | sort -u |
        while read -r name; do
            by=
            for game in "$@"; do
                folder=${game%@*}
                git -C "$folder" grep -qw "$name" "${game#*@}" -- '*.c' '*.h' '*.S' '*.cmake' ':!*fake*' || continue
                by="$by, $(basename "$folder" | sed 's/^old-mac-//')"
            done
            own=$(basename "$header" .h)
            grep -rqw "$name" src demo --include='*.c' --exclude="$own.c" --exclude="${own}_*.c" && by="$by, GameKit"
            echo "$(basename "$header")|${by#, }|$name"
        done
    done | awk -F'|' '
        { k = $1 "|" $2; if (!(k in names)) order[++n] = k; names[k] = names[k] (names[k] ? ", " : "") "`" $3 "`" }
        END { for (i = 1; i <= n; i++) { split(order[i], a, "|"); print "| `" a[1] "` | " names[order[i]] " | " (a[2] ? a[2] : "none") " |" } }'
}
if [ "${1:-}" = users ]; then
    shift
    users "$@"
    exit
fi
over=0

part() {
    name=$1 most=$2
    shift 2
    lines=$(cat "$@" | wc -l)
    echo "$name: $lines of $most"
    [ "$lines" -lt "$most" ] || { echo "$name: must be fewer"; over=1; }
}

music=$(ls src/studio/* src/core/tune*.[ch] src/core/touch.h src/platform/gk_tune.h \
    src/platform/mac/gk_tune.c src/platform/mac/gk_channel.c src/platform/mac/gk_music.h \
    src/platform/mac/gk_se*)
all=$(ls src/core/*.[ch] src/platform/*.[ch] src/platform/mac/*.[ch] src/platform/mac/enter/*)
# In the plain part 40 are for GkSound_Quick, by which FuseBots drops 357 lines of its own.
# shellcheck disable=SC2046,SC2086
{
    part "the plain part and the Mac" 3535 \
        $(echo $all $music | tr ' ' '\n' | sort | uniq -u | grep -v '^src/studio\|font8x8')
    part "music" 2240 $music
    part "SDL2" 1000 src/platform/sdl/*
    part "what a game links besides" 400 $(find src/extra -name '*.[ch]')
    part "what only a bench links" 180 $(find src/bench -name '*.[ch]')
    part "for a 68000" 1200 src/core/*.S
}
exit $over
