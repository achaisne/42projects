DOCKER ?= docker
DOCKER_IMAGE ?= ft-kfs-build:latest
DOCKER_WORKDIR := /work
DOCKER_RUN := $(DOCKER) run --rm -t -v "$(CURDIR):$(DOCKER_WORKDIR)" -w "$(DOCKER_WORKDIR)" $(DOCKER_IMAGE)

AS := $(DOCKER_RUN) nasm
GCC := $(DOCKER_RUN) gcc
LD := $(GCC)

QEMU ?= qemu-system-i386
GRUB_MKRESCUE:= $(DOCKER_RUN) grub-mkrescue
GDBPORT ?= 26000

SRC_DIR := src
OBJ_DIR := obj
BIN_DIR := boot
KERNEL := $(BIN_DIR)/kfs

C_SOURCES := $(shell find $(SRC_DIR) -type f -name '*.c')
ASM_SOURCES := $(shell find $(SRC_DIR) -type f -name '*.s')

COBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(C_SOURCES))
SOBJS := $(patsubst $(SRC_DIR)/%.s,$(OBJ_DIR)/%.o,$(ASM_SOURCES))
OBJS := $(SOBJS) $(COBJS)
DEPS := $(COBJS:.o=.d)

INCLUDE_DIRS := $(shell find $(SRC_DIR) -type d)
CPPFLAGS := $(addprefix -I,$(INCLUDE_DIRS))

# Keyboard layout configuration
# Options: LAYOUT_QWERTY, LAYOUT_AZERTY, LAYOUT_AZERTY_MAC
# Auto-detect based on host OS if not specified
KEYBOARD_LAYOUT ?= $(shell uname -s | grep -q "Darwin" && echo "LAYOUT_AZERTY_MAC" || echo "LAYOUT_AZERTY")

CFLAGS := -m32 -g -ffreestanding -fno-stack-protector -fno-builtin -fno-pie -Werror -Wall -Wextra $(CPPFLAGS)
CFLAGS += -MMD -MP
CFLAGS += -DDEFAULT_KEYBOARD_LAYOUT=$(KEYBOARD_LAYOUT)
ASFLAGS := -f elf32 -g -F dwarf
LDFLAGS := -m32 -nostdlib -no-pie -Wl,-z,noexecstack -Wl,--build-id=none -Wl,-T,linker.ld
-include $(DEPS)

all: docker-build $(KERNEL)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(GCC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

src/interupt/vectors.s: src/interupt/vectors.py
	@mkdir -p $(dir $@)
	python3 $< > $@

$(KERNEL): $(OBJS) linker.ld
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

kfs.iso: docker-build $(KERNEL) boot/grub/grub.cfg
	rm -rf iso
	mkdir -p iso/boot/grub
	cp $(KERNEL) iso/boot/kfs
	cp boot/grub/grub.cfg iso/boot/grub/grub.cfg
	# Optimisation maximale possible sur Ubuntu : modules, locales, polices
	$(GRUB_MKRESCUE) -o $@ iso --modules="normal multiboot" --locales="" --fonts=""

docker-build:
	$(DOCKER) build -t $(DOCKER_IMAGE) -f Dockerfile .

run: kfs.iso
	$(QEMU) -monitor none -serial stdio -cdrom kfs.iso

debug: kfs.iso
	$(QEMU) -S -gdb tcp::$(GDBPORT) -monitor none -serial stdio -cdrom kfs.iso

clean:
	rm -rf $(OBJ_DIR) $(KERNEL) kfs.iso iso

re: clean all

.PHONY: all run debug clean docker-build
