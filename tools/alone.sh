#!/bin/sh
# Runs the command that builds in the folder BUILD, alone, and from the start
# when a library's files are others than the last time: make goes by dates, and
# those of another version may be older than what was built of the one before.
# Halves of two PeerTalks in one program jumped into nowhere on a Mac SE.
# From PeerChess tools/build-classic.sh cbe31be.
#
#   tools/alone.sh BUILD LIBRARY... -- COMMAND...
set -eu
[ $# -ge 4 ] || { sed -n '8s/^# *//p' "$0" >&2; exit 2; }
build=$1
shift
made=$build.made
mkdir -p "$build"
exec 9>"$build.lock"
flock -n 9 || { echo "$build is being built already" >&2; exit 1; }
is=$(while [ "$1" != -- ]; do
    find "$1" -name .git -prune -o -name out -prune -o -type f -exec cksum {} +
    shift
done | LC_ALL=C sort | cksum)
while [ "$1" != -- ]; do
    [ -e "$1" ] || { echo "no $1" >&2; exit 2; }
    is="$is $1"
    shift
done
shift
if [ "$(cat "$made" 2>/dev/null)" != "$is" ]; then
    find "$build" -mindepth 1 -delete
    echo "$is" >"$made"
fi
exec "$@"
