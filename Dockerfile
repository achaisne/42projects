FROM debian

ENV DEBIAN_FRONTEND=noninteractive

# Toolchain for 32-bit freestanding kernel build and ISO creation
# - gcc + gcc-multilib: compile and link with -m32
# - nasm: assemble .s files
# - grub-mkrescue + deps: build bootable ISO
# - xorriso, mtools: required by grub-mkrescue
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential \
        gcc-multilib \
        nasm \
        xorriso \
        mtools \
        grub-pc-bin \
        grub-common \
        binutils \
        ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# Default workdir when running tools in the container
WORKDIR /work

