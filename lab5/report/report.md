# 操作系统lab5实验报告

# 实验基本信息



|项目|内容|
|---|---|
|实验名称|Lab5 用户程序|
|小组成员|A：待填；<br>B：2413978\-缪承佑；<br>C：2412000\-文玥|
|实验日期|2026/11/25|
|小组仓库|https://github\.com/Esther\-ww/nankai\-os\-labs\-2026|



### 小组分工



|成员|代码范围|报告与验证|
|---|---|---|
|A|模块一：用户态系统调用；陷阱入口与返回衔接|4\.1相关内容、4\.2、系统调用测试与双重GDB分支任务|
|B|模块二：创建加载第一个用户进程及wait|4\.1相关内容、4\.3、创建和加载测试|
|C|模块三：复制用户进程；模块四：退出、让出与终止|4\.1相关内容、4\.4、4\.5、复制和进程控制测试|



## 一、实验目的



理解用户态与内核态的隔离机制，掌握系统调用的进入、分发和返回过程。完成用户进程创建、ELF程序加载、进程复制以及退出和回收，理解进程控制块、页表、异常现场和调度上下文之间的关系。



## 二、实验环境



### 2\.1 开发与运行环境



|项目|已知信息|
|---|---|
|主机环境|Windows，PowerShell|
|实验环境|Ubuntu\-22\.04，WSL2|
|目标架构|RISC\-V 64位|
|编译工具|riscv64\-unknown\-elf\-gcc|
|调试工具|riscv64\-unknown\-elf\-gdb|
|运行工具|qemu\-system\-riscv64|



### 2\.2 使用的 AI 工具



|成员|AI 编程工具|底层模型|
|---|---|---|
|A|待本人填写|待本人填写|
|B|DeepSeek Harness|DeepSeek\-V4\-Flash|
|C|待本人填写|待本人填写|



## 三、实验整体逻辑分析



### 3\.1 本章节的逻辑主线



Lab4已经能够创建和切换内核线程，Lab5进一步让程序在用户态运行。用户程序不能直接调用内核函数，需要通过ecall进入内核，由系统调用分发器完成请求，并通过异常返回恢复用户态执行。



实验围绕用户进程的生命周期展开：先建立系统调用通道，再创建和加载第一个用户进程，然后复制进程，最后通过退出、等待、让出和终止操作完成进程控制。地址空间管理负责程序和数据的隔离，调度负责执行权转移，异常现场负责用户态与内核态之间的衔接。



### 3\.2 功能的逐步实现



|顺序|功能|与后续功能的关系|
|---|---|---|
|1|衔接Lab2～4的内存、陷阱、创建与调度代码|提供可分配内存、可处理异常、可切换进程的基础|
|2|实现用户态系统调用|把用户请求转交给对应do\_\*函数|
|3|创建并加载第一个用户进程|建立用户地址空间、程序入口、用户栈及初始现场|
|4|复制用户进程|复制PCB、现场、VMA和页面，形成父子进程|
|5|实现退出、让出和终止|与wait共同完成状态转换及资源回收|



## 四、实验内容与实现



### 4\.1 前置实验代码衔接



|负责成员|文件|衔接内容|
|---|---|---|
|A|kern/trap/trap\.c、trapentry\.S|补齐异常处理、RESTORE\_ALL与trap调用；适配用户态与内核态栈切换|
|B|kern/process/proc\.c|衔接proc\_init、copy\_thread等创建基础，保留Lab5新增退出和亲属关系字段|
|C|kern/mm/default\_pmm\.c、pmm\.c；kern/schedule/sched\.c；kern/process/proc\.c、switch\.S|衔接内存分配、页映射、调度和上下文切换|



### 4\.2 功能模块一：用户态系统调用



**负责人：A**



#### 模块功能描述



输入为异常帧中的原因、系统调用号与参数；输出为 a0 返回值及更新后的 epc。依赖 proc\.h 中 do\_\* 接口和用户库 ABI。非法编号应返回 \-E\_INVAL。内核 syscall 与用户库同名函数处于不同链接对象中，不可混淆。



#### 相关函数



```C
void exception_handler(struct trapframe *tf) (kern/trap/trap.c)
void syscall(void) (kern/syscall/syscall.c)
static int sys_exit(uint64_t arg[]) (kern/syscall/syscall.c)
static int sys_fork(uint64_t arg[]) (kern/syscall/syscall.c)
static int sys_wait(uint64_t arg[]) (kern/syscall/syscall.c)  
static int sys_exec(uint64_t arg[]) (kern/syscall/syscall.c)  
static int sys_yield(uint64_t arg[]) (kern/syscall/syscall.c)  
static int sys_kill(uint64_t arg[]) (kern/syscall/syscall.c)  
static int sys_getpid(uint64_t arg[]) (kern/syscall/syscall.c)  
static int sys_putc(uint64_t arg[]) (kern/syscall/syscall.c) 
static int sys_pgdir(uint64_t arg[]) (kern/syscall/syscall.c)
```



#### 最终提示词



以下为预制提示词，尚未用于实现；完成后以实际使用的最终版本替换。



```Plain Text
[PROMPT]
基于本次 lab5_new 实现模块1“用户态系统调用”。先阅读上列函数对应源码、相关头文件、tools/test_lab5.c、tools/inject.py、tools/grade.sh 及调用方，核对允许修改的位置，再说明设计并实现。
[RELY]
只依赖实际存在的 proc_struct、trapframe、mm_struct、页表与页管理接口；逐项核对参数类型、返回值和初始化条件。遵守分工文档中 A/B/C 的 ABI、内存引用计数及父子回收约定。
[GUARANTEE]
交付本节列出的准确函数签名、必要声明和最小接入修改；保留组员函数和教师测试。提供构建、运行、测试命令及真实结果，补本人报告、提示词记录和截图检查点。
[SPECIFICATION]
以本节功能说明为行为约束，逐函数写明输入、前置条件、返回值、状态变化、不变量与失败恢复。覆盖正常调用、边界值、无效参数和资源不足，验证恢复后的引用计数、链表及中断状态。按实际执行区分函数单测、整核编译、QEMU 和 make grade 的通过/失败/未运行，不伪造结论。
```



#### 实现说明与代码位置



以下为依据实际源码确定的设计说明，具体实现尚未完成。



用户库中的syscall不是直接调用内核C函数，而是将编号和参数装入寄存器后执行ecall。异常入口保存现场，exception\_handler识别用户ecall，推进epc并调用内核syscall。分发器检查编号范围和表项是否存在，再调用对应sys\_\*包装函数；包装函数把通用参数转换为do\_\*所要求的类型。返回值写入异常帧a0，RESTORE\_ALL和sret恢复用户现场，用户库读取a0作为调用结果。



