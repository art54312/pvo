#!/usr/bin/env bash
# Small self-bootstrapping Gradle launcher (keeps the standard ./gradlew interface).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
VERSION="8.10.2"
DIST_ROOT="${GRADLE_USER_HOME:-$HOME/.gradle}/wrapper/dists/gradle-${VERSION}-bin/local"
GRADLE="$DIST_ROOT/gradle-${VERSION}/bin/gradle"
if [[ ! -x "$GRADLE" ]]; then
  mkdir -p "$DIST_ROOT"
  ARCHIVE="$DIST_ROOT/gradle-${VERSION}-bin.zip"
  if [[ ! -s "$ARCHIVE" ]]; then
    if command -v curl >/dev/null 2>&1; then curl --fail --location --retry 3 "https://services.gradle.org/distributions/gradle-${VERSION}-bin.zip" --output "$ARCHIVE"
    else wget -O "$ARCHIVE" "https://services.gradle.org/distributions/gradle-${VERSION}-bin.zip"; fi
  fi
  unzip -q -o "$ARCHIVE" -d "$DIST_ROOT"
fi
exec "$GRADLE" -p "$ROOT" "$@"
