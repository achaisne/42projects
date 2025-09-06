KFS — tiny 32‑bit Multiboot kernel

Overview
- Minimal i386 kernel (C + NASM) with VGA TTY, printk, keyboard, and a tiny shell.
- Built as an ELF kernel with a Multiboot header; booted by GRUB and run in QEMU.

Requirements
- Tools: `nasm`, `gcc` with 32‑bit support (`-m32`), `ld`, `qemu-system-i386`.
- For ISO creation: `grub-mkrescue`.

Build
- Kernel: `make` (outputs `boot/kfs`).
- ISO (optional): `make iso` (outputs `kfs.iso`).

Run
- QEMU from ISO: `make run`.

Debug (GDB)
- Start QEMU paused with GDB stub: `make debug`.
  - Uses `GDBPORT` env (default `1234`). Example: `make GDBPORT=26000 debug`.
- In another terminal: `gdb -ex "set architecture i386" -ex "target remote :$GDBPORT" boot/kfs`.

VS Code Debugging
- Use the Run and Debug configuration: "Kernel (QEMU GDB)".
- It launches `make debug` in the background and attaches GDB to QEMU.
- Port is configurable via settings: `.vscode/settings.json` key `ftkfs.gdbPort` (defaults to `26000`).
- Set breakpoints (e.g., `_start`, `main`) and continue.

Notes
- The Makefile emits full debug info (`-g` for C, DWARF for NASM) so source breakpoints work.
- If the GDB port is busy, either kill the process using it or change the port (`GDBPORT` / `ftkfs.gdbPort`).

Code style
- If you see some errors in the code do : // error ? reason
- If you have time to investigate errors do a research for "// error ?" then try to fix it
- If you can avoid braket "{}" avoid it. If you see some bracket that could be avoid, remove them.
- You are encouraged to put instruction on the return line statement.
- Code in english