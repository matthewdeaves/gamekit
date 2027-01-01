#!/usr/bin/env bash
# A test of tools/release, all but what needs Apple: a pretended game goes through
# macfile, app.sh and, where there are hfsutils, classic.sh; and what is wrong is refused.
#   tests/release.sh FOLDER        which is made anew
set -euo pipefail
release="$(cd "$(dirname "$0")/../tools/release" && pwd)"
rm -rf "$1"
mkdir -p "$1/game/art/tiles" "$1/builds/se" "$1/builds/ppc"
cd "$1"
"${CC:-cc}" -O1 -o macfile "$release/macfile.c"

trap 'echo "release: line $LINENO of the test" >&2' ERR
die() { echo "release: $*" >&2; exit 1; }
refused() { # WHY COMMAND...: it must fail, and say why
  local why="$1"
  shift
  if "$@" >said 2>&1; then die "not refused: $*"; fi
  grep -q -- "$why" said || die "'$why' is not in: $(cat said)"
}
hex() { od -An -tx1 -j "$2" -N "$3" "$1" | tr -d ' \n'; }     # FILE AT HOW-MANY
nothing() { head -c "$1" /dev/zero; }
change() { printf '%b' "$3" | dd of="$1" bs=1 seek="$2" conv=notrunc 2>/dev/null; }   # FILE AT BYTES

# a MacBinary program: 5 bytes of data, 4 of resources; icon puts its sum right
{ nothing 1; printf '\004Ball'; nothing 59; printf 'APPLBALL\001'; nothing 9
  printf '\000\000\000\005\000\000\000\004'; nothing 31; printf '\201\201'; nothing 4
  printf 'hello'; nothing 123; printf 'rsrc'; nothing 124; } >raw.bin
[ "$(wc -c <raw.bin)" -eq 384 ] || die "the pretended program is $(wc -c <raw.bin) bytes"
refused 'damaged head' ./macfile program raw.bin BALL
./macfile icon raw.bin good.bin
./macfile program good.bin BALL
./macfile same raw.bin good.bin
[ "$(hex good.bin 73 1)" = 20 ] || die 'icon did not set the flag'
[ "$(hex good.bin 124 2)" = e7fd ] || die "another CRC than Python's crc_hqx: $(hex good.bin 124 2)"
refused 'not a program' ./macfile program good.bin BELL
for fault in '128 J data' '256 R resources' '65 B type'; do
  read -r at byte what <<<"$fault"
  cp good.bin bad.bin
  change bad.bin "$at" "$byte"
  refused "other $what\|another $what" ./macfile same good.bin bad.bin
done
head -c 258 good.bin >bad.bin
refused 'cut short' ./macfile program bad.bin BALL

# programs for Mac OS X, as far as their heads go: PowerPC is big-endian
slice() { { printf '%b' "$2"; nothing 5000; printf '%s' "$1"; } >"$1"; }
slice ppc '\0376\0355\0372\0316\0000\0000\0000\0022\0000\0000\0000\0011'
slice i386 '\0316\0372\0355\0376\0007\0000\0000\0000\0003\0000\0000\0000'
slice x86_64 '\0317\0372\0355\0376\0007\0000\0000\0001\0003\0000\0000\0000'
slice arm64 '\0317\0372\0355\0376\0014\0000\0000\0001\0000\0000\0000\0000'
slice vax '\0376\0355\0372\0316\0000\0000\0000\0001\0000\0000\0000\0000'
./macfile fuse two arm64 ppc
./macfile fuse four x86_64 two i386
[ "$(./macfile list four | xargs)" = 'ppc i386 x86_64 arm64' ] || die "four: $(./macfile list four | xargs)"
at() { od -An -tu1 -j "$1" -N 4 four | awk 'NF { print (($1 * 256 + $2) * 256 + $3) * 256 + $4 }'; }
looked=0
for i in 0 1 2 3; do            # each as it was, on a page of its own
  name="$(./macfile list four | sed -n "$((i + 1))p")"
  from="$(at $((16 + 20 * i)))" size="$(at $((20 + 20 * i)))"
  page=4096
  [ "$name" != arm64 ] || page=16384
  [ $((from % page)) -eq 0 ] || die "$name begins at $from"
  head -c $((from + size)) four | tail -c "$size" | cmp - "$name"
  looked=$((looked + 1))
done
[ "$looked" -eq 4 ] || die "only $looked slices were looked at"
refused 'two slices' ./macfile fuse x two ppc
refused 'unknown processor' ./macfile fuse x vax ppc
refused 'not a program' ./macfile list good.bin
head -c 9000 four >short
refused 'cut short' ./macfile list short
refused 'cannot be read' ./macfile list nowhere
refused 'icon, program' ./macfile fuse x

