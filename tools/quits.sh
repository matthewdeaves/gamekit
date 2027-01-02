#!/bin/sh
# Does Quit end the game, wherever it is? Plays a game's tour on a lone emulated Mac once
# for each picture that it takes, up to there, and types Command-Q: the Finder must be back
# within 10 seconds. Fails with the names of the pages where the game went on.
#
#   MACS=folder tools/quits.sh PROGRAM.bin TOUR.dbg OUT
#
# TOUR.dbg  a script for tools/start-se.sh, with a line screenshot "/out/NAME.png" on each
#           page and card: also on one that waits for an answer, while the game loads,
#           connects, says goodbye. It begins in the Finder: a double click at 471 105 opens
#           the disk, one at 109 108 the game. It never quits by itself. demo/quits.dbg is
#           one; from the game on it goes like this:
#               wait for 10s
#               screenshot "/out/title.png"
#               key space
# ONLY      a pattern for grep: the pages to try, if not all
# JOBS      so many emulators at once, if not 2
# The rest is as in start-se.sh.
set -eu
here=$(dirname "$0")
if [ $# -eq 5 ]; then                   # by itself: one page, `line` of the tour
    program=$1 tour=$2 out=$3/$5 line=$4
    mkdir -p "$out"
    {
        head -n "$line" "$tour"
        printf 'key cmd-q\nexpect text "available" 10s\nexit 0\n'
    } >"$out/quit.dbg"
    "$here/start-se.sh" "$program" "$out/quit.dbg" "$out" >"$out/log" 2>&1 && { echo "$5: ended"; exit 0; }
    echo "$5: FAILED, see $out"
    exit 1
fi
[ $# -eq 3 ] || { sed -n '6,18s/^# \{0,1\}//p' "$0" >&2; exit 2; }
mkdir -p "$3"
pages=$(grep -n '^screenshot ' "$2" | grep -e "${ONLY:-.}" | sed 's#:.*/# #; s#\.png"$##') ||
    { echo "$0: no page in $2" >&2; exit 2; }
echo "$pages" | xargs -L 1 -P "${JOBS:-2}" "$0" "$1" "$2" "$3" ||
    { echo "Quit does not end the game everywhere"; exit 1; }
echo "Quit ends the game on each of $(echo "$pages" | wc -l) pages"
