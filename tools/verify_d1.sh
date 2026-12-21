#!/bin/bash
# tools/verify_d1.sh —— D1 出口核对（只查机器可判定的部分）
# 用法：在仓库根目录执行  bash tools/verify_d1.sh
# 输出：PASS / FAIL / SKIP（SKIP = 对应文件还没落地，说明那人没交付）

cd "$(dirname "$0")/.." || exit 2
PASS=0; FAIL=0; SKIP=0
ok() { printf 'PASS  %s\n' "$1"; PASS=$((PASS + 1)); }
no() { printf 'FAIL  %s  <- %s\n' "$1" "$2"; FAIL=$((FAIL + 1)); }
sk() { printf 'SKIP  %s  <- %s\n' "$1" "$2"; SKIP=$((SKIP + 1)); }
sec() { printf '\n== %s ==\n' "$1"; }

# ---------- 0 构建冒烟（C 负责）----------
sec "0 构建冒烟"
if [ -f Makefile ]; then
    if make -n boot kernel image run debug >/dev/null 2>&1; then
        ok "Makefile 五个目标都能展开"
    else
        no "Makefile 目标" "make -n 失败，检查 boot/kernel/image/run/debug"
    fi
else
    sk "Makefile" "C 未提交 Makefile"
fi

# ---------- A 引导扇区 ----------
sec "A 引导扇区（A 负责）"
if [ -f build/boot.bin ]; then
    sz=$(stat -c%s build/boot.bin 2>/dev/null)
    [ "$sz" = "512" ] && ok "boot.bin 恰好 512 字节" || no "boot.bin 大小" "实际 ${sz} 字节"
    sign=$(od -An -tx1 -j510 -N2 build/boot.bin | tr -d ' \n')
    [ "$sign" = "55aa" ] && ok "偏移 510 处是 55 AA" || no "引导签名" "读到的 2 字节是 ${sign}"
else
    sk "boot.bin" "A 还没构建出 build/boot.bin"
fi

if [ -f boot/boot.asm ] && [ -f Makefile ]; then
    a=$(grep -Eo 'KERNEL_SECTORS[[:space:]]+equ[[:space:]]+[0-9]+' boot/boot.asm | grep -Eo '[0-9]+$' | head -1)
    b=$(grep -Eo 'KSECT[[:space:]]*[:?]?=[[:space:]]*[0-9]+' Makefile | grep -Eo '[0-9]+$' | head -1)
    if [ -n "$a" ] && [ -n "$b" ]; then
        [ "$a" = "$b" ] && ok "boot 与 Makefile 的扇区数一致（$a）" \
                        || no "扇区数不一致" "boot=$a Makefile=$b，内核变大后会只读一半"
    else
        sk "扇区数一致性" "没找到 KERNEL_SECTORS / KSECT 定义"
    fi
    grep -q '0x7C00' boot/boot.asm && ok "boot.asm 使用 org 0x7C00" || no "org" "没找到 0x7C00"
else
    sk "boot.asm 扇区数/org" "文件缺失"
fi

if [ -f build/os.img ] && [ -f build/boot.bin ]; then
    if cmp -s -n 512 build/boot.bin build/os.img; then
        ok "os.img 前 512 字节就是 boot.bin"
    else
        no "镜像拼装" "boot.bin 没写到 os.img 的 0 扇区"
    fi
    if [ -f build/kernel.bin ]; then
        if cmp -s -n 16 build/kernel.bin <(dd if=build/os.img bs=512 skip=2 count=1 2>/dev/null); then
            ok "os.img 第 1 扇区起始 16 字节 = kernel.bin 头"
        else
            no "内核落盘位置" "os.img 第 1 扇区不是 kernel.bin 开头"
        fi
        ks=$(grep -Eo 'KSECT[[:space:]]*[:?]?=[[:space:]]*[0-9]+' Makefile 2>/dev/null | grep -Eo '[0-9]+$' | head -1)
        if [ -n "$ks" ]; then
            limit=$((ks * 512))
            ksz=$(stat -c%s build/kernel.bin)
            [ "$ksz" -le "$limit" ] && ok "kernel.bin($ksz) 未超过读取上限($limit)" \
                                    || no "内核超过读取上限" "$ksz > $limit，必须同时改 KSECT 与 KERNEL_SECTORS"
        fi
    fi
else
    sk "镜像拼装" "还没有 build/os.img"
fi

