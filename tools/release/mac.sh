#!/usr/bin/env bash
# The download for Mac OS X: the app signed, known to Apple, in a disk image that is so
# too and that 10.3.9 and later open. From FuseBots' release-mac.sh and make-dmg.sh.
# Runs on a current Mac only.
#
#   tools/release/mac.sh GAME/release.conf VERSION OUT PROGRAM...    gives OUT/NAME-Mac-OS-X.dmg
#
# env: SIGN_ID         the "Developer ID Application: ..." of the keychain
#      NOTARY_PROFILE  a profile kept by: xcrun notarytool store-credentials
#      PRECHECK        a command, run on the image before Apple gets it; may be left out
set -euo pipefail
# shellcheck source=tools/release/common.sh
. "$(dirname "$0")/common.sh"
[ $# -ge 4 ] || usage
: "${SIGN_ID:?set SIGN_ID}" "${NOTARY_PROFILE:?set NOTARY_PROFILE}"
read_table "$1"
"$HERE/app.sh" "$@"
out="$(cd "$3" && pwd)"
app="$out/$NAME.app"
dmg="$out/$DMG_NAME"

notarise() { # FILE: Apple's answer stays beside it
  xcrun notarytool submit "$1" --keychain-profile "$NOTARY_PROFILE" --wait \
    --output-format json >"$1.notary.json" || true
  [ "$(plutil -extract status raw "$1.notary.json" 2>/dev/null)" = Accepted ] ||
    fail "Apple did not accept ${1##*/}: see $1.notary.json and xcrun notarytool log"
  echo "Apple accepted ${1##*/}"
}

xattr -cr "$app"
codesign --force --sign "$SIGN_ID" --options runtime --timestamp "$app"
codesign --verify --strict --all-architectures "$app"
[ "$(macfile list "$app/Contents/MacOS/$NAME" | xargs)" = "$SLICES" ] ||
  fail "signing dropped a processor"

# The app gets its own ticket, so that it opens without a network once copied out
ditto -c -k --keepParent "$app" "$WORK/$NAME.zip"
notarise "$WORK/$NAME.zip"
xcrun stapler staple -q "$app"

# Its owner may write, or a copy on a disk could not be replaced without a password
mkdir "$WORK/image"
cp -R "$app" "$WORK/image/"
if [ -n "$README" ]; then cp "$app/Contents/Resources/README.txt" "$WORK/image/"; fi
if [ -n "$LICENSE" ]; then cp "$app/Contents/Resources/LICENSE.txt" "$WORK/image/"; fi
ln -s /Applications "$WORK/image/Applications"
chmod -R u+rwX,go+rX,go-w "$WORK/image"/*.*
rm -f "$dmg"
hdiutil create -quiet -fs HFS+ -layout SPUD -format UDZO -volname "$NAME" \
  -srcfolder "$WORK/image" "$dmg"
codesign --force --sign "$SIGN_ID" --timestamp "$dmg"
if [ -n "${PRECHECK:-}" ]; then $PRECHECK "$dmg"; fi
notarise "$dmg"
xcrun stapler staple -q "$dmg"
cd "$out"
sums "$DMG_NAME" | tee "$DMG_NAME.sha256"
