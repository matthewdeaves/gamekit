#!/usr/bin/env bash
# The downloads for classic Macs. From FuseBots' make-classic-disks.sh. Needs hfsutils.
#
#   tools/release/classic.sh GAME/release.conf VERSION BUILDS OUT
#
# BUILDS/<folder>/NAME.bin for each build in the table's CLASSIC gives in OUT:
#   NAME-SE.bin and so on       the programs, as MacBinary
#   NAME-SE-800K.dsk, .image    one of them on a floppy: raw, and for Disk Copy 4.2
#   START_HERE.md               the game's, which says what to do with them
# The floppy holds the game and its texts and does not start up a Mac: nothing of Apple's
# is in it.
set -euo pipefail
# shellcheck source=tools/release/common.sh
. "$(dirname "$0")/common.sh"
[ $# -eq 4 ] || usage
read_table "$1"
read_version "$2"
builds="$(cd "$3" && pwd)"
mkdir -p "$4"
out="$(cd "$4" && pwd)"

for pair in $CLASSIC; do
  program="$out/$NAME-${pair#*:}.bin"
  macfile icon "$builds/${pair%%:*}/$NAME.bin" "$program"
  macfile program "$program" "$CREATOR"
done

export HOME="$WORK"             # hfsutils keeps the name of the mounted disk there
put_text() { # FILE-OF-THE-GAME NAME: for TeachText or SimpleText, lines ended as a Mac does
  text "$1" "$WORK/text"
  hcopy -t "$WORK/text" ":$2"
  hattrib -t TEXT -c ttxt ":$2"
  hcopy -t ":$2" "$WORK/back.txt"
  cmp "$WORK/text" "$WORK/back.txt"
}

disk="$out/$NAME-$FLOPPY-800K.dsk"
rm -f "$disk"
dd if=/dev/zero of="$disk" bs=1024 count=800 2>/dev/null
hformat -l "$NAME" "$disk" >/dev/null
hmount "$disk" >/dev/null
hcopy -m "$out/$NAME-$FLOPPY.bin" ":$NAME"
hcopy -m ":$NAME" "$WORK/back.bin"
if [ -n "$README_CLASSIC" ]; then put_text "$README_CLASSIC" 'Read Me'; fi
if [ -n "$LICENSE" ]; then put_text "$LICENSE" License; fi
humount
macfile same "$out/$NAME-$FLOPPY.bin" "$WORK/back.bin"
macfile diskcopy "$disk" "${disk%.dsk}.image" "$NAME"
macfile floppy "$disk" "${disk%.dsk}.image"

cp "$GAME_DIR/START_HERE.md" "$out/"
cd "$out"
rm -f "$CLASSIC_SUMS"
sums START_HERE.md "$NAME"-*.bin "$NAME"-*.dsk "$NAME"-*.image >"$WORK/sums"
mv "$WORK/sums" "$CLASSIC_SUMS"
cat "$CLASSIC_SUMS"
