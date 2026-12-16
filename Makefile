.RECIPEPREFIX = >
CC      := gcc
LD      := ld
NASM    := nasm
OBJCOPY := objcopy
QEMU    := qemu-system-i386

CFLAGS  := -m32 -ffreestanding -fno-pie -fno-stack-protector \
           -nostdlib -fno-builtin -Wall -Wextra -Iinclude
LDFLAGS := -m elf_i386 -T scripts/kernel.ld -nostdlib

BUILD      := build
BOOT_SRC   := boot/boot.asm
BOOT_BIN   := $(BUILD)/boot.bin
KERNEL_ELF := $(BUILD)/kernel.elf
KERNEL_BIN := $(BUILD)/kernel.bin
IMAGE      := $(BUILD)/floppy.img

KSECT ?= 64

C_SRCS := $(wildcard kernel/*.c)
S_SRCS := $(wildcard kernel/*.S)
C_OBJS := $(patsubst kernel/%.c,$(BUILD)/%.o,$(C_SRCS))
S_OBJS := $(patsubst kernel/%.S,$(BUILD)/%.o,$(S_SRCS))
OBJS   := $(C_OBJS) $(S_OBJS)

.PHONY: all boot kernel kernel-bin image run smoke debug clean

all: image

$(BUILD):
>mkdir -p $(BUILD)

boot: $(BOOT_BIN)

$(BOOT_BIN): $(BOOT_SRC) | $(BUILD)
>$(NASM) -f bin $< -o $@
>@test $$(stat -c%s $@) -eq 512 || (echo "[ASSERT FAIL] boot.bin 不是 512 字节"; exit 1)
>@xxd -s 510 -l 2 $@ | grep -qi "55aa\|aa55" || (echo "[ASSERT FAIL] 缺少 0xAA55"; exit 1)

kernel-bin: $(KERNEL_BIN)
kernel: kernel-bin

$(BUILD)/%.o: kernel/%.c | $(BUILD)
>$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: kernel/%.S | $(BUILD)
>$(CC) $(CFLAGS) -c $< -o $@

$(KERNEL_ELF): $(OBJS) scripts/kernel.ld | $(BUILD)
>$(LD) $(LDFLAGS) $(OBJS) -o $@

$(KERNEL_BIN): $(KERNEL_ELF)
>$(OBJCOPY) -O binary $< $@
>@sz=$$(stat -c%s $@); max=$$(( $(KSECT) * 512 )); \
> test $$sz -le $$max || (echo "[ASSERT FAIL] kernel.bin=$$sz 超过 KSECT*512=$$max"; exit 1)

image: $(BOOT_BIN) $(KERNEL_BIN)
>dd if=/dev/zero of=$(IMAGE) bs=512 count=2880 status=none
>dd if=$(BOOT_BIN) of=$(IMAGE) conv=notrunc status=none
>dd if=$(KERNEL_BIN) of=$(IMAGE) bs=512 seek=1 conv=notrunc status=none
>@echo "[OK] image built: $(IMAGE)"

run: image
>$(QEMU) -drive format=raw,file=$(IMAGE) -serial stdio

# 使用 --foreground 与 -k 防止卡死，同时关闭图形显示并直接抓串口日志
smoke: image
>@rm -f $(BUILD)/smoke.log
>@timeout --foreground -k 1s 3s $(QEMU) -drive format=raw,file=$(IMAGE) -display none -serial file:$(BUILD)/smoke.log -monitor none -no-reboot -no-shutdown || true
>@echo "===== smoke log (3s) ====="
>@cat $(BUILD)/smoke.log 2>/dev/null || echo "[empty log]"
>@echo "===== end smoke log ====="

debug: image
>$(QEMU) -drive format=raw,file=$(IMAGE) -serial stdio -s -S -no-reboot -no-shutdown -d int,cpu_reset

clean:
>rm -rf $(BUILD)
