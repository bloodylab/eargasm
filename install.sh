#!/bin/sh
# Install the stable release for this account. Run as a user, without sudo.
# Keep the entire program inside a function so a truncated pipe cannot install.
install_eargasm() (
    set -eu
    umask 022
    fail() { printf '%s\n' "$*" >&2; exit 1; }
    [ "$(id -u)" != 0 ] || fail "Run as your own account, without sudo."
    case "$HOME" in /*) ;; *) fail "An absolute HOME is required." ;; esac
    case "$(uname -s)-$(uname -m)" in
        Linux-x86_64) name=Eargasm-linux-x86_64 ;;
        Linux-aarch64|Linux-arm64) name=Eargasm-linux-arm64 ;;
        Darwin-arm64) name=Eargasm-macos-arm64 ;;
        *) fail "Supported systems are Linux x86-64, Linux ARM64 and Apple Silicon macOS." ;;
    esac
    case "$name" in
        *macos*)
            [ "$(sw_vers -productVersion | cut -d. -f1)" -ge 15 ] || fail "macOS 15 or newer required."
            dest="$HOME/Applications/Eargasm.app"
            for app in "$dest" /Applications/Eargasm.app; do
                if [ -e "$app" ] || [ -L "$app" ]; then
                    fail "Eargasm is already installed. Check for Updates in the app or replace it using the DMG."
                fi
            done
            mkdir -p "$HOME/Applications"
            tmp=$(mktemp -d "$HOME/Applications/.eargasm.XXXXXXXX")
            file=$name.zip ;;
        *)
            tmp=$(mktemp -d)
            file=$name.tar.gz ;;
    esac
    trap 'rm -rf "$tmp"' EXIT
    trap 'exit 1' HUP INT TERM
    base=https://github.com/bloodylab/eargasm/releases/latest/download
    fetch() {
        curl -q --proto '=https' --proto-redir '=https' -fsSL --retry 2 --max-time 180 \
            --max-filesize "$2" -o "$tmp/$1" "$base/$1"
    }
    printf 'Downloading %s…\n' "$file"
    fetch SHA256SUMS 16384
    fetch "$file" 268435456
    expected=$(awk -v file="$file" '$2==file { print $1 }' "$tmp/SHA256SUMS")
    [ "${#expected}" = 64 ] || fail "Missing release checksum."
    if command -v sha256sum >/dev/null 2>&1; then
        actual=$(sha256sum < "$tmp/$file")
    else
        actual=$(shasum -a 256 < "$tmp/$file")
    fi
    [ "${actual%% *}" = "$expected" ] || fail "Checksum mismatch. Nothing installed."
    case "$file" in
        *.zip)
            ditto -x -k "$tmp/$file" "$tmp"
            codesign --verify --deep --strict "$tmp/Eargasm.app"
            mv -n "$tmp/Eargasm.app" "$dest"
            [ ! -e "$tmp/Eargasm.app" ] || fail "Destination already exists."
            echo "Open Eargasm in ~/Applications." ;;
        *)
            tar -xzf "$tmp/$file" -C "$tmp"
            "$tmp/$name/install"
            echo "Launch Eargasm from your desktop or run ~/.local/bin/eargasm." ;;
    esac
)
install_eargasm
