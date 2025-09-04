AS           := nasm
CC           := gcc
LD           := ld

QEMU         ?= qemu-system-i386
GRUB_MKRESCUE?= grub-mkrescue
GDBPORT      ?= 26000

# Project layout
SRC_DIR      := src
OBJ_DIR      := obj
BIN_DIR      := boot
KERNEL       := $(BIN_DIR)/kfs

# Discover sources recursively
C_SOURCES    := $(shell find $(SRC_DIR) -type f -name '*.c')
ASM_SOURCES  := $(shell find $(SRC_DIR) -type f -name '*.s')

# Object mapping
COBJS        := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(C_SOURCES))
SOBJS        := $(patsubst $(SRC_DIR)/%.s,$(OBJ_DIR)/%.o,$(ASM_SOURCES))
OBJS         := $(SOBJS) $(COBJS)

# Include all source subdirectories for headers
INCLUDE_DIRS := $(shell find $(SRC_DIR) -type d)
CPPFLAGS     := $(addprefix -I,$(INCLUDE_DIRS))

CFLAGS       := -m32 -g -ffreestanding -fno-stack-protector -fno-builtin -fno-pie -Wall -Wextra $(CPPFLAGS)
ASFLAGS      := -f elf32 -g -F dwarf
LDFLAGS      := -m elf_i386 -nostdlib -T linker.ld --build-id=none

all: $(KERNEL)

$(OBJ_DIR) $(BIN_DIR):
	@mkdir -p $@

# C compilation - ensure obj subdirs exist
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

# Assembly (NASM) - ensure obj subdirs exist
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.s | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

$(KERNEL): $(OBJS) | $(BIN_DIR)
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
	rm -rf $(OBJ_DIR) $(KERNEL) kfs.iso iso

.PHONY: all iso run run-serial debug debug-serial clean
