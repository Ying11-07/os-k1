KSECT ?= 127
# Makefile - x86 small kernel (A part: boot chain + memory management)

ASM      := nasm
CC       := gcc
LD       := ld
OBJCOPY  := objcopy

CFLAGS   := -m32 -ffreestanding -fno-pie -fno-stack-protector \
            -nostdlib -fno-builtin -Wall -Wextra -Iinclude -MMD -MP
LDFLAGS  := -m elf_i386 -T arch/vmlinuz.lds

BUILD    := build
BOOT     := boot
KERNEL   := kernel

OBJS := $(BUILD)/entry.o \
        $(BUILD)/console.o \
        $(BUILD)/e820.o \
        $(BUILD)/pmm.o \
        $(BUILD)/paging.o \
        $(BUILD)/heap.o \
        $(BUILD)/kmain.o

DEPS := $(OBJS:.o=.d)

.PHONY: all boot kernel image run debug clean

all: image

boot: $(BUILD)/boot.bin $(BUILD)/stub.bin

$(BUILD)/boot.bin: $(BOOT)/boot.asm
	$(ASM) -f bin $< -o $@

$(BUILD)/stub.bin: $(BOOT)/stub.asm
	$(ASM) -f bin $< -o $@

$(BUILD)/entry.o: $(KERNEL)/entry.asm
	$(ASM) -f elf32 $< -o $@

$(BUILD)/%.o: $(KERNEL)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

-include $(DEPS)

kernel: $(BUILD)/kernel.bin

$(BUILD)/kernel.elf: $(OBJS)
	$(LD) $(LDFLAGS) $(OBJS) -o $@

$(BUILD)/kernel.bin: $(BUILD)/kernel.elf
	$(OBJCOPY) -O binary $< $@

# Image layout: sector 0 boot, sector 1 stub, sector 2+ kernel.
image: boot kernel
	dd if=/dev/zero of=$(BUILD)/os.img bs=512 count=2048 status=none
	dd if=$(BUILD)/boot.bin   of=$(BUILD)/os.img bs=512 count=1 conv=notrunc status=none
	dd if=$(BUILD)/stub.bin   of=$(BUILD)/os.img bs=512 seek=1 count=1 conv=notrunc status=none
	dd if=$(BUILD)/kernel.bin of=$(BUILD)/os.img bs=512 seek=2 conv=notrunc status=none
	@echo "[make] $(BUILD)/os.img ready"

run: image
	bash ./run.sh

debug: image
	qemu-system-i386 -drive format=raw,file=$(BUILD)/os.img -s -S -d int,cpu_reset

clean:
	rm -f $(BUILD)/*
