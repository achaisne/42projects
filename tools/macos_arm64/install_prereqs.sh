#!/bin/bash

set -e

OS="$(uname -s)"
ARCH="$(uname -m)"

if [ "$OS" = "Darwin" ]; then
    if ! command -v brew &>/dev/null; then
        echo "Homebrew is not installed. Installing Homebrew..."
        /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
    fi
    echo "Updating Homebrew..."
    brew update
    brew install nasm || true
    brew install i686-elf-binutils || true
    brew install i686-elf-gcc || true
    if [ "$ARCH" = "arm64" ]; then
        echo "macOS arm64 detected. Consider using qemu-system-x86_64 or installing qemu via brew."
        brew install qemu || true
    fi
else
    echo "OS not automatically supported. Please install dependencies manually."
    exit 1
fi

echo "Installation complete."
