/* include/intr.h —— 中断号常量、C 侧入口声明与"保存现场"的栈布局
 *
 * intr.asm 的栈布局（regs 指向第 0 项，单位 4 字节）：
 *   [0]  gs        [1]  fs        [2]  es        [3]  ds
 *   [4]  edi       [5]  esi       [6]  ebp       [7]  esp(压栈时的值，无意义)
 *   [8]  ebx       [9]  edx       [10] ecx       [11] eax
 *   [12] 中断号    [13] 错误码
 *   [14] eip       [15] cs        [16] eflags
 *   [17] 用户 esp  [18] 用户 ss   （只有发生特权级切换时才存在）
 *
 * 注意事项：
 *   1) 8/10-14/17 等异常由 CPU 自带错误码，intr.asm 不能再补 0，否则整栈错位；
 *   2) #PF 的错误码在 [13]，出错线性地址要读 CR2，不在栈上；
 *   3) 中断返回统一用 iret，用户态返回要求 TSS.esp0 正确。
 */
#ifndef INTR_H
#define INTR_H

#include <stdint.h>

#define IRQ_BASE 32u

/* 保存现场后的 C 入口；regs 见上方布局表 */
void intr_handler(uint32_t no, uint32_t *regs);

/* 需要单独处理、报告里要演示的向量号 */
#define INT_DE 0u        /* 除零 */
#define INT_UD 6u        /* 无效指令 */
#define INT_DF 8u        /* 双重故障 */
#define INT_GP 13u       /* 通用保护 */
#define INT_PF 14u       /* 缺页：错误码在栈上，故障地址读 CR2 */

#endif /* INTR_H */
