#!/usr/bin/env bash
# check.sh: the tests of the plain Java of the application (guide, walk, pictures, capture file, preview) on this computer, no Android SDK needed
set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
for tool in javac java; do
    command -v "$tool" > /dev/null || { echo "check: $tool is required" >&2; exit 1; }
done

out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
sources="$root/src/io/github/tsukini22/xmesh"
javac -encoding UTF-8 -d "$out" "$sources/Guide.java" "$sources/Walk.java" "$sources/Yuv.java" "$sources/XcapWriter.java" \
    "$sources/Preview.java" "$root/check/GuideCheck.java" "$root/check/PreviewCheck.java"
java -cp "$out" io.github.tsukini22.xmesh.GuideCheck
java -cp "$out" io.github.tsukini22.xmesh.PreviewCheck
