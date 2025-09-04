AS = nasm
CC = gcc
LD = gcc

QEMU ?= qemu-system-i386
GRUB_MKRESCUE ?= grub-mkrescue
GDBPORT ?= 26000

INC = include
SRC = src
OBJ = obj
BIN = boot

CFILES = main.c screen.c printk.c tty.c keyboard.c shell.c libc.c kernel.c serial.c
SFILES = boot.s

COBJS = $(addprefix $(OBJ)/,$(CFILES:.c=.o))
SOBJS = $(addprefix $(OBJ)/,$(SFILES:.s=.o))
OBJS  = $(SOBJS) $(COBJS)

CFLAGS = -m32 -g -ffreestanding -fno-stack-protector -fno-builtin -fno-pie -Wall -Wextra -I$(INC)
ASFLAGS = -f elf32 -g -F dwarf
LDFLAGS = -m32 -nostdlib -nodefaultlibs -ffreestanding -no-pie -Wl,-T,linker.ld -Wl,--build-id=none

KERNEL = $(BIN)/kfs

all: $(KERNEL)

$(OBJ) $(BIN):
	mkdir -p $@

$(OBJ)/%.o: $(SRC)/%.c | $(OBJ)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ)/%.o: $(SRC)/%.s | $(OBJ)
	$(AS) $(ASFLAGS) $< -o $@

$(KERNEL): $(OBJS) | $(BIN)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

iso: kfs.iso

kfs.iso: $(KERNEL) boot/grub/grub.cfg
	rm -rf iso
	mkdir -p iso/boot/grub
	cp $(KERNEL) iso/boot/kfs
	cp boot/grub/grub.cfg iso/boot/grub/grub.cfg
	$(GRUB_MKRESCUE) -o $@ iso

run: kfs.iso
	$(QEMU) -cdrom kfs.iso

run-serial: kfs.iso
	$(QEMU) -serial mon:stdio -cdrom kfs.iso

debug: kfs.iso
	$(QEMU) -S -gdb tcp::$(GDBPORT) -cdrom kfs.iso

debug-serial: kfs.iso
	$(QEMU) -S -gdb tcp::$(GDBPORT) -serial mon:stdio -cdrom kfs.iso

clean:
	rm -rf $(OBJ) $(KERNEL) kfs.iso iso

.PHONY: all iso run run-serial debug debug-serial clean
