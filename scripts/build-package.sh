#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"
./gradlew --no-daemon clean assembleRelease
APK="app/build/outputs/apk/release/app-release.apk"
test -s "$APK"
if [[ -n "${ANDROID_HOME:-}" && -x "$ANDROID_HOME/build-tools/35.0.0/apksigner" ]]; then
  "$ANDROID_HOME/build-tools/35.0.0/apksigner" verify --verbose "$APK"
fi
cp "$APK" PantsirS1M.apk
zip -qr PantsirS1M_Android.zip . -x '.git/*' '.gradle/*' '*/build/*' 'local.properties' 'PantsirS1M_Android.zip' 'PantsirS1M.sha256'
test -s PantsirS1M.apk
test -s PantsirS1M_Android.zip
printf 'APK: %s\nZIP: %s\n' "$ROOT/PantsirS1M.apk" "$ROOT/PantsirS1M_Android.zip"
