#!/bin/sh
# Runs a PowerPC program on a lone emulated Mac with OS 9, without a network, as a
# script says. Fails when the disk or the program does not open, or when the files that
# only the program writes are not on the system's disk afterwards. Takes ten minutes, most
# of them until the desktop is at rest; look at the pictures. After Chess Barons.
#
#   MACS=folder tools/start-os9.sh PROGRAM.bin SCRIPT OUT [FILE...]
#
# MACS     has a system disk os9.qcow2 and fw/qemu_vga.ndrv: Apple's, so not here
# SCRIPT   a line each: `shot NAME`, `wait SECONDS`, or what macvm.py knows: `key ret`,
#          `key cmd-q`, `type Ann`, `click 100 200`. It begins when the program is open
# OUT      gets the pictures, NAME.png, and `said`
# FILE     a name, as "Chess Barons Settings", that the system's disk must have afterwards;
#          the program's own disk is a CD, and takes nothing
# MAC_IMAGE a container with QEMU, hfsutils and /opt/mac-vms/macvm.py, which boots that
#          disk and moves its mouse: the default is ours and not public
set -eu
[ $# -ge 3 ] || { sed -n '7,17s/^# \{0,1\}//p' "$0" >&2; exit 2; }
here=$(cd "$(dirname "$0")" && pwd)
macs=$(cd "${MACS:?a folder with os9.qcow2 and fw}" && pwd)
[ -f "$macs/os9.qcow2" ] || { echo "$0: no os9.qcow2 in $macs" >&2; exit 2; }
mkdir -p "$3"
out=$(cd "$3" && pwd)
cp "$1" "$out/program.bin"
cp "$2" "$out/script"
shift 3
if docker run --rm --network none --cpu-shares 64 --cpus 2 --memory 2g \
    --user "$(id -u):$(id -g)" -e HOME=/tmp -v "$macs:/data/pristine:ro" \
    --tmpfs /data/work:exec,mode=1777 -v "$here/start-os9-inside.sh:/inside.sh:ro" -v "$out:/out" -w /out \
    --entrypoint sh "${MAC_IMAGE:-home-server/mac-vms:1}" -eu /inside.sh "$@"; then
    echo "on OS 9: ok"
else
    echo "on OS 9: FAILED, see $out"
    exit 1
fi
