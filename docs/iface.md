# K1 内核接口与物理内存布局约定 (iface.md)

## 1. 唯一物理内存布局表

| 区域 | 物理地址 | 大小/范围 | 说明 |
|---|---|---|---|
| BIOS 引导扇区加载地址 | 0x00007C00 | 512 B | BIOS 将 boot.bin 加载到此并跳转，末尾必须为 0xAA55 |
| E820 内存探测结果缓冲区 | 0x00008000 | 预留 4 KB | 实模式 int 15h, eax=0xE820 写入；记录 count + 条目数组 |
| 内核临时加载/跳板区 | 0x00010000 | 按内核大小预留 | boot 阶段通过 int 13h 读入，再搬运或跳转；不得与 E820 区重叠 |
| 内核最终链接/加载地址 | 0x00100000 | ≤ 1 MB | kernel.ld 中 `. = 0x100000;`；内核镜像不得越过 0x200000 |
| 页目录 Page Directory | 0x00200000 | 4 KB（4K 对齐） | CR3 指向此物理地址；恒等映射页表可预留 0x201000–0x20F000 |
| 内核栈顶 | 0x00300000 | 向下增长 | 初始 esp=0x300000；建议栈区 0x2F0000–0x300000 |
| 物理页帧管理区 | ≥ 0x00400000 | 依 E820 可用内存 | pmm_init 时扣除内核、页表、栈和保留区后纳入位图 |

## 2. 编译与链接参数（所有 C 文件统一）

-m32 -ffreestanding -fno-pie -fno-stack-protector -nostdlib -fno-builtin -Wall -Wextra

链接：ld -m elf_i386 -T scripts/kernel.ld -nostdlib

## 3. 关键约定

- 页大小：4096 字节（4 KB）
- 内核镜像范围：0x100000–0x200000，禁止越界覆盖 0x200000 页目录
- 内核代码段选择子：0x08
- 内核数据段选择子：0x10
- 用户代码段选择子：0x1B（DPL3）
- 用户数据段选择子：0x23（DPL3）
- TSS 选择子：0x28
- 页表项权限位：P=0x001, RW=0x002, US=0x004
- 分配失败返回值：pmm_alloc_frame 返回 0；kmalloc 返回 NULL；map_page 返回 -1

## 4. 确认记录

- A（boot 负责人）确认：boot.asm 的加载地址、内核读取地址与跳转地址与本表一致。
- 确认日期：____
- 签名/备注：____

## 5. 交接接口与待确认项（按人交接）

- A -> C：`paging_map()` 最终签名、页目录物理地址 0x200000、内核栈顶值
- B -> C：`console.h`、`kbd_getchar()` 约定（D5 交实现），shell 禁止直接读 0x60
- A -> B：`KERNEL_SECTORS` 值、加载地址 0x100000、`entry.asm` 栈顶值、`vmlinux.lds`
- 说明：当前链接脚本路径为 `scripts/kernel.ld`；若 A 使用 `vmlinux.lds`，需在群里确认统一命名。
