#!/bin/sh
# How many lines each part has, and whether that is more than CLAUDE.md, rule 10,
# allows it. The font's table counts nowhere.
#   tools/parts.sh users FOLDER@BRANCH...
# the table in MIGRATION.md: which games call which functions (rule 1). On the
# machine itself, where the games' repos are.
set -eu
cd "$(dirname "$0")/.."

users() {
    for header in src/core/gk_*.h src/platform/gk_*.h src/platform/mac/gk_full.h src/platform/mac/gk_leave.h \
        src/platform/mac/gk_mac.h tests/help/gk_*.h; do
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
    [ "$lines" -lt "$most" ] || over=1
}

music=$(ls src/studio/* src/core/tune*.[ch] src/core/touch.h src/platform/gk_tune.h \
    src/platform/mac/gk_tune.c src/platform/mac/gk_channel.c src/platform/mac/gk_music.h \
    src/platform/mac/gk_se*)
all=$(ls src/core/*.[ch] src/platform/*.[ch] src/platform/mac/*.[ch] src/platform/mac/enter/*)
# shellcheck disable=SC2046,SC2086
{
    # 3,450 until 26 December 2026. 50 more, and only for faults cured that day: hooks of
    # the system must be given back while another program is in front, and memory that
    # is not there must be looked for (the coordinator's decision)
    part "the plain part and the Mac" 3500 \
        $(echo $all $music | tr ' ' '\n' | sort | uniq -u | grep -v '^src/studio\|font8x8')
    part "music" 2240 $music
    part "SDL2" 1000 src/platform/sdl/*
    part "for a 68000" 1200 src/core/*.S
}
exit $over
