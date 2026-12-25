#!/bin/sh
# Runs a command in a container: this repo at /game (GameKit's own at /gamekit), read
# only, and its folder out/ inside it; our libraries at /gamekit, /peertalk and /clog,
# as far as they are there; no network, two processors, behind everything else on the
# machine. The same file in several repos: change it in all or in none.
#   tools/box.sh pc COMMAND...      Linux, with SDL2, sanitizers, checkers
#   tools/box.sh mac COMMAND...     the toolchain for classic Macs
# GAMEKIT_DIR, PEERTALK_DIR, CLOG_DIR: their folders (default: beside this one).
# OUT_DIR: what is out/ inside, on a roomier disk.
# GAMEKIT_PC_IMAGE, GAMEKIT_MAC_IMAGE: other images.
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
case "${1:-}" in
pc)  image=${GAMEKIT_PC_IMAGE:-home-server/retro-ci:3-council} ;;
mac) image=${GAMEKIT_MAC_IMAGE:-home-server/retro68:1} ;;
*)   echo "pc or mac, not '${1:-}'" >&2; exit 2 ;;
esac
shift
out=${OUT_DIR:-$here/out}
mkdir -p "$out" "$here/out"

at=/game
set -- "$image" "$@"
if [ -f "$here/src/core/gk_pic.h" ]; then
    at=/gamekit
else
    # What the libraries are now, as one word. A game whose CMakeLists.txt makes it a
    # definition builds all anew when it changes: by dates alone half of a build could
    # stay another GameKit's, whose files may be older.
    now=
    for lib in "gamekit ${GAMEKIT_DIR:-$here/../gamekit}" "peertalk ${PEERTALK_DIR:-$here/../peertalk}" \
        "clog ${CLOG_DIR:-$here/../clog}"; do
        dir=$(cd "${lib#* }" 2>/dev/null && pwd) || { echo "no ${lib%% *} in ${lib#* }" >&2; continue; }
        set -- -v "$dir:/${lib%% *}:ro" "$@"
        now=$now$(find "$dir/src" "$dir/include" "$dir/cmake" "$dir/CMakeLists.txt" -type f 2>/dev/null |
            LC_ALL=C sort | tr '\n' '\0' | xargs -0 cat | cksum | tr ' ' _)_
    done
    [ "$now" = "$(cat "$out/libraries" 2>/dev/null)" ] || echo "$now" >"$out/libraries"
fi
exec docker run --rm --network none --cpu-shares 64 --cpus 2 \
    --user "$(id -u):$(id -g)" -e HOME=/tmp -w "$at" ${MUTANTS_SINCE:+-e "MUTANTS_SINCE=$MUTANTS_SINCE"} \
    -e GAMEKIT_DIR=/gamekit -e PEERTALK_DIR=/peertalk -e CLOG_DIR=/clog \
    -v "$here:$at:ro" -v "$out:$at/out" --entrypoint "" "$@"
