.RECIPEPREFIX = >
CC      := gcc
LD      := ld
NASM    := nasm
OBJCOPY := objcopy
QEMU    := qemu-system-i386

CFLAGS  := -m32 -ffreestanding -fno-pie -fno-stack-protector \
           -nostdlib -fno-builtin -Wall -Wextra -Iinclude
LDFLAGS := -m elf_i386 -T scripts/kernel.ld -nostdlib

BUILD       := build
BOOT_SRC    := boot/boot.asm
BOOT_BIN    := $(BUILD)/boot.bin
KERNEL_ELF  := $(BUILD)/kernel.elf
KERNEL_BIN  := $(BUILD)/kernel.bin
IMAGE       := $(BUILD)/floppy.img

C_SRCS := $(wildcard kernel/*.c)
S_SRCS := $(wildcard kernel/*.S)
C_OBJS := $(patsubst kernel/%.c,$(BUILD)/%.o,$(C_SRCS))
S_OBJS := $(patsubst kernel/%.S,$(BUILD)/%.o,$(S_SRCS))
OBJS   := $(C_OBJS) $(S_OBJS)

.PHONY: all boot kernel image run debug clean

all: image

$(BUILD):
>mkdir -p $(BUILD)

boot: $(BOOT_BIN)

$(BOOT_BIN): $(BOOT_SRC) | $(BUILD)
>$(NASM) -f bin $< -o $@
>@test $$(stat -c%s $@) -eq 512 || (echo "boot.bin must be 512 bytes"; exit 1)
>@xxd -s 510 -l 2 $@ | grep -qi "55aa\|aa55" || (echo "missing 0xAA55"; exit 1)

kernel: $(KERNEL_ELF)

$(BUILD)/%.o: kernel/%.c | $(BUILD)
>$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: kernel/%.S | $(BUILD)
>$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL_ELF): $(OBJS) scripts/kernel.ld | $(BUILD)
>$(LD) $(LDFLAGS) $(OBJS) -o $@

$(KERNEL_BIN): $(KERNEL_ELF)
>$(OBJCOPY) -O binary $< $@

image: $(BOOT_BIN) $(KERNEL_BIN)
>dd if=/dev/zero of=$(IMAGE) bs=512 count=2880 status=none
>dd if=$(BOOT_BIN) of=$(IMAGE) conv=notrunc status=none
>dd if=$(KERNEL_BIN) of=$(IMAGE) bs=512 seek=1 conv=notrunc status=none
>@echo "image built: $(IMAGE)"

run: image
>$(QEMU) -drive format=raw,file=$(IMAGE) -serial stdio

debug: image
>$(QEMU) -drive format=raw,file=$(IMAGE) -serial stdio -s -S -no-reboot -no-shutdown -d int,cpu_reset

clean:
>rm -rf $(BUILD)
