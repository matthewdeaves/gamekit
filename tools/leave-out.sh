#!/bin/sh
# Leaves out one assignment or one call of the program at a time, in a copy, and runs
# the tests. What no test notices is named: a test is missing, or the line is not needed.
# Mull (target `mutants`) changes sums and comparisons, and never does this. The same
# file in several repos, with tools/leaveout.c: change them in all or in none.
#
#   tools/box.sh pc tools/leave-out.sh             every file in tests/leave-out.txt
#   tools/box.sh pc tools/leave-out.sh WORD...     those with a WORD in their names
#
#   tools/box.sh mac tools/leave-out.sh ...        then what no PC compiles, on the
#                                                  simulated 68000
#
# tests/leave-out.txt: a line for each source file, its path and the names of the tests
# (ctest's; the program is test_NAME) that may notice, the quickest first. For the 68000
# tests/leave-out-68000.txt, with the tests of cmake/sim68k.cmake.
# LEAVE_OUT_ARGS: more for the cmake that builds the copy.
# Fails when something lives. A line that must stay though no test can tell has
# `leave-out: why` beside it, or on the line before. What a PC does not compile goes
# into the list out/leave-out.elsewhere; with `mac` those lines alone are tried.
set -eu
cd "$(dirname "$0")/.."
retro=/Retro68-build/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake
if [ -f "$retro" ]; then
    kind=-68000 program='' ending=_elf test=_on_68000 how="-DCMAKE_TOOLCHAIN_FILE=$retro"
else
    # with the sanitizers: what reads where it should not is noticed too
    kind='' program=test_ ending='' test='' how="-DSANITIZE=ON -G Ninja"
fi
list=tests/leave-out$kind.txt
work=$PWD/out/leave-out$kind others=$PWD/out/leave-out.elsewhere
[ -n "$kind" ] || : >"$others"
mkdir -p "$work/tree"
# new dates (m): a run that was stopped may have left an object of a changed file
tar -c --exclude=./out --exclude=./.git . | tar -xm -C "$work/tree"
"$(command -v cc || command -v gcc)" -std=gnu99 -O2 -Wall -o "$work/leaveout" tools/leaveout.c
# shellcheck disable=SC2086
cmake -S "$work/tree" -B "$work/build" $how ${LEAVE_OUT_ARGS:-} >/dev/null
cmake --build "$work/build" >"$work/said" 2>&1 || { tail -20 "$work/said"; exit 2; }     # the tests' data too

builds() {
    for t in $1; do
        cmake --build "$work/build" --target "$program$t$ending" >"$work/said" 2>&1 || return 1
    done
}

# Whether one of the tests fails, or does not even build
noticed() {
    for t in $1; do
        builds "$t" || return 0
        # a line less may be a loop without an end: 20 seconds of the processor
        # shellcheck disable=SC3045     # dash and bash have it
        (ulimit -t 20 && ctest --test-dir "$work/build" -R "^$t$test\$") >"$work/said" 2>&1 || return 0
        grep -q "100% tests passed" "$work/said" || { echo "no test $t$test"; exit 2; }
    done
    return 1
}

wanted() {
    [ $# -gt 1 ] || return 0
    name=$1
    shift
    for word in "$@"; do case $name in *"$word"*) return 0 ;; esac; done
    return 1
}

all=0 lives=0 elsewhere=0
while read -r file tests <&3; do
    case $file in '#'* | '') continue ;; esac
    wanted "$file" "$@" || continue
    if noticed "$tests"; then
        echo "$file: its tests fail, or do not build, as it is:"
        tail -20 "$work/said"
        exit 2
    fi
    cat "$work/tree/$file" >"$work/was.c"       # not the repo's, where work may go on
    "$work/leaveout" "$work/was.c" >"$work/list"
    while read -r number line what <&4; do
        [ -z "$kind" ] || grep -qxF "$file:$line: $what" "$others" || continue
        "$work/leaveout" "$work/was.c" "$number" >"$work/tree/$file"
        all=$((all + 1))
        noticed "$tests" && continue
        "$work/leaveout" "$work/was.c" "$number" 'not here' >"$work/tree/$file"
        if builds "$tests"; then
            elsewhere=$((elsewhere + 1))
            [ -n "$kind" ] || echo "$file:$line: $what" >>"$others"
            continue
        fi
        lives=$((lives + 1))
        echo "$file:$line: $what"
    done 4<"$work/list"
    cat "$work/was.c" >"$work/tree/$file"
    echo "$file: done; so far $all, $lives live"
done 3<"$list"
[ "$all" -gt 0 ] || { echo "no such file in $list"; exit 2; }
echo "left out one by one: $((all - elsewhere)), noticed: $((all - elsewhere - lives)); not built here: $elsewhere"
[ "$lives" -eq 0 ]
