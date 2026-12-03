#!/bin/sh
# Garud installer for macOS and Linux.
#   curl -fsSL https://raw.githubusercontent.com/garud-lang/garud/main/scripts/install.sh | sh
#
# Environment:
#   GARUD_VERSION      release tag to install (default: latest), e.g. v0.1.0
#   GARUD_INSTALL      install root (default: $HOME/.garud); the binary goes in $GARUD_INSTALL/bin
#   GARUD_RELEASE_URL  override the download base URL (testing, mirrors)
set -eu

REPO="garud-lang/garud"
INSTALL_ROOT="${GARUD_INSTALL:-$HOME/.garud}"
BIN_DIR="$INSTALL_ROOT/bin"

say() { printf '%s\n' "$*"; }
die() { printf 'error: %s\n' "$*" >&2; exit 1; }

os=$(uname -s)
arch=$(uname -m)
case "$os" in
Linux)  os=linux ;;
Darwin) os=macos ;;
*) die "unsupported OS: $os (on Windows use install.ps1)" ;;
esac
case "$arch" in
x86_64|amd64)  arch=x86_64 ;;
arm64|aarch64) arch=arm64 ;;
*) die "unsupported architecture: $arch" ;;
esac

asset="garud-$os-$arch.tar.gz"
if [ -n "${GARUD_RELEASE_URL:-}" ]; then
base="$GARUD_RELEASE_URL"
elif [ -n "${GARUD_VERSION:-}" ]; then
base="https://github.com/$REPO/releases/download/$GARUD_VERSION"
else
base="https://github.com/$REPO/releases/latest/download"
fi

command -v curl >/dev/null 2>&1 || die "curl is required"
command -v tar  >/dev/null 2>&1 || die "tar is required"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

say "Downloading $asset ..."
curl -fsSL "$base/$asset" -o "$tmp/$asset" || die "download failed: $base/$asset
no prebuilt binary may exist for $os-$arch yet; build from source instead:
  git clone https://github.com/$REPO.git && cd garud && make"

# Verify the checksum when a SHA256SUMS file and a hashing tool are available.
if curl -fsSL "$base/SHA256SUMS" -o "$tmp/SHA256SUMS" 2>/dev/null; then
want=$(grep " $asset\$" "$tmp/SHA256SUMS" | awk '{print $1}' || true)
if command -v sha256sum >/dev/null 2>&1; then got=$(sha256sum "$tmp/$asset" | awk '{print $1}')
elif command -v shasum  >/dev/null 2>&1; then got=$(shasum -a 256 "$tmp/$asset" | awk '{print $1}')
else got=""; fi
if [ -n "$want" ] && [ -n "$got" ] && [ "$want" != "$got" ]; then
die "checksum mismatch for $asset"
fi
fi

mkdir -p "$BIN_DIR"
tar -xzf "$tmp/$asset" -C "$tmp"
install -m 755 "$tmp/garud" "$BIN_DIR/garud"

say "Installed: $BIN_DIR/garud"
case ":$PATH:" in
*":$BIN_DIR:"*) ;;
*) say ""
say "Add Garud to your PATH:"
say "  export PATH=\"$BIN_DIR:\$PATH\""
say "(put that line in ~/.zshrc, ~/.bashrc or your shell's profile)" ;;
esac
say ""
"$BIN_DIR/garud" --version
