#!/bin/bash
set -e

OS="$(uname -s)"
ARCH="$(uname -m)"

for tool in i686-elf-gcc i686-elf-ld i686-elf-ar i686-elf-ranlib nasm; do
	if ! command -v $tool &>/dev/null; then
		echo "Error: $tool is not installed. Please run install_prereqs.sh."
		exit 1
	fi
done

if [ ! -d grub ]; then
	echo "Cloning GRUB (SSH attempt)..."
	if ! git clone git@github.com:Policonickolu/grub.git; then
		echo "SSH clone failed, trying HTTPS..."
		git clone https://github.com/Policonickolu/grub.git
	fi
fi

cd grub

./autogen.sh

rm -rf build
mkdir build
cd build

../configure \
	--disable-werror \
	TARGET_CC=i686-elf-gcc \
	TARGET_CFLAGS="-std=gnu99 -ffreestanding -nostdlib -nodefaultlibs -march=i386 -m32" \
	TARGET_OBJCOPY=i686-elf-objcopy \
	TARGET_STRIP=i686-elf-strip \
	TARGET_NM=i686-elf-nm \
	TARGET_RANLIB=i686-elf-ranlib \
	--target=i686-elf \
	--program-prefix=i386-pc- \
	--prefix="$HOME/.local"

if command -v nproc >/dev/null; then
	JOBS=$(nproc)
else
	JOBS=$(sysctl -n hw.ncpu)
fi

make -j$JOBS
make install
cd ../..