# ---------- B 中断与输出 ----------
sec "B 输出与中断（B 负责）"
if [ -f kernel/printf.c ] && [ -f tests/test_printf.c ]; then
    mkdir -p build
    if gcc -Wall -Wextra -O2 -Iinclude tests/test_printf.c kernel/printf.c -o build/test_printf 2>build/cc_printf.log; then
        if ./build/test_printf >build/test_printf.log 2>&1; then
            ok "printf 单元测试全通过（$(tail -1 build/test_printf.log)）"
        else
            no "printf 单元测试" "$(grep -c FAIL build/test_printf.log) 个用例失败，见 build/test_printf.log"
        fi
    else
        no "printf 测试编译" "看 build/cc_printf.log"
    fi
    if gcc -m32 -ffreestanding -fno-pie -fno-stack-protector -nostdlib -fno-builtin \
           -Wall -Wextra -Iinclude -c kernel/printf.c -o build/printf.o 2>build/cc_kernel.log; then
        if [ -s build/cc_kernel.log ]; then
            no "printf 内核编译有警告" "$(head -3 build/cc_kernel.log)"
        else
            ok "printf 用内核选项编译零警告"
        fi
    else
        no "printf 内核编译失败" "看 build/cc_kernel.log"
    fi
else
    sk "printf" "文件缺失"
fi

if [ -f kernel/intr.asm ]; then
    if nasm -f elf32 kernel/intr.asm -o build/intr.o 2>build/nasm.log; then
        ok "intr.asm 汇编通过"
        n=$(nm build/intr.o | grep -c ' T ')
        [ "$n" = "48" ] && ok "48 个全局入口（isr0-31 + irq0-15）" || no "入口数量" "实际 $n"
        # 有错误码的异常只能压一次（中断号），不能再补 0
        p13=$(objdump -d -Mintel build/intr.o | awk '/<isr13>:/{f=1;next} /^$/{f=0} f&&/push/{c++} END{print c+0}')
        p14=$(objdump -d -Mintel build/intr.o | awk '/<isr14>:/{f=1;next} /^$/{f=0} f&&/push/{c++} END{print c+0}')
        [ "$p13" = "1" ] && [ "$p14" = "1" ] && ok "isr13/isr14 只压中断号（栈不会错位）" \
                                            || no "错误码异常栈布局" "isr13 push=$p13 isr14 push=$p14，应为 1"
        p1=$(objdump -d -Mintel build/intr.o | awk '/<isr1>:/{f=1;next} /^$/{f=0} f&&/push/{c++} END{print c+0}')
        [ "$p1" = "2" ] && ok "无错误码异常压 0 + 中断号" || no "普通异常栈布局" "isr1 push=$p1，应为 2"
        # 公共入口取中断号的偏移必须是 0x30
        objdump -d -Mintel build/intr.o | grep -q '\[esp+0x30\]' \
            && ok "公共入口按 [esp+0x30] 取中断号" || no "公共入口偏移" "没找到 [esp+0x30]"
    else
        no "intr.asm 汇编" "看 build/nasm.log"
    fi
else
    sk "intr.asm" "文件缺失"
fi

# ---------- C 头文件与接口 ----------
sec "C 头文件与接口（C 负责）"
hdr_bad=0
for h in include/*.h; do
    [ -e "$h" ] || continue
    base=$(basename "$h")
    echo "#include \"$base\"" > build/hdr_test.c
    gcc -m32 -ffreestanding -nostdlib -Iinclude -fsyntax-only build/hdr_test.c 2>/dev/null || { hdr_bad=$((hdr_bad + 1)); echo "      $base 单独无法编译"; }
done
if ls include/*.h >/dev/null 2>&1; then
    [ "$hdr_bad" = "0" ] && ok "所有头文件可独立 include（无循环依赖）" || no "头文件独立性" "$hdr_bad 个失败"
else
    sk "头文件" "include/ 为空"
fi

# ---------- 内核链接卫生 ----------
sec "内核链接卫生（三人共担）"
if [ -f build/kernel.elf ]; then
    und=$(nm build/kernel.elf | awk '$1=="U"{print $2}' | grep -vE '^(console_puts|console_putc|intr_handler)$' | tr '\n' ' ')
    [ -z "$und" ] && ok "kernel.elf 没有意外未定义符号" || no "未定义符号" "出现了：$und（可能偷偷链接了 libc）"
else
    sk "kernel.elf 未定义符号" "还没有链接产物"
fi

printf '\n---- 汇总：PASS %d / FAIL %d / SKIP %d ----\n' "$PASS" "$FAIL" "$SKIP"
[ "$FAIL" = "0" ] || exit 1
