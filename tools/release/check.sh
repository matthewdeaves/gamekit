#!/usr/bin/env bash
# Every file of a release, looked at. On a current Mac; on the draft, and once more when
# it is public. From FuseBots' check-release.sh.
#
#   tools/release/check.sh GAME/release.conf TAG           as it is on GitHub
#   tools/release/check.sh GAME/release.conf TAG FOLDER    the same files, on this Mac
#
# The links in the game's README.md and docs/releases/TAG.md must lead to these files.
set -uo pipefail
# shellcheck source=tools/release/common.sh
. "$(dirname "$0")/common.sh"
[ $# -ge 2 ] || usage
read_table "$1"
tag="$2"
mount="$WORK/mount"
trap 'hdiutil detach -quiet "$mount" 2>/dev/null; rm -rf "$WORK"' EXIT
wrong=0
bad() { echo "WRONG $*"; wrong=1; }
check() { # WHAT COMMAND...
  local what="$1"
  shift
  if "$@" >"$WORK/said" 2>&1; then echo "ok    $what"; else bad "$what"; sed 's/^/        /' "$WORK/said" | head -5; fi
}

public=false
if [ $# -ge 3 ]; then
  dir="$(cd "$3" && pwd)" || exit 1
else
  dir="$WORK/files"
  gh release download "$tag" -R "$REPO" -D "$dir" || exit 1
  [ "$(gh release view "$tag" -R "$REPO" --json isDraft --jq .isDraft)" = false ] && public=true
fi

for name in $FILES; do check "$name is there" test -s "$dir/$name"; done
links="$(grep -ohE "github\.com/$REPO/releases/(latest/download|download/[^/)\"]+)/[^)\" ]+" \
  "$GAME_DIR/README.md" "$GAME_DIR/docs/releases/$tag.md" | sed 's#.*/releases/#releases/#' | sort -u)"
[ -n "$links" ] || bad "the README and docs/releases/$tag.md link to no download"
for link in $links; do
  case "$link" in
    releases/latest/* | releases/download/"$tag"/*) ;;
    *) bad "$link is another version" ;;
  esac
  check "$link is in the release" test -s "$dir/${link##*/}"
  # for somebody without an account, and the same bytes
  if $public; then
    check "$link can be had" curl -fsSL -o "$WORK/got" "https://github.com/$REPO/$link"
    check "$link gives the file" cmp "$WORK/got" "$dir/${link##*/}"
  fi
done
cd "$dir" || exit 1
for name in "$CLASSIC_SUMS" "$DMG_NAME.sha256"; do check "the sums in $name" shasum -a 256 -c "$name"; done

app="$mount/$NAME.app"
mkdir "$mount"
check "Apple knows the disk image" xcrun stapler validate "$DMG_NAME"
check "a Mac opens the disk image" spctl --assess --type open --context context:primary-signature "$DMG_NAME"
check "it can be mounted" hdiutil attach -quiet -nobrowse -readonly -mountpoint "$mount" "$DMG_NAME"
check "Apple knows the app" xcrun stapler validate "$app"
check "a Mac opens the app" spctl --assess --type execute "$app"
check "the app's signature covers every part" codesign --verify --strict --all-architectures "$app"
is="$(macfile list "$app/Contents/MacOS/$NAME" | xargs)"
check "the app is for $SLICES (it is for $is)" test "$is" = "$SLICES"
is="$(plutil -extract CFBundleShortVersionString raw "$app/Contents/Info.plist")"
check "the app says it is ${tag#v} (it says $is)" test "$is" = "${tag#v}"
for name in ${README:+README.txt} ${LICENSE:+LICENSE.txt}; do
  check "$name is beside the app" cmp "$app/Contents/Resources/$name" "$mount/$name"
done

for pair in $CLASSIC; do
  check "$NAME-${pair#*:}.bin is a program" macfile program "$NAME-${pair#*:}.bin" "$CREATOR"
done
check "the floppy is whole, and both forms alike" \
  macfile floppy "$NAME-$FLOPPY-800K.dsk" "$NAME-$FLOPPY-800K.image"

[ "$wrong" = 0 ] && echo "ALL GOOD" || echo "PROBLEMS FOUND"
exit "$wrong"
