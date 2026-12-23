#!/bin/bash
#
# Edition:
##  23/12/2026 by Tsukini
#
# File Name:
##  setup.sh
#
# File Description:
##  Register the xmesh package repository, then install xmesh
#

set -euo pipefail

NAME="xmesh"
SUDO="sudo"
INSTALL=false

# =========================
# Parse arguments
# =========================
usage() {
    echo "Usage: $0 [--install] [--no-sudo]"
    echo "  --install   Install $NAME once its repository is registered"
    echo "  --no-sudo   Run without sudo (requires the script to be run as root already)"
    exit "${1:-1}"
}

for arg in "$@"; do
    case "$arg" in
        --install) INSTALL=true ;;
        --no-sudo) SUDO="" ;;
        -h | --help) usage 0 ;;
        *)
            echo "Error: unknown argument '$arg'" >&2
            usage
            ;;
    esac
done

# =========================
# Find the os
# =========================
if [[ ! -f /etc/os-release ]]; then
    echo "Error: /etc/os-release not found, cannot detect OS." >&2
    exit 1
fi
. /etc/os-release
OS_ID="${ID:-unknown}"
OS_ID_LIKE="${ID_LIKE:-}"

is_rpm_based() {
    [[ "$OS_ID" =~ ^(fedora|rhel|centos|rocky|almalinux)$ ]] || [[ "$OS_ID_LIKE" =~ (fedora|rhel) ]]
}

is_deb_based() {
    [[ "$OS_ID" =~ ^(debian|ubuntu)$ ]] || [[ "$OS_ID_LIKE" =~ (debian|ubuntu) ]]
}

is_arch_based() {
    [[ "$OS_ID" =~ ^(arch|manjaro|endeavouros|cachyos)$ ]] || [[ "$OS_ID_LIKE" =~ arch ]]
}

# =========================
# Repository (TsukiNi22.github.io/<name>)
# =========================
url() {
    echo "https://tsukini22.github.io/$1"
}

add_rpm_repo() {
    $SUDO curl -fsSL -o "/etc/yum.repos.d/$1.repo" "$(url "$1")/$1.repo"
    $SUDO rpm --import "$(url "$1")/RPM-GPG-KEY-tsukini"
}

add_deb_repo() {
    $SUDO install -m 0755 -d /etc/apt/keyrings
    curl -fsSL "$(url "$1")/RPM-GPG-KEY-tsukini" | gpg --dearmor | $SUDO tee "/etc/apt/keyrings/$1.gpg" > /dev/null
    $SUDO chmod a+r "/etc/apt/keyrings/$1.gpg"
    echo "deb [arch=$(dpkg --print-architecture) signed-by=/etc/apt/keyrings/$1.gpg] $(url "$1")/debian stable main" \
        | $SUDO tee "/etc/apt/sources.list.d/$1.list" > /dev/null
}

add_arch_repo() {
    local conf="${PACMAN_CONF:-/etc/pacman.conf}" key_file key_id
    key_file="$(mktemp)"
    curl -fsSL -o "$key_file" "$(url "$1")/RPM-GPG-KEY-tsukini"
    key_id="$(gpg --with-colons --import-options show-only --import "$key_file" | awk -F: '/^fpr:/ {print $10; exit}')"
    $SUDO pacman-key --add "$key_file"
    $SUDO pacman-key --lsign-key "$key_id"
    rm -f "$key_file"
    if ! grep -q "^\[$1\]" "$conf"; then
        # shellcheck disable=SC2016 # $arch is read by pacman
        printf '\n[%s]\nSigLevel = Required\nServer = %s/arch/$arch\n' "$1" "$(url "$1")" | $SUDO tee -a "$conf" > /dev/null
    fi
}

# =========================
# Dispatch
# =========================
if is_rpm_based; then
    add_rpm_repo "$NAME"
    command="$SUDO dnf install -y $NAME"
elif is_deb_based; then
    add_deb_repo "$NAME"
    $SUDO apt-get update
    command="$SUDO apt-get install -y $NAME"
elif is_arch_based; then
    add_arch_repo "$NAME"
    $SUDO pacman -Sy
    command="$SUDO pacman -S --noconfirm $NAME"
else
    echo "Error: unsupported distribution (ID=$OS_ID, ID_LIKE=$OS_ID_LIKE)." >&2
    echo "Supported: Fedora/RHEL-based (rpm), Debian/Ubuntu-based (deb) and Arch-based (pacman)." >&2
    exit 1
fi

if $INSTALL; then
    $command
    echo "$NAME installed."
else
    echo "Repository of $NAME registered. You can now run: $command"
fi
