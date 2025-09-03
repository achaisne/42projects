UNAME_S := $(shell uname -s)
UNAME_M := $(shell uname -m)

ifeq ($(UNAME_S),Darwin)
	ifeq ($(UNAME_M),arm64)
		QEMU ?= qemu-system-x86_64
		GRUB_MKRESCUE ?= $(HOME)/.local/bin/i386-pc-grub-mkrescue
	else
		QEMU ?= qemu-system-i386
		GRUB_MKRESCUE ?= $(HOME)/.local/bin/i386-pc-grub-mkrescue
	endif
else ifeq ($(UNAME_S),Linux)
	QEMU ?= qemu-system-i386
	GRUB_MKRESCUE ?= grub-mkrescue
endif

SRC_DIR=src
OBJ_DIR=obj
BOOT_DIR=boot
GRUB_DIR=$(BOOT_DIR)/grub
ISO_DIR=iso
ISO_BOOT_DIR=$(ISO_DIR)/boot
ISO_GRUB_DIR=$(ISO_BOOT_DIR)/grub

SRC_D=src
OBJ_D=obj
INC_D=include


FILES_C=main.c screen.c printk.c tty.c keyboard.c shell.c libc.c kernel.c
FILES_S=boot.s
FILES_H=kernel.h screen.h printk.h tty.h keyboard.h shell.h

SRC_C=$(addprefix $(SRC_D)/, $(FILES_C))
SRC_S=$(addprefix $(SRC_D)/, $(FILES_S))
OBJ_C=$(addprefix $(OBJ_D)/, $(FILES_C:.c=.o))
OBJ_S=$(addprefix $(OBJ_D)/, $(FILES_S:.s=.o))
INC=$(addprefix $(INC_D)/, $(FILES_H))

KERNEL_BIN=$(BOOT_DIR)/kfs

CC=i686-elf-gcc
CFLAGS=-ffreestanding -fno-stack-protector -Werror -Wall -Wextra -I$(INC_D) #-std=gnu99 -march=i386
AS=nasm
ASFLAGS=-f elf32

.PHONY: all
all: $(KERNEL_BIN)

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

$(BOOT_DIR):
	mkdir -p $(BOOT_DIR)

$(OBJ_D)/%.o: $(SRC_D)/%.c | $(OBJ_D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(OBJ_D)/%.o: $(SRC_D)/%.s | $(OBJ_D)
	$(AS) $(ASFLAGS) $< -o $@

$(KERNEL_BIN): $(OBJ_S) $(OBJ_C) linker.ld | $(BOOT_DIR)
	$(CC) $(CFLAGS) -nostdlib -T linker.ld -o $@ $(OBJ_S) $(OBJ_C) -lgcc


.PHONY: iso
iso: kfs.iso

kfs.iso: $(KERNEL_BIN) boot/grub/grub.cfg
	rm -rf $(ISO_DIR)
	mkdir -p $(ISO_GRUB_DIR)
	cp $(KERNEL_BIN) $(ISO_BOOT_DIR)/kfs
	cp $(GRUB_DIR)/grub.cfg $(ISO_GRUB_DIR)/grub.cfg
	$(GRUB_MKRESCUE) -o kfs.iso $(ISO_DIR) || true

.PHONY: run
run: kfs.iso
	$(QEMU) -cdrom kfs.iso

.PHONY: clean
clean:
	rm -rf $(OBJ_D) $(BOOT_DIR)/kfs kfs.iso $(ISO_DIR)