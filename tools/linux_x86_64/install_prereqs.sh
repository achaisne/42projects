#!/bin/bash

set -e

OS="$(uname -s)"
ARCH="$(uname -m)"

if [ "$OS" = "Linux" ]; then
    
    # Linux: Homebrew only
    if ! command -v brew &>/dev/null; then
        echo "Homebrew is not installed. Installing Homebrew..."
        /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
    fi
    echo "Using Homebrew to install dependencies on Linux..."
    brew update
    brew install nasm || true
    brew install i686-elf-binutils || true
    brew install i686-elf-gcc || true
    brew install qemu || true
    brew install xorriso || true
    
    # grub may not be available on all Homebrew Linux, check manually
    if ! brew list | grep -q grub; then
        echo "Warning: grub may not be available on Homebrew Linux. Install it manually if needed."
    fi
else
    echo "OS not automatically supported. Please install dependencies manually."
    exit 1
fi

echo "Installation complete."
