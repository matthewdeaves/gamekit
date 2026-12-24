#!/bin/sh
# Runs a command in a container: this repo at /gamekit, read only, and its
# folder out/ at /gamekit/out; no network, two processors, behind everything
# else on the machine.
#   tools/box.sh pc COMMAND...      Linux, with SDL2, sanitizers, checkers
#   tools/box.sh mac COMMAND...     the toolchain for classic Macs
set -eu
here=$(cd "$(dirname "$0")/.." && pwd)
case "$1" in
pc)  image=home-server/retro-ci:3-council ;;
mac) image=home-server/retro68:1 ;;
*)   echo "pc or mac, not '$1'" >&2; exit 2 ;;
esac
shift
mkdir -p "$here/out"
exec docker run --rm --network none --cpu-shares 64 --cpus 2 \
    --user "$(id -u):$(id -g)" -e HOME=/tmp -w /gamekit \
    -v "$here:/gamekit:ro" -v "$here/out:/gamekit/out" \
    --entrypoint "" "$image" "$@"