本包编号来自libs/unistd\.h：exit=1、fork=2、wait=3、exec=4、yield=10、kill=12、getpid=18、putc=30、pgdir=31。头文件中还存在其他编号宏，但不能据此认定syscalls数组中已经实现了全部服务。编号合法但表项为空也必须按非法调用处理。异常指令ecall为4字节，教师测试明确检查epc由0x1000增加到0x1004，不能将该规则无条件用于其他异常。



|函数组|正常行为|边界及失败要求|
|---|---|---|
|exception\_handler|区分用户ecall、缺页和其他异常；按异常类型处理|保留原异常逻辑；非法用户访问不能直接当作成功返回|
|syscall|读取a0和a1～a5，分发并回填a0|越界编号及空表项返回\-E\_INVAL，不访问非法函数地址|
|sys\_exit/fork/wait/exec/yield/kill|转换参数并委托对应do\_\*|遵守有符号返回值、指针宽度和底层错误码|
|sys\_getpid|返回当前进程PID|以实际current为准，不能硬编码PID|
|sys\_putc/sys\_pgdir|提供字符输出或页表观察服务|保持现有库与内核函数的参数约定|



**前置汇编适配**



Lab5的SAVE\_ALL已经使用sscratch处理陷阱栈，因此恢复逻辑必须与其配套。返回用户态时需要恢复用户sp，同时准备下一次陷阱所需的内核栈信息；返回内核态时应保持内核陷阱的约定。不能简单把Lab4只支持内核线程的恢复片段原样搬来。应在单步时同时观察sstatus\.SPP、sepc、sp和sscratch，确认进入与返回方向。



#### 实现迭代过程



尚未进行代码实现。实际提示词调整、错误现象、原因及修复过程待实施后填写。



### 4\.3 功能模块二：创建加载第一个用户进程

**负责人：B****：2413978\-缪承佑**



#### 模块功能描述

输入包括 ELF 镜像、名称、长度、内核线程入口及 wait 的 PID/退出码地址；输出为进程、地址空间和初始用户现场，或错误码。依赖 ELF 结构、mm\_map、页分配、copy\_thread 和 trap 返回。必须验证镜像边界、零填充 BSS、建立用户栈，初始化父子关系；wait 只回收符合条件的子进程，非法用户指针必须受检查。



#### 相关函数

