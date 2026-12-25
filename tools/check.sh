#!/bin/sh
# Everything that must pass before a commit, in containers:
#   tools/check.sh [pc] [sanitize] [68k] [ppc]        default: all
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
chain=/Retro68-build/toolchain
[ $# -gt 0 ] || set -- pc sanitize 68k ppc

# box, folder, options for CMake
build() {
    box=$1 dir=out/$2
    shift 2
    # shellcheck disable=SC2016     # for the shell in the box
    "$here/tools/box.sh" "$box" sh -ec '
        dir=$1
        shift
        mkdir -p "$dir"
        { cmake -S . -B "$dir" "$@" && cmake --build "$dir" -j2; } >"$dir/log" 2>&1 ||
            { grep -vE "^(\[|--)" "$dir/log"; exit 1; }
        ctest --test-dir "$dir" --output-on-failure >"$dir/tests" ||
            { cat "$dir/tests"; exit 1; }
        grep "tests passed" "$dir/tests" || echo built' sh "$dir" "$@"
}

for what in "$@"; do
    echo "== $what"
    case "$what" in
    pc)       build pc pc ;;
    sanitize) build pc sanitize -DSANITIZE=ON ;;
    68k) build mac 68k -DCMAKE_TOOLCHAIN_FILE=$chain/m68k-apple-macos/cmake/retro68.toolchain.cmake ;;
    ppc) build mac ppc -DCMAKE_TOOLCHAIN_FILE=$chain/powerpc-apple-macos/cmake/retroppc.toolchain.cmake ;;
    *)   echo "unknown: $what" >&2; exit 2 ;;
    esac
done
