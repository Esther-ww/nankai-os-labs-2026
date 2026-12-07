#include <defs.h>
#include <mmu.h>
#include <memlayout.h>
#include <clock.h>
#include <trap.h>
#include <riscv.h>
#include <stdio.h>
#include <assert.h>
#include <console.h>
#include <vmm.h>
#include <kdebug.h>
#include <unistd.h>
#include <syscall.h>
#include <error.h>
#include <sched.h>
#include <sync.h>
#include <sbi.h>
#include <proc.h>

#define TICK_NUM 100

/*
 * 初始化异常入口。
 *
 * 内核执行期间 sscratch 为 0。
 * 返回用户态时，RESTORE_ALL 会将内核栈顶写入 sscratch。
 */
void
idt_init(void)
{
    extern void __alltraps(void);

    write_csr(sscratch, 0);
    write_csr(stvec, &__alltraps);

    /* 允许内核在完成合法性检查后访问用户内存。 */
    set_csr(sstatus, SSTATUS_SUM);
}

/* 判断异常发生前是否处于内核态。 */
bool
trap_in_kernel(struct trapframe *tf)
{
    return (tf->status & SSTATUS_SPP) != 0;
}

void
print_trapframe(struct trapframe *tf)
{
    cprintf("trapframe at %p\n", tf);
    print_regs(&tf->gpr);
    cprintf("  status   0x%016lx\n", (unsigned long)tf->status);
    cprintf("  epc      0x%016lx\n", (unsigned long)tf->epc);
    cprintf("  tval     0x%016lx\n", (unsigned long)tf->tval);
    cprintf("  cause    0x%016lx\n", (unsigned long)tf->cause);
}

void
print_regs(struct pushregs *gpr)
{
    cprintf("  zero     0x%016lx\n", (unsigned long)gpr->zero);
    cprintf("  ra       0x%016lx\n", (unsigned long)gpr->ra);
    cprintf("  sp       0x%016lx\n", (unsigned long)gpr->sp);
    cprintf("  gp       0x%016lx\n", (unsigned long)gpr->gp);
    cprintf("  tp       0x%016lx\n", (unsigned long)gpr->tp);
    cprintf("  t0       0x%016lx\n", (unsigned long)gpr->t0);
    cprintf("  t1       0x%016lx\n", (unsigned long)gpr->t1);
    cprintf("  t2       0x%016lx\n", (unsigned long)gpr->t2);
    cprintf("  s0       0x%016lx\n", (unsigned long)gpr->s0);
    cprintf("  s1       0x%016lx\n", (unsigned long)gpr->s1);
    cprintf("  a0       0x%016lx\n", (unsigned long)gpr->a0);
    cprintf("  a1       0x%016lx\n", (unsigned long)gpr->a1);
    cprintf("  a2       0x%016lx\n", (unsigned long)gpr->a2);
    cprintf("  a3       0x%016lx\n", (unsigned long)gpr->a3);
    cprintf("  a4       0x%016lx\n", (unsigned long)gpr->a4);
    cprintf("  a5       0x%016lx\n", (unsigned long)gpr->a5);
    cprintf("  a6       0x%016lx\n", (unsigned long)gpr->a6);
    cprintf("  a7       0x%016lx\n", (unsigned long)gpr->a7);
    cprintf("  s2       0x%016lx\n", (unsigned long)gpr->s2);
    cprintf("  s3       0x%016lx\n", (unsigned long)gpr->s3);
    cprintf("  s4       0x%016lx\n", (unsigned long)gpr->s4);
    cprintf("  s5       0x%016lx\n", (unsigned long)gpr->s5);
    cprintf("  s6       0x%016lx\n", (unsigned long)gpr->s6);
    cprintf("  s7       0x%016lx\n", (unsigned long)gpr->s7);
    cprintf("  s8       0x%016lx\n", (unsigned long)gpr->s8);
    cprintf("  s9       0x%016lx\n", (unsigned long)gpr->s9);
    cprintf("  s10      0x%016lx\n", (unsigned long)gpr->s10);
    cprintf("  s11      0x%016lx\n", (unsigned long)gpr->s11);
    cprintf("  t3       0x%016lx\n", (unsigned long)gpr->t3);
    cprintf("  t4       0x%016lx\n", (unsigned long)gpr->t4);
    cprintf("  t5       0x%016lx\n", (unsigned long)gpr->t5);
    cprintf("  t6       0x%016lx\n", (unsigned long)gpr->t6);
}