# the app
echo picture >game/art/tiles/one.bmp
echo icon >game/ball.icns
echo 'Put Ball on a disk.' >game/START_HERE.md
cat >game/release.conf <<'T'
NAME=Ball CREATOR=BALL REPO=someone/ball BUNDLE_ID=com.example.ball
ICON=ball.icns DATA=tiles DATA_FROM=art
CLASSIC="se:SE ppc:PPC" FLOPPY=SE SLICES="ppc i386 x86_64 arm64"
NETWORK="Ball plays with others."
README=new.txt README_CLASSIC=old.txt LICENSE=terms
T
echo 'Ball @VERSION@ for new Macs' >game/new.txt
printf 'Ball @VERSION@\nfor old Macs\n' >game/old.txt
echo 'Do as you like.' >game/terms
"$release/app.sh" game/release.conf 1.2.3 out four >/dev/null
cmp four out/Ball.app/Contents/MacOS/Ball
cmp game/art/tiles/one.bmp out/Ball.app/Contents/Resources/tiles/one.bmp
cmp game/ball.icns out/Ball.app/Contents/Resources/Ball.icns
[ "$(cat out/Ball.app/Contents/Resources/README.txt)" = 'Ball 1.2.3 for new Macs' ] ||
  die 'another README in the app'
cmp game/terms out/Ball.app/Contents/Resources/LICENSE.txt
for word in com.example.ball 1.2.3 BALL 'Ball plays with others.'; do
  grep -qF "<string>$word</string>" out/Ball.app/Contents/Info.plist || die "no $word in Info.plist"
done
if command -v plutil >/dev/null; then plutil -lint -s out/Ball.app/Contents/Info.plist; fi
refused "it is for 'ppc arm64'" "$release/app.sh" game/release.conf 1.2.3 out two
PART=1 "$release/app.sh" game/release.conf 1.2.3 out two >/dev/null
refused 'figures and points' "$release/app.sh" game/release.conf v1 out four
grep -v '^ICON' game/release.conf >game/less.conf
refused 'does not say ICON' "$release/app.sh" game/less.conf 1.2.3 out four
grep -v '^README' game/release.conf >game/bare.conf
"$release/app.sh" game/bare.conf 1.2.3 out four >/dev/null
[ ! -e out/Ball.app/Contents/Resources/README.txt ] || die 'a README nobody gave'
mv game/terms .
refused 'terms' "$release/app.sh" game/release.conf 1.2.3 out four
mv terms game/
mv game/art/tiles/one.bmp .
refused 'nothing in art/tiles' "$release/app.sh" game/release.conf 1.2.3 out four

# the disks
cp raw.bin builds/se/Ball.bin
cp raw.bin builds/ppc/Ball.bin
if command -v hformat >/dev/null; then
  "$release/classic.sh" game/release.conf 1.2.3 builds classic >/dev/null
  cmp good.bin classic/Ball-PPC.bin
  cmp game/START_HERE.md classic/START_HERE.md
  [ "$(wc -l <classic/SHA256SUMS-classic.txt)" -eq 5 ] || die 'not five sums'
  cp classic/Ball-SE-800K.dsk disk
  (
    export HOME="$PWD"          # hfsutils keeps the name of the mounted disk there
    hmount disk >/dev/null
    hls -l >listed
    hcopy -r ':Read Me' readme
    humount
  )
  [ "$(tr '\r' '|' <readme)" = 'Ball 1.2.3|for old Macs|' ] || die "on the floppy: $(cat readme)"
  [ "$(grep -c 'TEXT/ttxt' listed)" -eq 2 ] || die "not two texts: $(cat listed)"
  "$release/classic.sh" game/bare.conf 1.2.3 builds bare >/dev/null
  refused 'figures and points' "$release/classic.sh" game/release.conf v1 builds classic
  ./macfile floppy disk classic/Ball-SE-800K.image
else
  echo 'no hfsutils: the disks are made up'
  { nothing 1024; printf BD; nothing 818174; } >disk
  ./macfile diskcopy disk image Ball
  ./macfile floppy disk image
fi
{ nothing 1024; printf 'BD\001\002\003'; nothing 818171; } >disk
./macfile diskcopy disk image Ball
[ "$(hex image 80 4)" = 01220100 ] || die 'not an 800K disk of a Macintosh'
[ "$(hex image 72 4)" = 00005048 ] || die "another sum of the disk: $(hex image 72 4)"
cp image bad
change bad 73 z
refused 'damaged head' ./macfile floppy disk bad
cp image bad
change bad 5000 z
refused 'another disk' ./macfile floppy disk bad
cp disk starts
change starts 0 LK
./macfile diskcopy starts image Ball
refused 'boot blocks' ./macfile floppy starts image
refused 'not 800K' ./macfile diskcopy good.bin x Ball
refused 'no name' ./macfile diskcopy disk x 'A name that is too long for a disk'
echo 'release: all as it should be'
