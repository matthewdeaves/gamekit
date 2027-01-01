# shellcheck shell=bash disable=SC2034     # most names are for those who read it
# Read by the other scripts here, not run: the game's table, and macfile built.
# Gives GAME_DIR (the folder of the table), HERE, WORK (thrown away at the end), FILES
# (the names of all downloads) and macfile.
#
# The table is a file of the game's, release.conf, in shell:
#   NAME=Ball                      the program, its disks and its downloads
#   CREATOR=BALL                   its creator on a classic Mac
#   REPO=owner/ball                on GitHub
#   BUNDLE_ID=com.example.ball     on Mac OS X
#   ICON=resources/ball.icns
#   DATA="art/sdl sound/sdl"       folders put into the app's Resources, by these names,
#   DATA_FROM=resources            and where in the game they are
#   CLASSIC="se:SE ppc:PPC"        folder of a build : word in the name of its download
#   FLOPPY=SE                      the one that goes on the 800K floppy
#   SLICES="ppc i386 x86_64 arm64" the processors the app is for, in this order
#   NETWORK="Ball plays with others on your network."      why it asks; may be empty
# and these texts, each of which may be left out; @VERSION@ in one becomes the version:
#   README=docs/README.txt         README.txt in the app and beside it in the disk image
#   README_CLASSIC=docs/CLASSIC.txt   "Read Me" on the floppy
#   LICENSE=LICENSE                LICENSE.txt beside README.txt, "License" on the floppy
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

fail() { echo "${0##*/}: $*" >&2; exit 1; }

# What stands at the top of the script that asks, after its first line
usage() { sed -n '2,/^[^#]/{s/^# \{0,1\}//p;}' "$0" >&2; exit 2; }

read_table() { # FILE
  local word
  [ -f "$1" ] || fail "no table $1"
  GAME_DIR="$(cd "$(dirname "$1")" && pwd)"
  DATA='' DATA_FROM=. NETWORK='' README='' README_CLASSIC='' LICENSE=''
  # shellcheck source=/dev/null
  . "$1"
  for word in NAME CREATOR REPO BUNDLE_ID ICON CLASSIC FLOPPY SLICES; do
    [ -n "${!word:-}" ] || fail "$1 does not say $word"
  done
  case "$NAME$CREATOR$REPO$BUNDLE_ID$NETWORK" in *[\<\>\&]*) fail "$1: no < > & in a name" ;; esac
  DMG_NAME="$NAME-Mac-OS-X.dmg"
  CLASSIC_SUMS=SHA256SUMS-classic.txt
  FILES="$DMG_NAME $DMG_NAME.sha256 $CLASSIC_SUMS START_HERE.md $NAME-$FLOPPY-800K.dsk $NAME-$FLOPPY-800K.image"
  for word in $CLASSIC; do FILES="$FILES $NAME-${word#*:}.bin"; done
}

read_version() { # VERSION
  case "$1" in *[!0-9.]* | '') fail "a version is figures and points: $1" ;; esac
  version="$1"
}

text() { # FILE-OF-THE-GAME TO
  sed "s/@VERSION@/$version/g" "$GAME_DIR/$1" >"$2"
  [ -s "$2" ] || fail "nothing in $1"
}

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
"${CC:-cc}" -O1 -o "$WORK/macfile" "$HERE/macfile.c"
macfile() { "$WORK/macfile" "$@"; }
sums() { if command -v sha256sum >/dev/null; then sha256sum "$@"; else shasum -a 256 "$@"; fi; }
