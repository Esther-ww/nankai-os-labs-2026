#include <riscv.h>

    .text
    .altmacro
    .align 2

    .macro SAVE_ALL
    LOCAL _restore_kernel_sp
    LOCAL _save_context

    # 用户态进入：sp 换成内核栈，sscratch 保存用户 sp。
    # 内核态进入：sscratch 原来为 0，交换后 sp 为 0。
    csrrw sp, sscratch, sp
    bnez sp, _save_context

_restore_kernel_sp:
    # 内核态进入时，取回原来的内核 sp。
    csrr sp, sscratch

_save_context:
    # trapframe：32 个通用寄存器槽位 + 4 个 CSR 槽位。
    addi sp, sp, -36 * REGBYTES

    STORE x0,  0*REGBYTES(sp)
    STORE x1,  1*REGBYTES(sp)
    # x2（原 sp）稍后从 sscratch 读取。
    STORE x3,  3*REGBYTES(sp)
    STORE x4,  4*REGBYTES(sp)
    STORE x5,  5*REGBYTES(sp)
    STORE x6,  6*REGBYTES(sp)
    STORE x7,  7*REGBYTES(sp)
    STORE x8,  8*REGBYTES(sp)
    STORE x9,  9*REGBYTES(sp)
    STORE x10, 10*REGBYTES(sp)
    STORE x11, 11*REGBYTES(sp)
    STORE x12, 12*REGBYTES(sp)
    STORE x13, 13*REGBYTES(sp)
    STORE x14, 14*REGBYTES(sp)
    STORE x15, 15*REGBYTES(sp)
    STORE x16, 16*REGBYTES(sp)
    STORE x17, 17*REGBYTES(sp)
    STORE x18, 18*REGBYTES(sp)
    STORE x19, 19*REGBYTES(sp)
    STORE x20, 20*REGBYTES(sp)
    STORE x21, 21*REGBYTES(sp)
    STORE x22, 22*REGBYTES(sp)
    STORE x23, 23*REGBYTES(sp)
    STORE x24, 24*REGBYTES(sp)
    STORE x25, 25*REGBYTES(sp)
    STORE x26, 26*REGBYTES(sp)
    STORE x27, 27*REGBYTES(sp)
    STORE x28, 28*REGBYTES(sp)
    STORE x29, 29*REGBYTES(sp)
    STORE x30, 30*REGBYTES(sp)
    STORE x31, 31*REGBYTES(sp)

    # 读取原 sp，并将 sscratch 清零。
    # 后续若在内核中再次发生陷阱，就继续使用当前内核栈。
    csrrw s0, sscratch, x0
    csrr s1, sstatus
    csrr s2, sepc
    csrr s3, 0x143                 # stval
    csrr s4, scause

    STORE s0,  2*REGBYTES(sp)
    STORE s1, 32*REGBYTES(sp)
    STORE s2, 33*REGBYTES(sp)
    STORE s3, 34*REGBYTES(sp)
    STORE s4, 35*REGBYTES(sp)
    .endm

    .macro RESTORE_ALL
    LOCAL _restore_context

    #lab3：恢复上下文，并扩充为支持用户态/内核态返回
    #lab5 function1 YOUR CODE

    LOAD s1, 32*REGBYTES(sp)
    LOAD s2, 33*REGBYTES(sp)

    # SPP=1：返回内核态；SPP=0：返回用户态。
    andi s0, s1, SSTATUS_SPP

    # 返回内核态时保持 sscratch 为 0。
    csrw sscratch, x0
    bnez s0, _restore_context

    # 返回用户态时，保存下次陷阱入口需要的内核栈顶。
    addi s0, sp, 36 * REGBYTES
    csrw sscratch, s0

_restore_context:
    csrw sstatus, s1
    csrw sepc, s2

    # 恢复通用寄存器。
    # s0、s1、s2 作为临时寄存器使用后，也在这里恢复。
    LOAD x1,  1*REGBYTES(sp)
    LOAD x3,  3*REGBYTES(sp)
    LOAD x4,  4*REGBYTES(sp)
    LOAD x5,  5*REGBYTES(sp)
    LOAD x6,  6*REGBYTES(sp)
    LOAD x7,  7*REGBYTES(sp)
    LOAD x8,  8*REGBYTES(sp)
    LOAD x9,  9*REGBYTES(sp)
    LOAD x10, 10*REGBYTES(sp)
    LOAD x11, 11*REGBYTES(sp)
    LOAD x12, 12*REGBYTES(sp)
    LOAD x13, 13*REGBYTES(sp)
    LOAD x14, 14*REGBYTES(sp)
    LOAD x15, 15*REGBYTES(sp)
    LOAD x16, 16*REGBYTES(sp)
    LOAD x17, 17*REGBYTES(sp)
    LOAD x18, 18*REGBYTES(sp)
    LOAD x19, 19*REGBYTES(sp)
    LOAD x20, 20*REGBYTES(sp)
    LOAD x21, 21*REGBYTES(sp)
    LOAD x22, 22*REGBYTES(sp)
    LOAD x23, 23*REGBYTES(sp)
    LOAD x24, 24*REGBYTES(sp)
    LOAD x25, 25*REGBYTES(sp)
    LOAD x26, 26*REGBYTES(sp)
    LOAD x27, 27*REGBYTES(sp)
    LOAD x28, 28*REGBYTES(sp)
    LOAD x29, 29*REGBYTES(sp)
    LOAD x30, 30*REGBYTES(sp)
    LOAD x31, 31*REGBYTES(sp)

    # 最后恢复 sp，避免前面的 LOAD 使用错误的栈地址。
    LOAD x2, 2*REGBYTES(sp)
    .endm

    .globl __alltraps
__alltraps:
    SAVE_ALL

    #lab3：将 trapframe 地址作为参数，调用 C 函数 trap
    #lab5 function1 2413685
    move a0, sp
    jal trap

    # trap 返回后，sp 仍指向当前 trapframe。

    .globl __trapret
__trapret:
    RESTORE_ALL
    sret

    .globl forkrets
forkrets:
    # 新进程首次运行：a0 为其 trapframe 地址。
    move sp, a0
    j __trapret