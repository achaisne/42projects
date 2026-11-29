# 42kfs

A minimal 32-bit x86 kernel written in C and assembly, with a VGA console, keyboard input, and a basic shell. It boots through GRUB.

## Installation

You need Make, Docker, and Python 3 on the host. The Docker image supplies the kernel toolchain. Install `qemu-system-i386` on the host to run the kernel.

```bash
cd src
make
```

## Usage

From [`src/`](src/), build the bootable ISO and launch it in QEMU:

```bash
make run
```

Use `make kfs.iso` to create the ISO without starting QEMU. Use `make debug` to start QEMU paused with a GDB server.