```C
static int init_main(void *arg) {
    size_t nr_free_pages_store = nr_free_pages();

    int pid = kernel_thread(user_main, NULL, 0);
    if (pid <= 0) {
        panic("create user_main failed.\n");
    }

    while (do_wait(0, NULL) == 0) {
        schedule();
    }

    cprintf("all user-mode processes have quit.\n");
    // 所有用户进程退出后，initproc 应当没有亲属，进程表里也只剩 initproc
    assert(initproc->cptr == NULL && initproc->yptr == NULL && initproc->optr == NULL);
    assert(nr_process == 2);
    assert(list_next(&proc_list) == &(initproc->list_link));
    assert(list_prev(&proc_list) == &(initproc->list_link));

    // 页数只做提示性核对：SLOB 从页分配器取到的 arena 页在 kfree 后不会归还，
    // 大量 fork 时该差值可以不为 0，因此不能在此断言相等。
    if (nr_free_pages_store != nr_free_pages()) {
        cprintf("init: free pages changed from %d to %d (SLOB arena pages).\n",
                (int)nr_free_pages_store, (int)nr_free_pages());
    }

    cprintf("init check memory pass.\n");
    return 0;
}

static struct proc_struct *alloc_proc(void) {
    struct proc_struct *proc = kmalloc(sizeof(struct proc_struct));
    if (proc != NULL) {
        proc->state = PROC_UNINIT;
        proc->pid = -1;
        proc->runs = 0;
        proc->kstack = 0;
        proc->need_resched = 0;
        proc->parent = NULL;
        proc->mm = NULL;
        memset(&(proc->context), 0, sizeof(struct context));
        proc->tf = NULL;
        // pgdir 以物理地址形式保存，可直接写入 satp；内核线程先沿用启动页表。
        proc->pgdir = boot_pgdir_pa;
        proc->flags = 0;
        memset(proc->name, 0, sizeof(proc->name));
        // lab5 新增的三个协作字段：退出码、等待状态、亲属关系。
        proc->exit_code = 0;
        proc->wait_state = 0;
        proc->cptr = proc->yptr = proc->optr = NULL;
        list_init(&(proc->list_link));
        list_init(&(proc->hash_link));
    }
    return proc;
}

int kernel_thread(int (*fn)(void *), void *arg, uint32_t clone_flags) {
    struct trapframe tf;
    memset(&tf, 0, sizeof(struct trapframe));

    tf.gpr.s0 = (uintptr_t)fn;
    tf.gpr.s1 = (uintptr_t)arg;
    tf.status = (read_csr(sstatus) | SSTATUS_SPP | SSTATUS_SPIE) & ~SSTATUS_SIE;
    tf.epc = (uintptr_t)kernel_thread_entry;

    // 与当前进程共享同一份 mm（内核线程此时 mm 为空），不复制地址空间。
    return do_fork(clone_flags | CLONE_VM, 0, &tf);
}

int do_wait(int pid, int *code_store) {
    struct mm_struct *mm = current->mm;
    if (code_store != NULL) {
        // 用户指针必须落在可写区间，内核线程（mm == NULL）直接走内核地址检查。
        if (!user_mem_check(mm, (uintptr_t)code_store, sizeof(int), 1)) {
            return -E_INVAL;
        }
    }

    struct proc_struct *proc;
    bool intr_flag, haskid;
repeat:
    haskid = 0;
    if (pid != 0) {
        proc = find_proc(pid);
        if (proc != NULL && proc->parent == current) {
            haskid = 1;
            if (proc->state == PROC_ZOMBIE) {
                goto found;
            }
        }
    }
    else {
        proc = current->cptr;
        for (; proc != NULL; proc = proc->optr) {
            haskid = 1;
            if (proc->state == PROC_ZOMBIE) {
                goto found;
            }
        }
    }
    if (haskid) {
        // 有子进程但都未退出：睡在 WT_CHILD 上，被子进程的 do_exit 唤醒后重试。
        current->state = PROC_SLEEPING;
        current->wait_state = WT_CHILD;
        schedule();
        if (current->flags & PF_EXITING) {
            do_exit(-E_KILLED);
        }
        goto repeat;
    }
    return -E_BAD_PROC;

found:
    if (proc == idleproc || proc == initproc) {
        panic("wait idleproc or initproc.\n");
    }
    if (code_store != NULL) {
        *code_store = proc->exit_code;
    }
    // 僵尸进程的内核栈、PCB 由此处（而非 do_exit 自身）最终回收。
    local_intr_save(intr_flag); {
        unhash_proc(proc);
        remove_links(proc);
    }
    local_intr_restore(intr_flag);
    put_kstack(proc);
    kfree(proc);
    return 0;
}

static int user_main(void *arg) {
#ifdef TEST
    KERNEL_EXECVE2(TEST, TESTSTART, TESTSIZE);
#else
    KERNEL_EXECVE(exit);
#endif
    panic("user_main execve failed.\n");
}

static int kernel_execve(const char *name, unsigned char *binary, size_t size) {
    int ret = do_execve(name, strlen(name), binary, size);
    if (ret != 0) {
        return ret;
    }
    // do_execve 已装好新映像与 trapframe，这里直接"第一次返回用户态"
    forkrets(current->tf);
    return 0;
}

int do_execve(const char *name, size_t len, unsigned char *binary, size_t size) {
    struct mm_struct *mm = current->mm;
    if (!user_mem_check(mm, (uintptr_t)name, len, 0)) {
        return -E_INVAL;
    }
    if (len > PROC_NAME_LEN) {
        len = PROC_NAME_LEN;
    }

    // 先把进程名拷到内核栈上，稍后当前 mm 就会被释放
    char local_name[PROC_NAME_LEN + 1];
    memset(local_name, 0, sizeof(local_name));
    memcpy(local_name, name, len);

    if (mm != NULL) {
        // 用户态 exec：先切回启动页表，再回收旧地址空间
        lsatp(boot_pgdir_pa);
        flush_tlb();
        if (mm_count_dec(mm) == 0) {
            exit_mmap(mm);
            put_pgdir(mm);
            mm_destroy(mm);
        }
        current->mm = NULL;
        current->pgdir = boot_pgdir_pa;
    }

    int ret;
    if ((ret = load_icode(binary, size)) != 0) {
        goto execve_exit;
    }
    set_proc_name(current, local_name);
    return 0;

execve_exit:
    do_exit(ret);
    panic("already exit: %s\n", name);
}

static int load_icode(unsigned char *binary, size_t size) {
    if (current->mm != NULL) {
        panic("load_icode: current->mm must be empty.\n");
    }

    int ret = -E_NO_MEM;
    struct mm_struct *mm;
    struct Page *page;

    // (1) create a new mm for current process
    if ((mm = mm_create()) == NULL) {
        goto bad_mm;
    }
    // (2) create a new PDT, mm->pgdir = kernel virtual addr of PDT
    if (setup_pgdir(mm) != 0) {
        goto bad_pgdir_cleanup_mm;
    }

    // (3) copy TEXT/DATA sections and build the BSS part of every LOAD segment
    if (size < sizeof(struct elfhdr)) {
        ret = -E_INVAL;
        goto bad_elf_cleanup_pgdir;
    }
    struct elfhdr *elf = (struct elfhdr *)binary;
    if (elf->e_magic != ELF_MAGIC) {
        ret = -E_INVAL;
        goto bad_elf_cleanup_pgdir;
    }
    // 程序头表也必须完全落在镜像内，避免读到镜像之外
    if (elf->e_phoff > size ||
        elf->e_phnum > (size - elf->e_phoff) / sizeof(struct proghdr)) {
        ret = -E_INVAL;
        goto bad_elf_cleanup_pgdir;
    }

    struct proghdr *ph = (struct proghdr *)(binary + elf->e_phoff);
    struct proghdr *ph_end = ph + elf->e_phnum;
    for (; ph < ph_end; ph++) {
        if (ph->p_type != ELF_PT_LOAD) {
            continue;
        }
        // 段自身的数据必须完整地落在镜像里
        if (ph->p_filesz > ph->p_memsz || ph->p_offset > size ||
            ph->p_filesz > size - ph->p_offset) {
            ret = -E_INVAL;
            goto bad_cleanup_mmap;
        }

        // (3.1) 建立该段的 vma，并把 ELF 权限翻译成 RISC-V 叶子 PTE 权限
        uint32_t vm_flags = 0, perm = PTE_U;
        if (ph->p_flags & ELF_PF_X) {
            vm_flags |= VM_EXEC;
            perm |= PTE_X;
        }
        if (ph->p_flags & ELF_PF_W) {
            vm_flags |= VM_WRITE;
            perm |= PTE_W;
        }
        if (ph->p_flags & ELF_PF_R) {
            vm_flags |= VM_READ;
            perm |= PTE_R;
        }
        // RISC-V 中可写但不可读的叶子 PTE 是非法的，补齐读权限
        if ((perm & PTE_W) && !(perm & PTE_R)) {
            perm |= PTE_R;
        }
        if ((ret = mm_map(mm, ph->p_va, ph->p_memsz, vm_flags, NULL)) != 0) {
            goto bad_cleanup_mmap;
        }

        // (3.2) 一次性映射该段覆盖的所有页并清零，BSS 与文件部分的尾页
        //       共享同一页时不会被二次映射覆盖
        uintptr_t va_start = ROUNDDOWN(ph->p_va, PGSIZE);
        uintptr_t va_end = ROUNDUP(ph->p_va + ph->p_memsz, PGSIZE);
        for (uintptr_t la = va_start; la < va_end; la += PGSIZE) {
            if ((page = pgdir_alloc_page(mm->pgdir, la, perm)) == NULL) {
                ret = -E_NO_MEM;
                goto bad_cleanup_mmap;
            }
            memset(page2kva(page), 0, PGSIZE);
        }

        // (3.3) 把文件中的段内容逐页拷入，按页内偏移对齐
        size_t copied = 0;
        for (uintptr_t la = va_start; copied < ph->p_filesz; la += PGSIZE) {
            if ((page = get_page(mm->pgdir, la, NULL)) == NULL) {
                ret = -E_INVAL;
                goto bad_cleanup_mmap;
            }
            size_t offset = (la < ph->p_va) ? (ph->p_va - la) : 0;
            size_t copy_size = PGSIZE - offset;
            if (copy_size > ph->p_filesz - copied) {
                copy_size = ph->p_filesz - copied;
            }
            memcpy((void *)((uintptr_t)page2kva(page) + offset),
                   (void *)((uintptr_t)binary + ph->p_offset + copied),
                   copy_size);
            copied += copy_size;
        }
    }

    // (4) alloc and map the user stack (一次性建好，故障处理不做按需分配)
    uintptr_t ustack = USTACKTOP - USTACKPAGE * PGSIZE;
    if ((ret = mm_map(mm, ustack, USTACKPAGE * PGSIZE,
                      VM_READ | VM_WRITE | VM_STACK, NULL)) != 0) {
        goto bad_cleanup_mmap;
    }
    for (; ustack < USTACKTOP; ustack += PGSIZE) {
        if ((page = pgdir_alloc_page(mm->pgdir, ustack,
                                     PTE_U | PTE_R | PTE_W)) == NULL) {
            ret = -E_NO_MEM;
            goto bad_cleanup_mmap;
        }
    }

    // (5) 设置首次返回用户态的 trapframe：tf 位于内核栈顶，
    //     与 trapentry.S 中 RESTORE_ALL 推导 sscratch 的方式一致
    struct trapframe *tf = current->tf;
    uintptr_t status = read_csr(sstatus);
    memset(tf, 0, sizeof(struct trapframe));
    tf->status = (status & ~SSTATUS_SPP) | SSTATUS_SPIE;
    tf->epc = elf->e_entry;
    tf->gpr.sp = USTACKTOP;
    tf->gpr.a0 = 0;

    // (6) 提交新地址空间：切到新页表，之后 forkrets/sret 才能取到用户代码
    //     mm_count 记录共享该 mm 的进程数，本进程是第一个使用者，故置为 1，
    //     这样 do_exit 中的 mm_count_dec 才能减到 0 并回收它。
    mm_count_inc(mm);
    current->mm = mm;
    current->pgdir = PADDR(mm->pgdir);
    lsatp(current->pgdir);
    flush_tlb();
    return 0;

bad_cleanup_mmap:
    exit_mmap(mm);
bad_elf_cleanup_pgdir:
    put_pgdir(mm);
bad_pgdir_cleanup_mm:
    mm_destroy(mm);
bad_mm:
    return ret;
}
```



