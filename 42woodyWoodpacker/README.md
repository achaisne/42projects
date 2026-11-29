# 42woodyWoodpacker

A systems programming project that explores ELF64 executable layout and the role of a startup stub in an executable packer.

## Installation

You need Make, a C11 compiler, and an ELF linker that supports linker scripts. Build on a Linux ELF64 environment.

```bash
cd src
make
```

## Usage

From [`src/`](src/), run the program without arguments to display its command syntax.

```bash
./woody_woodpacker
```

The [project brief](src/woodypacker.pdf) and [reference material](src/ng_infosec_woody-woodpacker.pdf) are in the same directory.
