#!/bin/sh
# tools/mac_release.sh IN.zip OUT.zip: signs the Mac app (from tools/mac.sh) with the Developer ID on this Mac, has Apple notarize it, and
# zips it again under the same name the site links to. The key never leaves this Mac. Publishes nothing.
# Needs ~/.appstoreconnect/devid (devid.p12 and its .pass) and `asc` signed in.
set -e
[ -f "$1" ] && [ -n "$2" ] || { echo "usage: tools/mac_release.sh IN.zip OUT.zip" >&2; exit 1; }
CERT=${DEVID_DIR:-$HOME/.appstoreconnect/devid}
WORK=$(mktemp -d); KC=""; ID=""; KP=$(uuidgen)
BEFORE=$(security list-keychains -d user | tr -d '" ')
# shellcheck disable=SC2086 # one path per word
cleanup() { security list-keychains -d user -s $BEFORE; [ -z "$KC" ] || security delete-keychain "$KC" 2>/dev/null || true; rm -rf "${WORK:?}"; }
trap cleanup EXIT; trap 'exit 130' INT TERM

ditto -x -k "$1" "$WORK/in"
APP=$(find "$WORK/in" -maxdepth 2 -name "*.app" | head -1)
[ -n "$APP" ] || { echo "no app in $1" >&2; exit 1; }
BIN="$APP/Contents/MacOS/$(defaults read "$APP/Contents/Info.plist" CFBundleExecutable)"
[ "$(lipo -archs "$BIN" | tr ' ' '\n' | sort | xargs)" = "arm64 x86_64" ] || { echo "not a universal build" >&2; exit 1; }

# On macOS 13 more than half of new keychains can't find Apple's chain, and a bad one stays bad: try each on a small file.
n=0
until [ -n "$ID" ] && cp /bin/ls "$WORK/try" && codesign --force -s "$ID" "$WORK/try" 2>/dev/null; do
  n=$((n + 1)); [ $n -le 15 ] || { echo "codesign can't use the certificate" >&2; exit 1; }
  [ $n = 1 ] || sleep 15
  # shellcheck disable=SC2086
  security list-keychains -d user -s $BEFORE; [ -z "$KC" ] || security delete-keychain "$KC" 2>/dev/null || true
  KC="$WORK/sign$n.keychain-db"
  security create-keychain -p "$KP" "$KC"; security unlock-keychain -p "$KP" "$KC"; security set-keychain-settings "$KC"
  security import "$CERT/devid.p12" -k "$KC" -P "$(cat "$CERT/devid.p12.pass")" -T /usr/bin/codesign >/dev/null
  security set-key-partition-list -S apple-tool:,apple: -s -k "$KP" "$KC" >/dev/null
  # shellcheck disable=SC2086
  security list-keychains -d user -s "$KC" $BEFORE
  [ ! -f "$CERT/g2.pem" ] || security verify-cert -c "$CERT/devid.pem" -c "$CERT/g2.pem" -p codeSign >/dev/null 2>&1 || true
  ID=$(security find-identity -v -p codesigning "$KC" | awk '/Developer ID Application/ {print $2; exit}')
done
echo "keychain ready after $n"

codesign --force --options runtime --timestamp -s "$ID" "$APP"
codesign --verify --deep --strict "$APP"
ditto -c -k --keepParent "$APP" "$WORK/send.zip"
asc notarization submit --file "$WORK/send.zip" --wait --output json | tee "$WORK/notary.json"
grep -q Accepted "$WORK/notary.json" || { echo "Apple did not accept it" >&2; exit 1; }
xcrun stapler staple -q "$APP"
spctl -a -t exec -vv "$APP"
rm -f "$2"; ditto -c -k --keepParent "$APP" "$2"
echo "ready: $2"