extern struct mm_struct *check_mm_struct;

//lab3 请补充你在lab3中的代码

/*
 * 处理基础 Lab5 无法恢复的异常：
 * 用户异常结束当前进程，内核异常停止内核并输出诊断。
 */
static void
trap_error(struct trapframe *tf, const char *message, int error_code)
{
    print_trapframe(tf);

    if (trap_in_kernel(tf) || current == NULL) {
        panic("%s in kernel", message);
    }

    cprintf("Process %d: %s\n", current->pid, message);
    do_exit(error_code);

    /* 正常实现的 do_exit 不会返回。 */
    panic("do_exit returned unexpectedly");
}

/* 处理中断。 */
void
interrupt_handler(struct trapframe *tf)
{
    /* scause 最高位表示中断，其余位为中断编号。 */
    uintptr_t irq = tf->cause &
                    (~((uintptr_t)1 << (sizeof(uintptr_t) * 8 - 1)));

    switch (irq) {
    case IRQ_S_TIMER:
        /* 必须先设置下一次时钟事件。 */
        clock_set_next_event();
        ticks++;

        /*
         * 每 TICK_NUM 次时钟中断请求一次调度。
         * 实际进程切换由 trap 返回路径或 cpu_idle 完成。
         */
        if (ticks % TICK_NUM == 0 && current != NULL) {
            current->need_resched = 1;
        }
        break;

    case IRQ_S_SOFT:
        /* 清除 supervisor software interrupt pending。 */
        clear_csr(sip, MIP_SSIP);
        break;

    default:
        print_trapframe(tf);
        panic("Unhandled interrupt: %lu", (unsigned long)irq);
    }
}

//lab5 function1 2413685 update exception_handler

/* 处理同步异常，包括用户系统调用。 */
void
exception_handler(struct trapframe *tf)
{
    switch (tf->cause) {
    case CAUSE_USER_ECALL:
        /*
         * ecall 为 4 字节。
         * 必须先推进 epc，再执行 syscall：
         * exec 成功时可能重新设置 trapframe 的程序入口。
         */
        tf->epc += 4;
        syscall();
        break;

    case CAUSE_FETCH_PAGE_FAULT:
    case CAUSE_LOAD_PAGE_FAULT:
    case CAUSE_STORE_PAGE_FAULT:
        /*
         * 基础 Lab5 由装载过程预先建立用户页面。
         * 此处尚不提供按需分配、换页或 COW 恢复。
         */
        trap_error(tf, "page fault", -E_FAULT);
        break;

    case CAUSE_FETCH_ACCESS:
    case CAUSE_LOAD_ACCESS:
    case CAUSE_STORE_ACCESS:
        trap_error(tf, "access fault", -E_FAULT);
        break;

    case CAUSE_MISALIGNED_FETCH:
    case CAUSE_MISALIGNED_LOAD:
    case CAUSE_MISALIGNED_STORE:
        trap_error(tf, "misaligned address", -E_FAULT);
        break;

    case CAUSE_ILLEGAL_INSTRUCTION:
        trap_error(tf, "illegal instruction", -E_INVAL);
        break;

    case CAUSE_BREAKPOINT:
        /*
         * 普通断点不作为系统调用处理。
         * 本版与手册中由 kernel_execve 主动跳转
         * __trapret 的启动方案配合。
         */
        trap_error(tf, "breakpoint", -E_INVAL);
        break;

    default:
        trap_error(tf, "unhandled exception", -E_INVAL);
        break;
    }
}

static inline void
trap_dispatch(struct trapframe *tf)
{
    if ((intptr_t)tf->cause < 0) {
        interrupt_handler(tf);
    } else {
        exception_handler(tf);
    }
}

/*
 * 陷阱的 C 入口。
 *
 * 汇编入口保存现场后调用这里；
 * 返回后由 RESTORE_ALL 恢复现场，并通过 sret 返回。
 */
void
trap(struct trapframe *tf)
{
    if (current == NULL) {
        trap_dispatch(tf);
    } else {
        struct trapframe *otf = current->tf;
        current->tf = tf;

        bool in_kernel = trap_in_kernel(tf);

        trap_dispatch(tf);

        current->tf = otf;

        if (!in_kernel) {
            if (current->flags & PF_EXITING) {
                do_exit(-E_KILLED);
            }

            if (current->need_resched) {
                schedule();
            }
        }
    }
}