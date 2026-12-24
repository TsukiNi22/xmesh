#!/usr/bin/env bash
#
# Edition:
##  24/12/2026 by Tsukini
#
# File Name:
##  bundle_windows.sh
#
# File Description:
##  Cross compile xmesh.exe (MinGW-w64), pack it with every dll it needs (stripped): dist/xmesh-windows-x64.zip,
##  and with --installer the setup: dist/xmesh-windows-x64-setup.exe (NSIS, LZMA)
#
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SYSROOT="${MINGW_SYSROOT:-/usr/x86_64-w64-mingw32/sys-root/mingw}"
BUILD="$ROOT/build-win"
DIST="$ROOT/dist/xmesh-windows-x64"
ZIP="$ROOT/dist/xmesh-windows-x64.zip"
SETUP="$ROOT/dist/xmesh-windows-x64-setup.exe"
UNINSTALL_LIST="$ROOT/dist/xmesh-uninstall.nsh" # beside the bundle, not in it
OBJDUMP="${OBJDUMP:-x86_64-w64-mingw32-objdump}"
STRIP="${STRIP:-x86_64-w64-mingw32-strip}"
MAKENSIS="${MAKENSIS:-makensis}" # (mingw32-nsis)
BUILD_EXE=1
INSTALLER=0
EXTRAS=()

usage() {
    echo "Usage: scripts/bundle_windows.sh [--no-build] [--installer] [<file>...]"
    echo "  --no-build   pack the xmesh.exe already built at the root (the CI builds it with the packages)"
    echo "  --installer  also build the setup (NSIS: mingw32-nsis, MAKENSIS=<command> for another makensis)"
    echo "  <file>       added beside the program (the CI gives install.ps1 of libx)"
    exit 1
}

for arg in "$@"; do
    case "$arg" in
        --no-build) BUILD_EXE=0 ;;
        --installer) INSTALLER=1 ;;
        -h|--help) usage ;;
        -*) echo "Error: unknown argument '$arg'" >&2; usage ;;
        *) EXTRAS+=("$arg") ;;
    esac
done

die() { echo "bundle_windows: $*" >&2; exit 1; }
[[ -d "$SYSROOT/bin" ]] || die "MinGW sysroot not found ($SYSROOT)"
QT_PLUGINS="$SYSROOT/lib/qt6/plugins"
[[ -f "$QT_PLUGINS/platforms/qwindows.dll" ]] || die "Qt 6 for MinGW missing (mingw64-qt6-qtbase)"
command -v "$OBJDUMP" > /dev/null || die "$OBJDUMP missing (mingw64-binutils)"
command -v zip > /dev/null || die "zip missing"
command -v "$STRIP" > /dev/null || die "$STRIP missing (mingw64-binutils)"
command -v rpm > /dev/null || die "rpm missing (licences of the shipped dlls)"
for extra in "${EXTRAS[@]}"; do
    [[ -f "$extra" ]] || die "no such file: $extra"
done
if [[ "$INSTALLER" -eq 1 ]]; then
    command -v "${MAKENSIS%% *}" > /dev/null || die "makensis missing (mingw32-nsis)"
fi

# Build
if [[ "$BUILD_EXE" -eq 1 ]]; then
    cmake -S "$ROOT" -B "$BUILD" -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/toolchain/mingw-w64.cmake" -DCMAKE_BUILD_TYPE=Optimized
    cmake --build "$BUILD" --target xmesh --parallel "$(nproc)"
fi
[[ -f "$ROOT/xmesh.exe" ]] || die "xmesh.exe not built"

# The exe and the Qt plugins it loads at run time (not imported: named here)
rm -rf "$DIST"
mkdir -p "$DIST"
cp "$ROOT/xmesh.exe" "$DIST/"
for plugin in platforms/qwindows tls/qopensslbackend styles/qmodernwindowsstyle imageformats/qjpeg imageformats/qsvg iconengines/qsvgicon; do
    [[ -f "$QT_PLUGINS/$plugin.dll" ]] || die "Qt plugin missing: $plugin.dll"
    mkdir -p "$DIST/$(dirname "$plugin")"
    cp "$QT_PLUGINS/$plugin.dll" "$DIST/$plugin.dll"
done
# OpenSSL is loaded at run time by the tls plugin
cp "$SYSROOT"/bin/libssl-*.dll "$SYSROOT"/bin/libcrypto-*.dll "$DIST/"

# A dll of Windows has an import library of the toolchain (lib<name>.a) and no file in the sysroot
windows_dll() {
    local name="${1,,}"
    [[ "$name" == api-ms-win-* || "$name" == ext-ms-* || -f "$SYSROOT/lib/lib${name%.*}.a" ]]
}

