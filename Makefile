.RECIPEPREFIX = >
CC      := gcc
LD      := ld
NASM    := nasm
OBJCOPY := objcopy
QEMU    := qemu-system-i386

CFLAGS  := -m32 -ffreestanding -fno-pie -fno-stack-protector \
           -nostdlib -fno-builtin -Wall -Wextra -Iinclude -MMD -MP
LDFLAGS := -m elf_i386 -T arch/vmlinuz.lds -nostdlib

BUILD      := build
BOOT_SRC   := boot/boot.asm
STUB_SRC   := boot/stub.asm
BOOT_BIN   := $(BUILD)/boot.bin
STUB_BIN   := $(BUILD)/stub.bin
KERNEL_ELF := $(BUILD)/kernel.elf
KERNEL_BIN := $(BUILD)/kernel.bin
IMAGE      := $(BUILD)/os.img

KSECT ?= 127

$(shell mkdir -p $(BUILD))

C_SRCS := $(wildcard kernel/*.c)
A_SRCS := $(wildcard kernel/*.asm)
C_OBJS := $(patsubst kernel/%.c,$(BUILD)/%.o,$(C_SRCS))
A_OBJS := $(patsubst kernel/%.asm,$(BUILD)/%.o,$(A_SRCS))
OBJS   := $(A_OBJS) $(C_OBJS)
DEPS   := $(OBJS:.o=.d)

.PHONY: all boot kernel kernel-bin image run smoke debug clean

all: image

-include $(DEPS)

boot: $(BOOT_BIN) $(STUB_BIN)

$(BOOT_BIN): $(BOOT_SRC) | $(BUILD)
>$(NASM) -f bin $< -o $@
>@test $$(stat -c%s $@) -eq 512 || (echo "[ASSERT FAIL] boot.bin 不是 512 字节"; exit 1)
>@xxd -s 510 -l 2 $@ | grep -qi "55aa\|aa55" || (echo "[ASSERT FAIL] 缺少 0xAA55"; exit 1)

$(STUB_BIN): $(STUB_SRC) | $(BUILD)
>$(NASM) -f bin $< -o $@
>@sz=$$(stat -c%s $@); test $$sz -le 512 || (echo "[ASSERT FAIL] stub.bin 超过 512 字节"; exit 1); \
> if [ $$sz -lt 512 ]; then dd if=/dev/zero bs=1 count=$$((512 - sz)) status=none >> $@; fi

kernel: $(KERNEL_BIN)
kernel-bin: kernel

$(BUILD)/%.o: kernel/%.c | $(BUILD)
>$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: kernel/%.asm | $(BUILD)
>$(NASM) -f elf32 $< -o $@

$(KERNEL_ELF): $(OBJS) arch/vmlinuz.lds | $(BUILD)
>$(LD) $(LDFLAGS) $(OBJS) -o $@

$(KERNEL_BIN): $(KERNEL_ELF)
>$(OBJCOPY) -O binary $< $@
>@sz=$$(stat -c%s $@); max=$$(( $(KSECT) * 512 )); \
> test $$sz -le $$max || (echo "[ASSERT FAIL] kernel.bin=$$sz 超过 KSECT*512=$$max"; exit 1)

image: boot kernel
>dd if=/dev/zero of=$(IMAGE) bs=512 count=2048 status=none
>dd if=$(BOOT_BIN) of=$(IMAGE) bs=512 count=1 conv=notrunc status=none
>dd if=$(STUB_BIN) of=$(IMAGE) bs=512 seek=1 count=1 conv=notrunc status=none
>dd if=$(KERNEL_BIN) of=$(IMAGE) bs=512 seek=2 conv=notrunc status=none
>@echo "[make] $(IMAGE) ready"

run: image
>bash ./run.sh

smoke: image
>@rm -f $(BUILD)/smoke.log
>@timeout --foreground -k 1s 3s $(QEMU) -drive format=raw,file=$(IMAGE) -display none -serial file:$(BUILD)/smoke.log -monitor none -no-reboot -no-shutdown || true
>@echo "===== smoke log (3s) ====="
>@cat $(BUILD)/smoke.log 2>/dev/null || echo "[empty log]"
>@echo "===== end smoke log ====="

debug: image
>$(QEMU) -drive format=raw,file=$(IMAGE) -serial stdio -s -S -no-reboot -no-shutdown -d int,cpu_reset

clean:
>rm -f $(BUILD)/*