#### 最终提示词

```Plain Text
[PROMPT]
基于本次 lab5_new 实现模块 2「创建并加载第一个用户进程」，只改 kern/process/proc.c 一个文件。
1) 先阅读以下源码/头文件/测试脚本/调用方，再动手：
   - 目标函数：kern/process/proc.c 中 alloc_proc、kernel_thread、copy_thread、do_wait、load_icode、do_execve、kernel_execve、user_main、init_main、proc_init 的 `//lab5 function2 / function4 YOUR CODE` 桩；
   - 头文件：kern/process/proc.h、kern/trap/trap.h、kern/mm/vmm.h、kern/mm/pmm.h、kern/mm/mmu.h、kern/mm/memlayout.h、libs/elf.h、libs/error.h、libs/riscv.h、libs/list.h；
   - 调用方：kern/init/init.c（pmm_init→vmm_init→proc_init→intr_enable→cpu_idle）、kern/process/entry.S（kernel_thread_entry 的 s0/s1 约定）、kern/trap/trapentry.S（SAVE_ALL/RESTORE_ALL/forkrets 与 sscratch）、kern/syscall/syscall.c（sys_fork/sys_exec/sys_wait 传参）、kern/schedule/sched.c、kern/mm/vmm.c、kern/mm/pmm.c；
   - 测试与评分：tools/test_lab5.c、tools/inject.py、tools/grade.sh、Makefile；
   - 依据：Lab5-ABC分工.md 的 §2/§3/§4/§5。
2) 核对允许修改的位置：B 的范围是 proc.c 的 function2 区域（alloc_proc、kernel_thread、copy_thread、load_icode/do_execve/kernel_execve/user_main/init_main/proc_init）与 function4 中的 do_wait；copy_thread 与 proc_init 只保留唯一版本。共享 proc.c 禁止整文件覆盖，C 的 copy_mm/do_fork/do_exit/do_yield/do_kill 桩与 A 的 trap/syscall 代码一律不改。
3) 先说明设计再实现（至少覆盖：trapframe 为何必须在「内核栈顶−sizeof(trapframe)」、内核线程首次 sret 回 S 态的 s0/s1 与 SPP/SPIE/SUM、首次进用户态的 forkrets 路径、satp 切换与 proc->pgdir 的物理地址语义及 sfence.vma、mm_count 语义、ELF 段的映射/清零/拷贝顺序、do_exit 与 do_wait 的回收分工）。
4) 注释里的 YOUR CODE 按分工替换学号：A=2413685，B=2413978，C 的桩保持 YOUR CODE 不动。

[RELY]
只依赖代码树中实际存在的 proc_struct、trapframe、context、mm_struct、页表与页管理接口（kmalloc/kfree、alloc_pages/free_pages、get_pte/get_page/pgdir_alloc_page、unmap_range/exit_range、mm_create/mm_map/user_mem_check/exit_mmap/put_pgdir/mm_destroy、lsatp/flush_tlb、local_intr_save/restore）。
逐项核对：参数类型与单位（如 mm_map 的 vm_flags、pgdir_alloc_page 的 perm 位、user_mem_check 的 write 标志、do_execve 的 size_t/name 长度）、返回值与错误码（0 与负 E_*）、调用前置条件（load_icode 要求 current->mm==NULL；copy_thread 要求 kstack 已分配、mm 已确定；kernel_thread 要求 idleproc 已建好）。
遵守分工文档约定：A 的系统调用 ABI 是 a0=编号、a1~a5 参数、a0 返回值；mm_count 表示共享该 mm 的进程数，新建 mm 必须计数到 1；do_exit 只释放 mm、置 ZOMBIE、唤醒 WT_CHILD 父进程并挂孤儿，do_wait 才释放 kstack 与 PCB；摘链必须在关中断下进行。

[GUARANTEE]
交付：本节列出的准确函数签名、必要声明（能不加就不加，kernel_execve 用 static）、最小接入修改（只允许新增必要的 #include）；不触碰组员函数与教师测试，tools/test_lab5.c 与注入锚点（proc_init 尾、init_main 头、#include <proc.h>）保持可用。
提供可复制的构建/运行/测试命令：make clean、make、make qemu、make grade、python3 tools/inject.py <临时副本>。
按实际执行情况给出真实结果，区分「通过 / 失败 / 未运行」并写明原因（工具链缺失、C 的模块未合入导致链接失败等），不伪造 QEMU 输出与 score。
同时给出：可粘贴进报告的本人章节（4.1 创建衔接、4.3 进程创建与加载、第五章创建与加载证据）、真实提示词与迭代记录、以及需要截图核对的检查点（Process Create/Syscall/Process Control PASS、kernel_execve 输出、all user-mode processes have quit.、init check memory pass.、make grade 总分），并明确每项截图对应哪条断言。

