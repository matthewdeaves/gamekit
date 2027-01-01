#!/usr/bin/env bash
# One Mac OS X app from a program for each processor, not signed. From FuseBots'
# make-app.sh. Runs on Linux and on any Mac.
#
#   tools/release/app.sh GAME/release.conf VERSION OUT PROGRAM...     gives OUT/NAME.app
#
# env: MIN   the oldest system it opens on, default 10.3.9
#      PART  1: it may be for fewer processors than the table says, to try it out
set -euo pipefail
# shellcheck source=tools/release/common.sh
. "$(dirname "$0")/common.sh"
[ $# -ge 4 ] || usage
read_table "$1"
read_version "$2"
mkdir -p "$3"
app="$(cd "$3" && pwd)/$NAME.app"
shift 3

rm -rf "$app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
macfile fuse "$app/Contents/MacOS/$NAME" "$@"
chmod 755 "$app/Contents/MacOS/$NAME"
is="$(macfile list "$app/Contents/MacOS/$NAME" | xargs)"
[ "$is" = "$SLICES" ] || [ "${PART:-0}" = 1 ] || fail "it is for '$is', not '$SLICES'"

cp "$GAME_DIR/$ICON" "$app/Contents/Resources/$NAME.icns"
for folder in $DATA; do
  [ -n "$(ls "$GAME_DIR/$DATA_FROM/$folder")" ] || fail "nothing in $DATA_FROM/$folder"
  mkdir -p "$app/Contents/Resources/$folder"
  cp -R "$GAME_DIR/$DATA_FROM/$folder/." "$app/Contents/Resources/$folder/"
done
if [ -n "$README" ]; then text "$README" "$app/Contents/Resources/README.txt"; fi
if [ -n "$LICENSE" ]; then text "$LICENSE" "$app/Contents/Resources/LICENSE.txt"; fi

key() { printf '    <key>%s</key>\n    <string>%s</string>\n' "$1" "$2"; }
{
  cat <<'TOP'
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN"
  "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
TOP
  key CFBundleName "$NAME"
  key CFBundleDisplayName "$NAME"
  key CFBundleExecutable "$NAME"
  key CFBundleIconFile "$NAME"
  key CFBundleIdentifier "$BUNDLE_ID"
  key CFBundleInfoDictionaryVersion 6.0
  key CFBundlePackageType APPL
  key CFBundleSignature "$CREATOR"
  key CFBundleVersion "$version"
  key CFBundleShortVersionString "$version"
  key LSMinimumSystemVersion "${MIN:-10.3.9}"
  key NSPrincipalClass NSApplication
  if [ -n "$NETWORK" ]; then key NSLocalNetworkUsageDescription "$NETWORK"; fi
  printf '    <key>NSHighResolutionCapable</key>\n    <true/>\n</dict>\n</plist>\n'
} >"$app/Contents/Info.plist"
printf 'APPL%s' "$CREATOR" >"$app/Contents/PkgInfo"
echo "$app: $is"
