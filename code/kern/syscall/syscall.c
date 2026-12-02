#include <unistd.h>
#include <proc.h>
#include <syscall.h>
#include <trap.h>
#include <stdio.h>
#include <pmm.h>
#include <assert.h>
#include <error.h>

//lab5 function1 2413685

/* 分发表在函数定义之前，因此需要提前声明。 */
static int sys_exit(uint64_t arg[]);
static int sys_fork(uint64_t arg[]);
static int sys_wait(uint64_t arg[]);
static int sys_exec(uint64_t arg[]);
static int sys_yield(uint64_t arg[]);
static int sys_kill(uint64_t arg[]);
static int sys_getpid(uint64_t arg[]);
static int sys_putc(uint64_t arg[]);
static int sys_pgdir(uint64_t arg[]);

static int (*syscalls[])(uint64_t arg[]) = {
    [SYS_exit]   = sys_exit,
    [SYS_fork]   = sys_fork,
    [SYS_wait]   = sys_wait,
    [SYS_exec]   = sys_exec,
    [SYS_yield]  = sys_yield,
    [SYS_kill]   = sys_kill,
    [SYS_getpid] = sys_getpid,
    [SYS_putc]   = sys_putc,
    [SYS_pgdir]  = sys_pgdir,
};

#define NUM_SYSCALLS (sizeof(syscalls) / sizeof(syscalls[0]))

/* 退出当前进程，arg[0] 为退出码。 */
static int
sys_exit(uint64_t arg[])
{
    return do_exit((int)arg[0]);
}

/* 复制当前进程，继承当前用户栈指针及陷阱上下文。 */
static int
sys_fork(uint64_t arg[])
{
    struct trapframe *tf = current->tf;
    return do_fork(0, tf->gpr.sp, tf);
}

/* 等待子进程，用户指针的合法性由 do_wait 检查。 */
static int
sys_wait(uint64_t arg[])
{
    return do_wait((int)arg[0], (int *)arg[1]);
}

/* 替换进程映像，用户参数的合法性由 do_execve 检查。 */
static int
sys_exec(uint64_t arg[])
{
    return do_execve((const char *)arg[0],
                     (size_t)arg[1],
                     (unsigned char *)arg[2],
                     (size_t)arg[3]);
}

/* 主动请求重新调度。 */
static int
sys_yield(uint64_t arg[])
{
    return do_yield();
}

/* 请求终止指定 PID 的进程。 */
static int
sys_kill(uint64_t arg[])
{
    return do_kill((int)arg[0]);
}

/* 获取当前进程 PID。 */
static int
sys_getpid(uint64_t arg[])
{
    return current->pid;
}

/* 向控制台输出一个字符。 */
static int
sys_putc(uint64_t arg[])
{
    cputchar((int)arg[0]);
    return 0;
}

/* 打印页表信息。 */
static int
sys_pgdir(uint64_t arg[])
{
    print_pgdir();
    return 0;
}

/*
 * 本实验的系统调用约定：
 *   a0：系统调用号
 *   a1～a5：最多五个参数
 *   a0：返回值
 */
void
syscall(void)
{
    assert(current != NULL);
    assert(current->tf != NULL);

    struct trapframe *tf = current->tf;
    uint64_t num = tf->gpr.a0;
    uint64_t arg[5] = {
        tf->gpr.a1,
        tf->gpr.a2,
        tf->gpr.a3,
        tf->gpr.a4,
        tf->gpr.a5,
    };

    /* 非法编号、未实现的调用统一返回 -E_INVAL。 */
    int ret = -E_INVAL;

    if (num < NUM_SYSCALLS && syscalls[num] != NULL) {
        ret = syscalls[num](arg);
    }

    /* 将有符号返回值写回用户态可见的 a0。 */
    tf->gpr.a0 = (intptr_t)ret;
}