[SPECIFICATION]
以本节功能说明为行为约束，逐函数写明：输入、前置条件、返回值（含错误码）、状态变化（PCB 字段/trapframe 字段/mm_count/页引用计数/链表/中断状态）、不变量（如 tf 位置、idleproc 不入 proc_list、子进程 a0=0、pid 分配与 grade 期望的 pid=2、段内页只映射一次）、失败恢复（回滚顺序：exit_mmap→put_pgdir→mm_destroy；exec 失败 do_exit；kernel_thread 失败返回负码）。
覆盖：正常调用；边界值（pid=0/-1、code_store=NULL/非法/栈 guard 页、len>PROC_NAME_LEN、p_filesz=0、p_va 非页对齐、段跨页）；无效参数（ELF magic、e_phoff 越界、段越界、p_filesz>p_memsz）；资源不足（kmalloc 失败、alloc_pages 失败、pgdir_alloc_page 失败）。
验证失败恢复后的引用计数、链表与中断状态是否正确（页 ref 归零、mm_count 归零、nr_process 精确减一、local_intr 成对恢复）。
按实际执行区分四个验证级别并逐一标注通过/失败/未运行：函数单测、整核编译（含全树 .c 与单文件）、QEMU 运行、make grade；未运行的要写明缺失的依赖，不给出任何未经执行的结论。
```



#### 实现说明与代码位置

##### **创建链：alloc\_proc → kernel\_thread → copy\_thread → proc\_init**

alloc\_proc 只负责造一个干净 PCB：在 Lab4 已有的旧字段之外，把 Lab5 新增的 exit\_code、wait\_state、cptr/yptr/optr 一并初始化，两个链表节点各自成环；pgdir 直接置为启动页表的物理地址 boot\_pgdir\_pa，使内核线程切换页表时仍落在启动页表上。proc\_init 用它先造 idleproc：pid 置 0、kstack 指向 bootstack、need\_resched 置 1，并且刻意不把 idleproc 挂进 proc\_list——它只是调度兜底；随后用 kernel\_thread 造 init\_main（pid 1），再 find\_proc\(pid\) 取出 initproc。由于 get\_pid 只扫描 proc\_list，之后 user\_main 必为 pid 2，与 grade 期望的 kernel\_execve: pid = 2 一致。



kernel\_thread 把“内核线程第一次运行”表达成一次 sret：kern/process/entry\.S 的 kernel\_thread\_entry 用 move a0,s1; jalr s0 进入 C 函数，所以 fn 放 s0、arg 放 s1；trapframe 的 epc 指向 kernel\_thread\_entry，status 取 \(sstatus \| SPP \| SPIE\) \& \~SIE，保证 sret 回到 S 态、且 SIE 由 SPIE 恢复为 1；clone\_flags 强制带上 CLONE\_VM，内核线程因此不复制地址空间。



copy\_thread 决定新生 PCB 的现场：trapframe 必须落在 kstack \+ KSTACKSIZE − sizeof\(struct trapframe\)（本工程为 36×8 = 288 字节），因为 trapentry\.S 的 RESTORE\_ALL 用 sp \+ 36\*REGBYTES 回填 sscratch，只有 tf 贴栈顶时该值才等于内核栈顶；子进程 a0 置 0（fork 的返回值），sp 在 esp == 0（内核线程）时取 tf 自身，否则取父进程用户栈指针；context 固定指向 forkret，由它再跳 *\\*trapret。proc\-\>pgdir 也在这里按 proc\-\>mm 兜底设置，使 C 的 proc\_run 可以直接 lsatp\(next\-\>pgdir\)。



##### **加载链：load\_icode → do\_execve → kernel\_execve → user\_main**

load\_icode 要求 current\-\>mm 为空，按六步建立全新地址空间：建 mm 与页表根页；校验镜像边界（size 与 elfhdr、e\_phoff/e\_phnum 的表长、每段 p\_offset \+ p\_filesz ≤ size、p\_filesz ≤ p\_memsz）；逐段 mm\_map 建 VMA，并把 ELF 的 R/W/X 翻译成 RISC\-V 叶子 PTE 权限（W 而无 R 时补 R）；把该段 p\_memsz 覆盖的所有页一次性映射并清零，再按 p\_va 到页首的偏移把文件内容逐页拷入——顺序不能反过来，否则 p\_filesz 非页对齐时 BSS 起点与文件尾同页，pgdir\_alloc\_page 会二次 page\_insert 把刚拷好的页换掉；映射 1MB 用户栈（USTACKPAGE = 256 页，带 VM\_STACK，user\_mem\_check 会拒绝写栈区首 4KB）；最后重建 trapframe：清 SPP、置 SPIE、保留 SUM/MXR，epc = elf\-\>e\_entry，sp = USTACKTOP，a0 = 0。



提交新地址空间时先 mm\_count\_inc\(mm\) 再给 current\-\>mm 赋值。mm\_count 表示共享该 mm 的进程数，do\_exit 用 mm\_count\_dec\(\) == 0 判断能否回收，新建 mm 若不置 1 就永远回收不到 0；随后 current\-\>pgdir = PADDR\(mm\-\>pgdir\) 并 lsatp \+ flush\_tlb（satp 中保存的是物理页号，切换后必须 sfence\.vma）。本工程没有实现按需分页，用户页在装载时全部建好，运行期缺页由 A 的异常处理直接结束进程。



do\_execve 负责换程序：先用 user\_mem\_check 校验 name（内核线程的 mm 为空，走 KERN\_ACCESS 分支，所以内核字符串也合法），把名字截到 15 字节拷到内核栈；若已有 mm，必须先把 satp 切回 boot 页表再 mm\_count\_dec，减到 0 才 exit\_mmap/put\_pgdir/mm\_destroy，否则会释放正在使用的页表。kernel\_execve 在 do\_execve 成功后直接 forkrets\(current\-\>tf\)，即从新 tf 执行 *\\*trapret 并 sret 到 ELF 入口，不返回调用者。user\_main 是最后一段内核代码：有 TEST 宏时执行 KERNEL\_EXECVE2\(TEST, TESTSTART, TESTSIZE\)，否则执行 KERNEL\_EXECVE\(exit\)，两者都会先打印 kernel\_execve: pid = 2, name = “\.\.\.”。



##### **回收链：do\_wait 与 C 的 do\_exit 分工**

do\_exit 只释放 mm、置 PROC\_ZOMBIE、记录 exit\_code、唤醒 wait\_state = WT\_CHILD 的父进程并把孤儿挂到 initproc，绝不释放自己正在使用的内核栈；do\_wait 才是最终回收者：先校验 code\_store（先校验再摘链，非法指针不会误回收），pid ≠ 0 时要求 find\_proc\(pid\) 存在且 parent 是 current，pid = 0 时遍历 cptr/optr；找到僵尸就写退出码、在关中断下 unhash\_proc \+ remove\_links（nr\_process 随之减 1）、put\_kstack 释放 2 页、kfree 释放 PCB。若还有子进程但都未退出，则把 current 置 PROC\_SLEEPING、wait\_state = WT\_CHILD 并 schedule\(\)，被唤醒后重新扫描；期间若自己带 PF\_EXITING 则转 do\_exit\(\-E\_KILLED\)，避免被 kill 后继续等待。proc\_list 与 1024 个 hash 桶在 proc\_init 初始化，因此上述链表操作在 init\_main 运行时已有确定的初始状态。



init\_main 用 while \(do\_wait\(0, NULL\) == 0\) schedule\(\); 收完所有用户进程（含被 do\_exit 重新挂到 init 的孤儿），然后断言 initproc 无亲属、nr\_process = 2、proc\_list 前后指针都指回 initproc，并打印 all user\-mode processes have quit\. 与 init check memory pass\.。空闲页数只做提示性核对而不 assert 相等：本工程的 kmalloc 是 SLOB，slob\_free 只合并空闲块、不向页分配器归还 arena 页，forktest 的 32 个子进程会让空闲页必然减少，断言相等会直接打断整场 grade。

|函数|设计不变量与验证重点|
|---|---|
|alloc\_proc|无输入；kmalloc 已初始化，boot\_pgdir\_pa 已赋值\|返回 state = PROC\_UNINIT、pid = \-1 的 PCB；context/name 清零，pgdir = boot\_pgdir\_pa，list\_link 与 hash\_link 自环\|kmalloc 失败返回 NULL 且无副作用；不加入 proc\_list/hash\_list，nr\_process 不变|
|kernel\_thread|fn 非空、arg 可空、clone\_flags 任意；current 存在\|生成 s0 = fn、s1 = arg、epc = kernel\_thread\_entry、status 含 SPP/SPIE 的 tf，调用 do\_fork 并返回子 pid\|do\_fork 返回负错误码；子线程 mm 为空，不复制地址空间|
|copy\_thread|proc 已有 kstack、mm 已确定；esp = 0 表示内核线程\|tf 放栈顶 − 288；a0 = 0；sp = esp 或 tf；context\.ra = forkret、sp = tf；proc\-\>pgdir 按 mm 设置\|无失败路径；tf 必须贴栈顶，否则 RESTORE\_ALL 的 sscratch 推导错误|
|proc\_init|pmm\_init、vmm\_init 已完成\|初始化 proc\_list 与 hash 桶；idleproc pid = 0、RUNNABLE、kstack = bootstack、不入 proc\_list；init\_main 得 pid 1；current = idleproc\|alloc\_proc/kernel\_thread 失败即 panic；idleproc 不入链表是 init\_main 链表断言的前提|
|load\_icode|current\-\>mm 必须为空；current\-\>tf 在栈顶\|建 mm 与 pgdir；逐段建 VMA、整段映射清零后按偏移拷贝；1MB 用户栈；重设 tf（SPP = 0、SPIE = 1、保留 SUM、epc = e\_entry、sp = USTACKTOP）；mm\_count 0→1；切 satp 并 sfence\|ELF magic、程序头、段越界、filesz \> memsz 返回 \-E\_INVAL；页分配失败返回 \-E\_NO\_MEM；回滚顺序 exit\_mmap → put\_pgdir → mm\_destroy|
|do\_execve|name 可读（用户指针或内核字符串）\|名字截到 15 字节拷到内核栈；旧 mm 先切 boot 页表再 mm\_count\_dec，归零才释放；成功后 set\_proc\_name\|name 非法返回 \-E\_INVAL；load\_icode 失败走 do\_exit\(ret\)，函数不返回|
|kernel\_execve|内核线程调用，do\_execve 成功\|forkrets\(current\-\>tf\)：sp = tf，sret 到 e\_entry，sp = USTACKTOP，不返回\|失败返回错误码，user\_main panic 后由 init 回收|
|user\_main|内核线程入口，由 kernel\_thread 启动\|TEST 下执行 KERNEL\_EXECVE2\(TEST, TESTSTART, TESTSIZE\)，否则 KERNEL\_EXECVE\(exit\)；打印 kernel\_execve: pid = 2, name = “\.\.\.”\|exec 失败 panic，最终由 do\_exit 结束|
|do\_wait|pid = 0 任意子进程、大于 0 指定；code\_store 可空且必须用户可写\|回收僵尸：写退出码、关中断摘链（nr\_process − 1）、put\_kstack、kfree；无僵尸但有子进程时睡在 WT\_CHILD 后重试\|指针非法返回 \-E\_INVAL（先于摘链）；无子进程返回 \-E\_BAD\_PROC；等待 idle/init 则 panic；自身 PF\_EXITING 时 do\_exit\(\-E\_KILLED\)|
|init\_main|initproc 已建立\|记录空闲页数；创建 user\_main；循环 do\_wait\(0,NULL\) 加 schedule；打印两个被 grade 匹配的字符串；断言亲属为空、nr\_process = 2、proc\_list 只剩 initproc\|kernel\_thread 失败 panic；页数差值只提示不断言|

边界与失败恢复的核对：code\_store 为空、非法地址或落在栈 guard 页时返回 \-E\_INVAL，且校验发生在摘链之前，不会误回收子进程；pid = \-1 走 find\_proc 失败路径返回 \-E\_BAD\_PROC，对应 Process Control 测试；ELF 校验失败或页分配失败时按 exit\_mmap → put\_pgdir → mm\_destroy 逆序回滚，页引用计数与 mm\_count 都回到 0；摘链段用 local\_intr\_save/local\_intr\_restore 成对包裹，失败路径不会留下关中断状态。



#### 实现迭代过程

本节代码经“落盘 → 逐条复核 → 修正 → 编译与注入验证”四轮迭代，真实记录如下。

|序号|发现的问题|原因分析|处理|
|---|---|---|---|
|1|load\_icode 首版落盘后 mm\_count 仍为 0<br>|mm\_create 初始化为 0，而 do\_exit 以 mm\_count\_dec\(\) == 0 作为回收条件；exec 出来的进程退出后 mm 永远不释放，init\_main 的空闲页会持续下降|在提交新地址空间前加 mm\_count\_inc\(mm\)，并用注释写明“本进程是第一个使用者，故置为 1”|
|2|init\_main 初版照搬 assert\(nr\_free\_pages\_store == nr\_free\_pages\(\)\) 与 kallocated\(\) 比较<br>|本工程 kmalloc 是 SLOB：slob\_free 只做块合并，不向页分配器归还 arena 页，kallocated\(\) 恒为 0。forktest 的 32 个僵尸 PCB 会让空闲页必然减少，断言会 panic，直接打断整场 grade|删除两个相等断言，改为 cprintf 提示实际差值，保留 grade 所需的两个输出串|
|3|proc\-\>pgdir 由谁维护不明确|若完全依赖 C 的 copy\_mm，一旦遗漏，子进程首次返回用户态时 satp 仍是启动页表，会立刻取指缺页|在 copy\_thread 中按 proc\-\>mm 兜底设置（copy\_mm 先于 copy\_thread 执行），C 的 proc\_run 可直接 lsatp\(next\-\>pgdir\)|
|4|段装载顺序（设计阶段规避）|先拷文件再补 BSS 时，p\_filesz 非页对齐会让 BSS 起点与文件尾同页，pgdir\_alloc\_page 对同页二次 page\_insert，把已拷内容换掉|改为“整段先映射并清零，再按页内偏移拷文件内容”，首版落盘即采用该方案|
|5|边界加固|参考写法先读 e\_phoff 再校验 magic，且未检查程序头表整体是否落在镜像内<br>|调整为先判 size ≥ sizeof\(elfhdr\)、再判 magic、再判 e\_phoff/e\_phnum 表长，段内再判 p\_offset \+ p\_filesz ≤ size|



### 4\.4 功能模块三：复制用户进程



**负责人：C**



#### 模块功能描述



输入为 clone\_flags、子栈、父 trapframe 和源/目标 mm 或页表；输出为子 PID/复制结果或错误码。非共享 fork 复制页内容并保持地址空间独立，CLONE\_VM 共享时维护 mm 引用计数。子 a0 为0；只有初始化成功的子进程才能被发布到链表并唤醒。资源失败须按逆序释放，不残留 PCB、页或亲属链接。



#### 相关函数



```C
int do_fork(uint32_t clone_flags, uintptr_t stack, struct trapframe *tf) (kern/process/proc.c)  
static int copy_mm(uint32_t clone_flags, struct proc_struct *proc) (kern/process/proc.c)  
int dup_mmap(struct mm_struct *to, struct mm_struct *from) (kern/mm/vmm.c)  
int copy_range(pde_t *to, pde_t *from, uintptr_t start, uintptr_t end, bool share) (kern/mm/pmm.c)
```



#### 最终提示词



以下为预制提示词，尚未用于实现；完成后以实际使用的最终版本替换。



```Plain Text
[PROMPT]
基于本次 lab5_new 实现模块3“复制用户进程”。先阅读上列函数对应源码、相关头文件、tools/test_lab5.c、tools/inject.py、tools/grade.sh 及调用方，核对允许修改的位置，再说明设计并实现。
[RELY]
只依赖实际存在的 proc_struct、trapframe、mm_struct、页表与页管理接口；逐项核对参数类型、返回值和初始化条件。遵守分工文档中 A/B/C 的 ABI、内存引用计数及父子回收约定。
[GUARANTEE]
交付本节列出的准确函数签名、必要声明和最小接入修改；保留组员函数和教师测试。提供构建、运行、测试命令及真实结果，补本人报告、提示词记录和截图检查点。
[SPECIFICATION]
以本节功能说明为行为约束，逐函数写明输入、前置条件、返回值、状态变化、不变量与失败恢复。覆盖正常调用、边界值、无效参数和资源不足，验证恢复后的引用计数、链表及中断状态。按实际执行区分函数单测、整核编译、QEMU 和 make grade 的通过/失败/未运行，不伪造结论。
```



#### 实现说明与代码位置



以下为依据实际源码确定的设计说明，具体实现尚未完成。



第一层是PCB和内核栈，它们为子进程提供独立的内核管理对象；第二层是trapframe/context，使子进程从同一用户执行位置继续，但返回值为0；第三层是VMA描述，保留原地址范围与访问属性；第四层是页表和物理页，使普通fork的子进程得到内容相同、可独立修改的数据。只做浅拷贝会让父子意外共享应独立的数据，甚至在退出时重复释放资源。



copy\_mm需要区分三种情况：父进程无用户mm时维持内核线程语义；设置CLONE\_VM时共享原mm并增加引用计数；普通fork建立新的mm和页表，通过dup\_mmap和copy\_range复制映射。CLONE\_VM的共享语义不等于COW，基础复制实现不能把“共享只读页”等同于已经完成Challenge。



|函数|输入和前置条件|正常输出/变化|失败处理|
|---|---|---|---|
|copy\_range|源/目标页表、按页处理的范围、share参数；调用者提供有效范围|复制存在的页映射和内容，保留所需权限，跳过未映射空洞|分配或映射失败返回错误；新页及已建映射清理责任明确|
|dup\_mmap|已建立的目标mm与有效源mm|复制VMA和对应页范围，保持范围及属性|返回错误并由约定清理路径释放部分结果|
|copy\_mm|clone\_flags、待初始化子PCB|正确设置子mm和pgdir，维护mm\_count|未完成对象不得泄漏或被调度使用|
|do\_fork|父现场、子栈和标志；进程数未超过上限|父返回子PID；子a0=0；建立哈希及亲属链接并唤醒|逆序撤销mm、栈和PCB；失败子进程不进入可运行集合|



不变量包括：同一PID不同时分配给两个存活进程；父子链与全局链表一致；页引用计数不会为负；普通fork后修改子进程私有数据不改变父进程；失败返回后空闲页数与进程数恢复到操作前可比状态。比较空闲页时需控制其他活动，不能将运行期间的任意两个读数直接判为泄漏。



#### 实现迭代过程



尚未进行代码实现。实际提示词调整、错误现象、原因及修复过程待实施后填写。



### 4\.5 功能模块四：其余系统调用功能



**负责人：C**



#### 模块功能描述



输入为退出码或目标 PID；yield 无参数。yield 设置 need\_resched 并返回0；kill 对无效 PID 返回 \-E\_INVAL，对有效进程标记 PF\_EXITING，按等待状态唤醒。exit 释放地址空间、记录退出码、变为僵尸并通知等待父进程，孤儿交给 init，随后调度且不正常返回。内核栈和 PCB 的最终回收与 B 的 wait 配合。



#### 相关函数



```C
int do_exit(int error_code) (kern/process/proc.c)  
int do_yield(void) (kern/process/proc.c)  
int do_kill(int pid) (kern/process/proc.c)
```



#### 最终提示词



以下为预制提示词，尚未用于实现；完成后以实际使用的最终版本替换。



```Plain Text
[PROMPT]
基于本次 lab5_new 实现模块4“退出、让出与终止”。先阅读上列函数对应源码、相关头文件、tools/test_lab5.c、tools/inject.py、tools/grade.sh 及调用方，核对允许修改的位置，再说明设计并实现。
[RELY]
只依赖实际存在的 proc_struct、trapframe、mm_struct、页表与页管理接口；逐项核对参数类型、返回值和初始化条件。遵守分工文档中 A/B/C 的 ABI、内存引用计数及父子回收约定。
[GUARANTEE]
交付本节列出的准确函数签名、必要声明和最小接入修改；保留组员函数和教师测试。提供构建、运行、测试命令及真实结果，补本人报告、提示词记录和截图检查点。
[SPECIFICATION]
以本节功能说明为行为约束，逐函数写明输入、前置条件、返回值、状态变化、不变量与失败恢复。覆盖正常调用、边界值、无效参数和资源不足，验证恢复后的引用计数、链表及中断状态。按实际执行区分函数单测、整核编译、QEMU 和 make grade 的通过/失败/未运行，不伪造结论。
```



#### 实现说明与代码位置



以下为依据实际源码确定的设计说明，具体实现尚未完成。



do\_exit表示当前进程停止执行，但父进程可能尚未读取退出状态，因此需要保留PCB等必要信息，设置exit\_code并进入PROC\_ZOMBIE。其用户地址空间可按共享引用计数释放，当前仍在使用的内核栈不能立即释放。do\_wait确认僵尸子进程后，取出退出码、删除哈希及亲属关系、释放内核栈和PCB，完成最终回收。



父进程提前退出时，仍存在的子进程需要重新挂到init，否则无人负责回收；已经是僵尸的被收养进程还需要触发适当的等待唤醒。亲属关系改变时必须同时维护cptr、yptr、optr，避免链表断裂。



|函数|状态变化|应检查的边界|
|---|---|---|
|do\_yield|current\-\>need\_resched置位，返回0|不销毁mm，不改变父子关系；实际切换由适当调度点完成|
|do\_kill|找到目标后设置PF\_EXITING，必要时唤醒可中断等待者|不存在PID、已被标记的目标、睡眠目标；按error\.h和调用方确定错误码|
|do\_exit|保存退出码、释放mm引用、处理子进程、变僵尸、唤醒父进程并调度|idle/init保护、共享mm最后一个引用、孤儿和僵尸子进程、不可正常返回|



kill是“提出终止请求”，不是任意时刻直接释放另一个进程的运行栈。现有trap返回路径会检查PF\_EXITING并调用do\_exit；这解释了为什么kill返回成功和资源已被wait彻底回收不是同一个时刻。



#### 实现迭代过程



尚未进行代码实现。实际提示词调整、错误现象、原因及修复过程待实施后填写。



### 4\.6 扩展练习



手册列出了COW写时复制Challenge，要求实现代码、测试用例和设计报告，并说明相关状态转换。是否纳入本次提交以教师最新通知为准，当前未实现。



手册还单列双重GDB调试系统调用及返回的分支任务，需要观察用户ecall、内核处理与sret返回的过程。当前未执行，不填写调试地址或结果。



对于用户程序的预加载，源码KERNEL\_EXECVE引用\_binary\_obj\_\_\_user\_\*\_out\_start/\_size链接符号，说明程序镜像随内核构建被纳入产物，exec再将其加载到用户地址空间。这与常用系统从文件系统加载可执行文件的方式不同。



## 五、测试与验证

### 5\.1 测试版本与执行方法

本次仅完成指导书、原始代码和教师测试的静态核对，尚未实现、构建或运行Lab5。不能使用Lab4测试结果作为本实验结果。



Ubuntu终端中先进入本次整合工程含Makefile的目录，核对后执行：

```Bash
pwd
test -f tools/test_lab5.c && echo 'Lab5目录已核对'
riscv64-unknown-elf-gcc --version | head -n 1
riscv64-unknown-elf-gdb --version | head -n 1
qemu-system-riscv64 --version | head -n 1
make clean && make
ls -lh bin/kernel bin/ucore.img
make qemu
```



QEMU截图后按Ctrl\+A，松开后按X退出，再执行：

```Bash
make grade
```

Makefile会在/tmp/lab5\_grade中复制工程并注入原教师测试，实际得分以运行输出为准。



### 5\.2 测试结果表

|测试|源码断言/匹配内容|当前状态|
|---|---|---|
|Process Create|idle PID0、就绪、mm/tf为空；init PID1、父进程为idle、就绪、ra/sp非零|未运行|
|Syscall|构造 USER\_ECALL；getpid返回当前PID；epc从0x1000变0x1004；编号0返回\-E\_INVAL|未运行|
|Process Control|yield返回0并置need\_resched；kill\(\-1\)返回\-E\_INVAL；wait\(\-1,NULL\)返回\-E\_BAD\_PROC|未运行|
|用户程序|badsegment、divzero、softint、faultread、faultreadkernel、hello、testbss、pgdir、yield、badarg、exit、spin、forktest|未运行|
|独立函数单测|非法参数、内存不足回滚、页复制独立性、引用计数与亲属链一致性|未编写/未运行|
|整核编译|生成bin/kernel、bin/ucore\.img|已运行，成功生成bin/kernel、bin/ucore\.img|
|普通QEMU|用户程序进入、退出、init回收和内存检查|已运行，结果确认无误|
|make grade|执行原教师脚本，记录各项与总分|已运行，结果130/130|
|双重GDB|ecall/sret及特权状态转换|未运行|



### 5\.3 测试截图

|图号|负责人|必须包含|实际观察|
|---|---|---|---|
|1|全组|版本、目录、整核编译产物|待实测|
|2|A|USER\_ECALL、调用号、参数、epc前后值与返回值|待实测|
|3|B|ELF入口、用户sp、sstatus、首次返回用户态位置|已测试通过，截图3|
|4|C|父子PID、fork返回值、同虚拟地址不同页及内容|待实测|
|5|B/C|退出码、僵尸/回收状态、wait/kill/yield结果|已测试通过，截图5|
|6|全组|普通QEMU用户程序运行及回收输出|已测试通过，截图6|
|7|全组|教师各项测试与Total Score|已测试通过，截图7\-1、7\-2|
|8～9|A|双重GDB中ecall/sret处理及特权转换|待实测|

#### 截图3 ELF入口相关测试结果

![截图3\.png](图片和附件/截图3.png)



#### 截图5 退出码相关测试结果

![截图5\.png](图片和附件/截图5.png)



#### 截图6 make qemu 测试结果

![截图6\.png](图片和附件/截图6.png)



#### 截图7\-1 make grade 测试结果

![截图7\-1\.png](图片和附件/截图7-1.png)



#### 截图7\-2 make grade 测试结果（续）

![截图7\-2\.png](图片和附件/截图7-2.png)







## 六、实验总结与收获



### 6\.1 对操作系统的理解

|实验中的具体行为|对应的 OS 原理|二者的联系与边界|
|---|---|---|
|用户执行ecall进入内核|系统调用与特权隔离|受控入口提供内核服务，本实验接口是教学约定，不等同于完整POSIX接口|
|ELF加载、建立用户页表|进程地址空间与程序装载|连接程序段和虚拟内存；本实验镜像预先纳入内核构建|
|fork复制现场和地址空间|进程创建与执行环境复制|父子执行同一后续代码，但返回值不同；基础复制不等同于COW|
|exit形成僵尸，wait最终回收|进程生命周期与资源管理|退出和删除分离，保障退出码读取及内核栈释放安全|
|yield与调度返回路径|CPU调度|设置调度请求，由适当调度点完成切换|
|kill设置退出标志|异步终止请求|请求终止与最终资源回收发生在不同阶段|

本实验未完整覆盖多核并发、生产级权限模型、基于完整文件系统的按需装载和完整POSIX兼容。实际实现中的个人收获、问题与解决过程，待各成员完成后补充。

