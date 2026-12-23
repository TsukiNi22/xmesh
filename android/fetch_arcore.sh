#!/usr/bin/env bash
#
# Edition:
##  23/12/2026 by Tsukini
#
# File Name:
##  fetch_arcore.sh
#
# File Description:
##  Fetch the ARCore SDK of Google into android/libs/, its checksum verified (needed to build the APK)
#

set -euo pipefail

version="1.58.0"
sum="250533f8e8a3190db715bdb704ae6c757d3fe9dac094690c35351d98ddc4a567"

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
url="https://dl.google.com/dl/android/maven2/com/google/ar/core/$version/core-$version.aar"
target="$root/libs/arcore.aar"

die() { echo "fetch_arcore: $*" >&2; exit 1; }

for tool in curl sha256sum; do
    command -v "$tool" > /dev/null || die "$tool is required"
done

if [[ -f "$target" ]] && echo "$sum  $target" | sha256sum --check --status; then
    echo "fetch_arcore: ARCore $version already there"
    exit 0
fi

mkdir -p "$root/libs"
partial="$(mktemp "$root/libs/arcore.XXXXXX")"
trap 'rm -f "$partial"' EXIT

curl -fsSL --proto '=https' -o "$partial" "$url" || die "not downloaded: $url"
echo "$sum  $partial" | sha256sum --check --status || die "the checksum differs: nothing kept"
mv -f "$partial" "$target"
echo "fetch_arcore: ARCore $version in libs/arcore.aar (terms of Google: https://developers.google.com/ar/develop/terms)"