# Every dll they import, recursively, from the sysroot: one found nowhere stops the bundle
declare -A seen=()
queue=("$DIST/xmesh.exe" "$DIST"/*.dll "$DIST"/*/*.dll)
while [[ ${#queue[@]} -gt 0 ]]; do
    file="${queue[0]}"
    queue=("${queue[@]:1}")
    imports="$("$OBJDUMP" -p "$file" | sed -n 's/^\s*DLL Name: //p')"
    for dll in $imports; do
        [[ -n "${seen[$dll]:-}" ]] && continue
        seen[$dll]=1
        if [[ -f "$SYSROOT/bin/$dll" ]]; then
            cp "$SYSROOT/bin/$dll" "$DIST/"
            queue+=("$DIST/$dll")
        elif ! windows_dll "$dll"; then
            die "unresolved dll: $dll (imported by ${file#"$DIST"/})"
        fi
    done
done

# Licences of what is shipped: every package owning a shipped dll, with its licence texts
mkdir -p "$DIST/licenses"
declare -A packages=()
while IFS= read -r dll; do
    origin="$(find "$SYSROOT/bin" "$QT_PLUGINS" -name "$dll" -print -quit)"
    package="$(rpm -qf --qf '%{NAME}' "$origin")" || die "no package owns $dll: licence unknown"
    packages[$package]=1
done < <(find "$DIST" -name '*.dll' -printf '%f\n')
for package in "${!packages[@]}"; do
    rpm -q --qf '%{NAME} %{VERSION}: %{LICENSE} (%{URL})\n' "$package" >> "$DIST/licenses/THIRD_PARTY.txt"
    # A MinGW package without a licence file (openssl, zlib): the text of the native one is the same
    found=0
    for owner in "$package" "${package#mingw64-}-libs" "${package#mingw64-}" "${package#mingw64-}-ng"; do
        texts="$(rpm -qL "$owner" 2> /dev/null)" || continue
        while IFS= read -r text; do
            [[ -f "$text" ]] || continue
            mkdir -p "$DIST/licenses/$package"
            cp "$text" "$DIST/licenses/$package/"
            found=1
        done <<< "$texts"
        [[ "$found" -eq 1 ]] && break
    done
    [[ "$found" -eq 1 ]] || echo "bundle_windows: warning: no licence text for $package (named in licenses/THIRD_PARTY.txt)" >&2
done
sort -o "$DIST/licenses/THIRD_PARTY.txt" "$DIST/licenses/THIRD_PARTY.txt"
cp "$ROOT/LICENSE" "$ROOT/THIRD_PARTY_NOTICES.md" "${EXTRAS[@]}" "$DIST/"
printf '[Paths]\nPlugins = .\n' > "$DIST/qt.conf"

# No debug symbols in what is shipped
find "$DIST" \( -name "*.dll" -o -name "*.exe" \) -exec "$STRIP" --strip-unneeded {} +

(cd "$ROOT/dist" && rm -f "$ZIP" && zip -qr "$ZIP" xmesh-windows-x64)
echo "bundle_windows: $ZIP ($(du -h "$ZIP" | cut -f1))"

# Installer: the same files, LZMA solid
if [[ "$INSTALLER" -eq 1 ]]; then
    # shellcheck disable=SC2016 # ${TARGET} is read as written in CMakeLists.txt
    VERSION="$(sed -n 's/^project(${TARGET} VERSION \([0-9.]*\) .*/\1/p' "$ROOT/CMakeLists.txt")"
    [[ -n "$VERSION" ]] || die "version not found in CMakeLists.txt"
    # The uninstaller removes these files only, then the folders left empty, the deepest first
    # shellcheck disable=SC2016 # $INSTDIR is read by NSIS
    {
        find "$DIST" -type f -printf '%P\n' | LC_ALL=C sort | sed 's|/|\\|g; s|.*|Delete "$INSTDIR\\&"|'
        find "$DIST" -mindepth 1 -type d -printf '%P\n' | LC_ALL=C sort -r | sed 's|/|\\|g; s|.*|RMDir "$INSTDIR\\&"|'
    } > "$UNINSTALL_LIST"
    # shellcheck disable=SC2086 # MAKENSIS may be a command with its arguments (a wrapper)
    $MAKENSIS -V2 -DVERSION="$VERSION" -DSOURCE="$DIST" -DUNINSTALL_LIST="$UNINSTALL_LIST" -DOUTFILE="$SETUP" \
        "$ROOT/packaging/windows/xmesh.nsi"
    echo "bundle_windows: $SETUP ($(du -h "$SETUP" | cut -f1))"
fi
