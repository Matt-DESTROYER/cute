#!/bin/sh
set -eu

REPO="Matt-DESTROYER/cute"
RELEASE_URL="https://github.com/$REPO/releases/latest/download"

error() {
    echo "Error: $*" >&2
    exit 1
}

# ---------------------------------------------------------------------------
# Detect platform and architecture
# ---------------------------------------------------------------------------

OS="$(uname -s)"
ARCH="$(uname -m)"

case "$OS" in
    Linux)
        case "$ARCH" in
            x86_64|amd64) ASSET="cute-linux-x64.tar.gz" ;;
            aarch64|arm64) ASSET="cute-linux-arm64.tar.gz" ;;
            *) error "Unsupported Linux architecture: $ARCH" ;;
        esac
        ;;
    Darwin)
        case "$ARCH" in
            arm64) ASSET="cute-macos-arm64.tar.gz" ;;
            x86_64) error "macOS Intel is not currently supported." ;;
            *) error "Unsupported macOS architecture: $ARCH" ;;
        esac
        ;;
    *)
        error "Unsupported operating system: $OS"
        ;;
esac

# ---------------------------------------------------------------------------
# Check prerequisites
# ---------------------------------------------------------------------------

if command -v curl >/dev/null 2>&1; then
    DOWNLOAD_TOOL="curl"
elif command -v wget >/dev/null 2>&1; then
    DOWNLOAD_TOOL="wget"
else
    error "curl or wget is required but was not found in PATH."
fi

command -v tar >/dev/null 2>&1 || error "tar is required."

# ---------------------------------------------------------------------------
# Download and extract
# ---------------------------------------------------------------------------

TEMP_DIR="$(mktemp -d "${TMPDIR:-/tmp}/cute-install.XXXXXX")"

cleanup() {
    rm -rf "$TEMP_DIR"
}

trap cleanup EXIT
trap 'exit 1' HUP INT TERM

ARCHIVE="$TEMP_DIR/$ASSET"
DOWNLOAD_URL="$RELEASE_URL/$ASSET"

echo "Downloading the latest Cute release ($ASSET)..."

if [ "$DOWNLOAD_TOOL" = "curl" ]; then
    curl --fail --location --silent --show-error \
        --retry 3 "$DOWNLOAD_URL" --output "$ARCHIVE"
else
    wget --quiet --tries=3 "$DOWNLOAD_URL" -O "$ARCHIVE"
fi

echo "Extracting Cute..."
tar -xzf "$ARCHIVE" -C "$TEMP_DIR"

[ -f "$TEMP_DIR/cute" ] ||
    error "The release archive did not contain the expected cute executable."

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------

INSTALL_BIN_DIR="$HOME/.local/bin"
INSTALL_PATH="$INSTALL_BIN_DIR/cute"
STAGED_PATH="$INSTALL_BIN_DIR/.cute.new"

mkdir -p "$INSTALL_BIN_DIR"
cp "$TEMP_DIR/cute" "$STAGED_PATH"
chmod 755 "$STAGED_PATH"
mv -f "$STAGED_PATH" "$INSTALL_PATH"

# ---------------------------------------------------------------------------
# Configure PATH
# ---------------------------------------------------------------------------

PATH_LINE='export PATH="$HOME/.local/bin:$PATH"'

add_path_to_file() {
    file="$1"

    [ -f "$file" ] || touch "$file"

    if ! grep -Fqx "$PATH_LINE" "$file" 2>/dev/null; then
        {
            echo ""
            echo "# cute"
            echo "$PATH_LINE"
        } >> "$file"
    fi
}

add_path_to_file "$HOME/.profile"

if [ -f "$HOME/.zshrc" ]; then
    add_path_to_file "$HOME/.zshrc"
fi

export PATH="$INSTALL_BIN_DIR:$PATH"

# ---------------------------------------------------------------------------
# Success
# ---------------------------------------------------------------------------

echo
echo "Cute has been installed successfully."
echo "Location: $INSTALL_PATH"
echo
echo "Open a new terminal for the PATH change to take effect."
echo "To use Cute immediately in this shell, run:"
echo '  export PATH="$HOME/.local/bin:$PATH"'
