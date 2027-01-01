/* bloodOS boot stub: multiboot header + 32-bit to 64-bit long-mode trampoline.
 * Minimal assembly, limited to the hardware boundary: segment setup, page
 * tables for an identity map, and the jump into the Blood kernel entry.
 */

.set MB_MAGIC,    0x1BADB002
.set MB_FLAGS,    0x00000003          /* page-align modules + request memory map */
.set MB_CHECKSUM, -(MB_MAGIC + MB_FLAGS)

.section .multiboot, "a"
.align 4
.long MB_MAGIC
.long MB_FLAGS
.long MB_CHECKSUM

.section .bss
.align 16
stack_bottom:
    .skip 65536
stack_top:

.align 4096
.global pml4_table
pml4_table:
    .skip 4096
.global pdpt_table
pdpt_table:
    .skip 4096
.global pd_table
pd_table:
    .skip 4096
.global fb_pd_table
fb_pd_table:
    .skip 8192   /* 2 MiB MMIO page directories for the 2-4 GiB window (pdpt[2], pdpt[3]) */

.align 16
tls_block:
    .skip 0x10000
tls_tp:

.section .rodata
.align 8
gdt64:
    .quad 0x0000000000000000          /* null descriptor */
    .quad 0x00AF9A000000FFFF          /* 64-bit code, ring 0 */
    .quad 0x00CF92000000FFFF          /* data, ring 0 */
gdt64_ptr:
    .word gdt64_ptr - gdt64 - 1
    .long gdt64

.macro EXC_NOERR num
isr_exc\num:
    pushq $0
    pushq $\num
    jmp isr_exc_common
.endm

.macro EXC_ERR num
isr_exc\num:
    pushq $\num
    jmp isr_exc_common
.endm

.section .text
.code32
.global _start
_start:
    cli
    mov %ebx, %ebp                    /* multiboot info pointer */
    mov %eax, %edx                    /* multiboot magic */

    /* zero .bss (includes the stack and page-table storage) */
    mov $__bss_start, %edi
    mov $__bss_end, %ecx
    sub %edi, %ecx
    xor %eax, %eax
    rep stosb

    mov $stack_top, %esp

    /* identity-map the first 1 GiB with 2 MiB pages */
    xor %ecx, %ecx
    mov $pd_table, %edi
1:
    mov %ecx, %eax
    shl $21, %eax
    or $0x83, %eax                    /* present | writable | huge page (supervisor) */
    mov %eax, (%edi)
    movl $0, 4(%edi)
    add $8, %edi
    inc %ecx
    cmp $512, %ecx
    jne 1b

    mov $pdpt_table, %eax
    or $0x3, %eax
    mov %eax, pml4_table
    mov $pd_table, %eax
    or $0x3, %eax
    mov %eax, pdpt_table
    mov $fb_pd_table, %eax
    or $0x3, %eax
    mov %eax, pdpt_table + 16      /* pdpt[2]: 2-3 GiB, MMIO window */
    mov $fb_pd_table + 4096, %eax
    or $0x3, %eax
    mov %eax, pdpt_table + 24      /* pdpt[3]: 3-4 GiB, MMIO window */

    mov $pml4_table, %eax
    mov %eax, %cr3

    mov %cr4, %eax
    or $(1 << 5), %eax                /* PAE */
    or $(1 << 9), %eax                /* OSFXSR */
    or $(1 << 10), %eax               /* OSXMMEXCPT */
    or $(1 << 18), %eax               /* OSXSAVE (AVX state for Blood code) */
    mov %eax, %cr4
    xor %ecx, %ecx
    xgetbv
    or $0x7, %eax                     /* x87 + SSE + AVX in XCR0 */
    xsetbv

    mov $0xC0000080, %ecx
    rdmsr
    or $(1 << 8), %eax                /* LME */
    wrmsr

    mov %cr0, %eax
    and $~(1 << 2), %eax              /* clear EM */
    or $(1 << 1), %eax                /* set MP */
    or $((1 << 31) | (1 << 0)), %eax  /* PG | PE */
    mov %eax, %cr0

    lgdt gdt64_ptr
    ljmp $0x08, $long_mode_start

.code64
long_mode_start:
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov %ax, %fs
    mov %ax, %gs

    /* 16-byte align the stack regardless of section-relative alignment */
    lea stack_top(%rip), %rax
    and $-16, %rax
    mov %rax, %rsp
    xor %rbp, %rbp

    /* TLS thread pointer for the Blood runtime: FS:0 holds the thread pointer,
     * and TLS variables live at negative offsets from it. Align the block and
     * the thread pointer to 4 KiB so aligned vector stores in TLS are valid. */
    lea tls_block(%rip), %rax
    add $0xFFF, %rax
    and $-4096, %rax
    add $0x8000, %rax
    mov %rax, (%rax)
    mov $0xC0000100, %ecx             /* IA32_FS_BASE */
    mov %rax, %rdx
    shr $32, %rdx
    wrmsr

    mov %ebp, %edi                    /* multiboot info pointer */
    mov %edx, %esi                    /* multiboot magic */
    call bloodos_boot_init            /* C shim: serial and boundary init */
    call bloodos_entry                /* Blood kernel entry */
hang:
    hlt
    jmp hang

/* Exception and timer entry points (64-bit). */

.section .text
.code64

EXC_NOERR 0
EXC_NOERR 1
EXC_NOERR 2
EXC_NOERR 3
EXC_NOERR 4
EXC_NOERR 5
EXC_NOERR 6
EXC_NOERR 7
EXC_ERR   8
EXC_NOERR 9
EXC_ERR   10
EXC_ERR   11
EXC_ERR   12
EXC_ERR   13
EXC_ERR   14
EXC_NOERR 15
EXC_NOERR 16
EXC_ERR   17
EXC_NOERR 18
EXC_NOERR 19
EXC_NOERR 20
EXC_ERR   21
EXC_NOERR 22
EXC_NOERR 23
EXC_NOERR 24
EXC_NOERR 25
EXC_NOERR 26
EXC_NOERR 27
EXC_NOERR 28
EXC_ERR   29
EXC_ERR   30
EXC_NOERR 31

isr_exc_common:
    testb $3, 24(%rsp)          /* CS of the interrupted context */
    jz 1f
    swapgs
1:
    push %rax
    push %rbx
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %rbp
    push %r8
    push %r9
    push %r10
    push %r11
    push %r12
    push %r13
    push %r14
    push %r15
    mov 15*8(%rsp), %rdi        /* vector */
    mov 16*8(%rsp), %rsi        /* error code */
    mov 17*8(%rsp), %rdx        /* RIP */
    mov 18*8(%rsp), %rcx        /* CS: 3 means the fault came from ring 3 */
    mov %rsp, %r8               /* saved register frame: rip is frame[17] */
    call bloodos_exception_handler
    test %eax, %eax             /* 1 = fault handled, resume the interrupted context */
    jz 1f
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rbp
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rbx
    pop %rax
    add $16, %rsp               /* vector + error code */
    testb $3, 8(%rsp)
    jz 2f
    swapgs
2:  iretq
1:  cli
    hlt
    jmp 1b

.section .data
.global probe_active
probe_active:
    .quad 0

.section .text
.global bloodos_probe_read
/* u64 bloodos_probe_read(u64 addr, u64 *out): 1 on success, 0 if the read faulted */
bloodos_probe_read:
    push %rbx
    push %rbp
    push %r12
    push %r13
    push %r14
    push %r15
    movq $1, probe_active(%rip)
.global probe_start
probe_start:
    mov (%rdi), %rax
    movq $0, probe_active(%rip)
    mov %rax, (%rsi)
    mov $1, %eax
    jmp probe_done
.global probe_fixup
probe_fixup:
    movq $0, probe_active(%rip)
    xor %eax, %eax
probe_done:
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %rbp
    pop %rbx
    ret

.section .rodata
.global bloodos_exc_table
bloodos_exc_table:
    .quad isr_exc0, isr_exc1, isr_exc2, isr_exc3
    .quad isr_exc4, isr_exc5, isr_exc6, isr_exc7
    .quad isr_exc8, isr_exc9, isr_exc10, isr_exc11
    .quad isr_exc12, isr_exc13, isr_exc14, isr_exc15
    .quad isr_exc16, isr_exc17, isr_exc18, isr_exc19
    .quad isr_exc20, isr_exc21, isr_exc22, isr_exc23
    .quad isr_exc24, isr_exc25, isr_exc26, isr_exc27
    .quad isr_exc28, isr_exc29, isr_exc30, isr_exc31

.section .text
.code64

/* Timer interrupt entry (vector 32 = irq0 via PIC remap). Saves caller-saved
 * registers, calls the C tick handler, restores and returns from interrupt. */
.global isr_timer
isr_timer:
    testb $3, 8(%rsp)           /* interrupted ring 3? */
    jz 1f
    swapgs
1:
    push %rax
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %r8
    push %r9
    push %r10
    push %r11
    call bloodos_timer_isr
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rax
    testb $3, 8(%rsp)
    jz 1f
    swapgs
1:
    iretq

/* u64 bloodos_context_switch(u64 *save_rsp, u64 new_rsp)
 * Saves the callee-saved registers of the outgoing thread on its own stack,
 * parks its RSP in *save_rsp, then resumes the incoming thread. */
.global bloodos_context_switch
bloodos_context_switch:
    push %rbx
    push %rbp
    push %r12
    push %r13
    push %r14
    push %r15
    mov %rsp, (%rdi)
    mov %rsi, %rsp
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %rbp
    pop %rbx
    ret

/* First instruction of every fresh kernel thread. R12 holds its slot index. */
.global bloodos_thread_trampoline
bloodos_thread_trampoline:
    sti                     /* fresh threads start inside an interrupt gate: IF=0 */
    mov %r12, %rdi
    call bloodos_thread_entry
1:  hlt
    jmp 1b

/* --- ring 3: syscall entry, user enter/resume, demo programs -------------- */

.section .text
.code64

/* int 0x80 from ring 3. CPU switches to TSS.rsp0 and pushes SS,RSP,RFLAGS,CS,RIP.
 * Push a synthetic error code + vector, save all GPRs, call the C dispatcher
 * with a pointer to the frame, then restore and iretq. */
.global isr_nvme
isr_nvme:
    push %rax
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %r8
    push %r9
    push %r10
    push %r11
    call bloodos_nvme_isr
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rax
    iretq

.global isr_kbd
isr_kbd:
    push %rax
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %r8
    push %r9
    push %r10
    push %r11
    call bloodos_keyboard_isr
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rax
    iretq

.global isr_irq14
isr_irq14:
    push %rax
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %r8
    push %r9
    push %r10
    push %r11
    call bloodos_irq14_isr
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rax
    iretq

/* e1000 receive interrupt (PCI IRQ line, vector 0x20 + irq). */
.global isr_eth
isr_eth:
    push %rax
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %r8
    push %r9
    push %r10
    push %r11
    call bloodos_eth_isr
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rax
    iretq

.global isr_apitimer
isr_apitimer:
    push %rax
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %r8
    push %r9
    push %r10
    push %r11
    call bloodos_apitimer_isr
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rax
    iretq

.global isr_ipi
isr_ipi:
    push %rax
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %r8
    push %r9
    push %r10
    push %r11
    call bloodos_ipi_isr
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rax
    iretq

.global isr_syscall
isr_syscall:
    testb $3, 8(%rsp)           /* CS: user caller needs a GS swap */
    jz 1f
    swapgs
1:
    pushq $0
    pushq $0x80
    push %rax
    push %rbx
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %rbp
    push %r8
    push %r9
    push %r10
    push %r11
    push %r12
    push %r13
    push %r14
    push %r15
    mov %rsp, %rdi
    call bloodos_syscall_handler
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rbp
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rbx
    pop %rax
    add $16, %rsp               /* vector + error code */
    testb $3, 8(%rsp)           /* returning to ring 3? */
    jz 1f
    swapgs
1:
    iretq

/* Scheduled ring-3 launch: context_switch returns here with the prepared iret
 * frame (rip, cs, rflags, rsp, ss) on the process kernel stack. */
.global bloodos_user_start
bloodos_user_start:
    swapgs
    iretq

/* Fresh fork child: rax must read 0 in ring 3, then iretq to the copied context. */
.global bloodos_user_start_fork
bloodos_user_start_fork:
    xor %eax, %eax
    swapgs
    iretq

/* syscall/sysret fast path. On entry RCX = user RIP, R11 = user RFLAGS and RSP is
 * still the user stack. Park the user RSP, switch to the current process's
 * kernel stack, build the same frame the int 0x80 stub builds, call the
 * dispatcher, then sysretq back to ring 3. */
.global bloodos_syscall_entry
bloodos_syscall_entry:
    swapgs                      /* per-CPU GS: gs:0 = kernel stack top, gs:8 = scratch */
    mov %rsp, %gs:8
    mov %gs:0, %rsp
    pushq $0x1B                         /* ss */
    pushq %gs:8                         /* user rsp */
    pushq %r11                          /* rflags */
    pushq $0x23                         /* cs */
    pushq %rcx                          /* rip */
    pushq $0                            /* error code */
    pushq $0x80                         /* vector */
    push %rax
    push %rbx
    push %rcx
    push %rdx
    push %rsi
    push %rdi
    push %rbp
    push %r8
    push %r9
    push %r10
    push %r11
    push %r12
    push %r13
    push %r14
    push %r15
    mov %rsp, %rdi
    call bloodos_syscall_handler
    pop %r15
    pop %r14
    pop %r13
    pop %r12
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rbp
    pop %rdi
    pop %rsi
    pop %rdx
    pop %rcx
    pop %rbx
    pop %rax
    add $16, %rsp       /* vector + error code */
    pop %rcx            /* user rip */
    add $8, %rsp        /* cs */
    pop %r11            /* user rflags */
    pop %rsp            /* user rsp */
    swapgs
    sysretq

/* --- demo ring-3 program blobs, copied into per-process user pages -------- */

.section .userblobs, "a"

.global bloodos_ublob_hello_start
.global bloodos_ublob_hello_end
bloodos_ublob_hello_start:
    mov $1, %eax                /* write(1, msg, len) */
    mov $1, %edi
    lea hello_msg(%rip), %rsi
    mov $hello_msg_len, %edx
    int $0x80
    mov $2, %eax                /* exit(0) */
    xor %edi, %edi
    int $0x80
1:  jmp 1b
hello_msg:
    .ascii "hello from ring 3\n"
.set hello_msg_len, . - hello_msg
bloodos_ublob_hello_end:

.global bloodos_ublob_fault_start
.global bloodos_ublob_fault_end
bloodos_ublob_fault_start:
    xor %eax, %eax
    ud2
1:  jmp 1b
bloodos_ublob_fault_end:

.global bloodos_ublob_spin_start
.global bloodos_ublob_spin_end
bloodos_ublob_spin_start:
    xor %r8d, %r8d
spin_loop:
    add $1, %r8d
    jmp spin_loop
bloodos_ublob_spin_end:

.global bloodos_ublob_peek_start
.global bloodos_ublob_peek_end
bloodos_ublob_peek_start:
    mov 0x100000, %rax          /* kernel memory: must fault in ring 3 */
    mov $2, %eax
    xor %edi, %edi
    int $0x80
1:  jmp 1b
bloodos_ublob_peek_end:

.global bloodos_ublob_file_start
.global bloodos_ublob_file_end
bloodos_ublob_file_start:
    mov $5, %eax                /* open("motd", 0) */
    lea file_path(%rip), %rdi
    mov $4, %esi
    xor %edx, %edx
    int $0x80
    mov %eax, %r12d             /* fd */
    mov $1, %eax                /* write(1, "file says: ", 11) */
    mov $1, %edi
    lea file_pre(%rip), %rsi
    mov $file_pre_len, %edx
    int $0x80
    mov $4, %eax                /* read(fd, buf, 48) */
    mov %r12d, %edi
    lea file_buf(%rip), %rsi
    mov $48, %edx
    int $0x80
    mov %eax, %r13d             /* n */
    mov $1, %eax                /* write(1, buf, n) */
    mov $1, %edi
    lea file_buf(%rip), %rsi
    mov %r13d, %edx
    int $0x80
    mov $6, %eax                /* close(fd) */
    mov %r12d, %edi
    int $0x80
    mov $2, %eax                /* exit(0) */
    xor %edi, %edi
    int $0x80
1:  jmp 1b
file_path:
    .ascii "motd"
file_pre:
    .ascii "file says: "
.set file_pre_len, . - file_pre
file_buf:
    .skip 48
bloodos_ublob_file_end:

.global bloodos_ublob_nocap_start
.global bloodos_ublob_nocap_end
bloodos_ublob_nocap_start:
    mov $5, %eax                /* open("motd", 0) without CAP_VFS */
    lea nocap_path(%rip), %rdi
    mov $4, %esi
    xor %edx, %edx
    int $0x80
    cmp $-1, %rax
    je 1f
    mov $1, %eax
    mov $1, %edi
    lea nocap_ok(%rip), %rsi
    mov $nocap_ok_len, %edx
    int $0x80
    jmp 2f
1:  mov $1, %eax
    mov $1, %edi
    lea nocap_deny(%rip), %rsi
    mov $nocap_deny_len, %edx
    int $0x80
2:  mov $2, %eax
    xor %edi, %edi
    int $0x80
3:  jmp 3b
nocap_path:
    .ascii "motd"
nocap_ok:
    .ascii "open allowed\n"
.set nocap_ok_len, . - nocap_ok
nocap_deny:
    .ascii "open denied\n"
.set nocap_deny_len, . - nocap_deny
bloodos_ublob_nocap_end:

.global bloodos_ublob_read0_start
.global bloodos_ublob_read0_end
bloodos_ublob_read0_start:
    mov $4, %eax                /* read(0, buf, 16) */
    xor %edi, %edi
    lea r0_buf(%rip), %rsi
    mov $16, %edx
    int $0x80
    mov %eax, %r12d
    cmp $0, %eax
    jne 1f
    mov $1, %eax
    mov $1, %edi
    lea r0_msg(%rip), %rsi
    mov $r0_msg_len, %edx
    int $0x80
    jmp 2f
1:  mov $1, %eax
    mov $1, %edi
    lea r0_buf(%rip), %rsi
    mov %r12d, %edx
    int $0x80
2:  mov $2, %eax
    xor %edi, %edi
    int $0x80
3:  jmp 3b
r0_msg:
    .ascii "user read: no console input (0 bytes)\n"
.set r0_msg_len, . - r0_msg
r0_buf:
    .skip 16
bloodos_ublob_read0_end:

.global bloodos_ublob_fork_start
.global bloodos_ublob_fork_end
bloodos_ublob_fork_start:
    mov $7, %eax                /* fork() */
    int $0x80
    cmp $0, %eax
    je 1f
    mov $1, %eax
    mov $1, %edi
    lea fk_parent(%rip), %rsi
    mov $fk_parent_len, %edx
    int $0x80
    mov $2, %eax
    mov $7, %edi
    int $0x80
    jmp 2f
1:  mov $1, %eax
    mov $1, %edi
    lea fk_child(%rip), %rsi
    mov $fk_child_len, %edx
    int $0x80
    mov $2, %eax
    mov $3, %edi
    int $0x80
2:  jmp 2b
fk_parent:
    .ascii "fork: parent branch\n"
.set fk_parent_len, . - fk_parent
fk_child:
    .ascii "fork: child branch\n"
.set fk_child_len, . - fk_child
bloodos_ublob_fork_end:

.global bloodos_ublob_exec_start
.global bloodos_ublob_exec_end
bloodos_ublob_exec_start:
    mov $1, %eax                /* write(1, "exec: replacing image\n", 22) */
    mov $1, %edi
    lea ex_pre(%rip), %rsi
    mov $ex_pre_len, %edx
    int $0x80
    mov $8, %eax                /* exec("hello") */
    lea ex_prog(%rip), %rdi
    mov $5, %esi
    xor %edx, %edx
    xor %ecx, %ecx
    int $0x80
    mov $2, %eax                /* exec failed */
    mov $9, %edi
    int $0x80
1:  jmp 1b
ex_pre:
    .ascii "exec: replacing image\n"
.set ex_pre_len, . - ex_pre
ex_prog:
    .ascii "hello"
bloodos_ublob_exec_end:

.global bloodos_ublob_sysq_start
.global bloodos_ublob_sysq_end
bloodos_ublob_sysq_start:
    mov $1, %eax                /* write via the syscall instruction */
    mov $1, %edi
    lea sq_msg(%rip), %rsi
    mov $sq_msg_len, %edx
    syscall
    mov $2, %eax                /* exit via the syscall instruction */
    xor %edi, %edi
    syscall
1:  jmp 1b
sq_msg:
    .ascii "hello via syscall/sysret\n"
.set sq_msg_len, . - sq_msg
bloodos_ublob_sysq_end:

.global bloodos_ublob_waitfork_start
.global bloodos_ublob_waitfork_end
bloodos_ublob_waitfork_start:
    mov $7, %eax                /* fork() */
    int $0x80
    cmp $0, %eax
    je 1f
    mov %eax, %r12d             /* child pid */
    lea wf_childmsg(%rip), %rsi
    mov $wf_childmsg_len, %edx
    mov $1, %eax
    mov $1, %edi
    int $0x80                   /* parent: "wait: forked child\n" */
    mov $10, %eax               /* waitpid(pid, &status) */
    mov %r12d, %edi
    lea wf_status(%rip), %rsi
    int $0x80
    mov wf_status(%rip), %eax
    cmp $3, %eax
    jne 2f
    mov $1, %eax
    mov $1, %edi
    lea wf_ok(%rip), %rsi
    mov $wf_ok_len, %edx
    int $0x80
    mov $2, %eax
    xor %edi, %edi
    int $0x80
2:  mov $1, %eax
    mov $1, %edi
    lea wf_bad(%rip), %rsi
    mov $wf_bad_len, %edx
    int $0x80
    mov $2, %eax
    mov $1, %edi
    int $0x80
1:  mov $1, %eax                /* child */
    mov $1, %edi
    lea wf_childexit(%rip), %rsi
    mov $wf_childexit_len, %edx
    int $0x80
    mov $2, %eax
    mov $3, %edi
    int $0x80
3:  jmp 3b
wf_childmsg:
    .ascii "wait: forked child\n"
.set wf_childmsg_len, . - wf_childmsg
wf_childexit:
    .ascii "wait: child exits with 3\n"
.set wf_childexit_len, . - wf_childexit
wf_ok:
    .ascii "wait: reaped child exit status 3\n"
.set wf_ok_len, . - wf_ok
wf_bad:
    .ascii "wait: unexpected child status\n"
.set wf_bad_len, . - wf_bad
.align 8
wf_status:
    .skip 8
bloodos_ublob_waitfork_end:

.global bloodos_ublob_fdops_start
.global bloodos_ublob_fdops_end
bloodos_ublob_fdops_start:
    mov $5, %eax                /* open("userfile", 8, O_CREAT=1) */
    lea fdo_name(%rip), %rdi
    mov $8, %esi
    mov $1, %edx
    int $0x80
    mov %eax, %r12d             /* fd */
    mov $1, %eax                /* write(fd, "hello fd\n", 9) */
    mov %r12d, %edi
    lea fdo_text(%rip), %rsi
    mov $9, %edx
    int $0x80
    mov $4, %eax                /* read(fd, buf, 16) */
    mov %r12d, %edi
    lea fdo_buf(%rip), %rsi
    mov $16, %edx
    int $0x80
    mov %eax, %r13d
    mov $1, %eax                /* write(1, "read: ", 6) */
    mov $1, %edi
    lea fdo_pre(%rip), %rsi
    mov $6, %edx
    int $0x80
    mov $1, %eax                /* write(1, buf, n) */
    mov $1, %edi
    lea fdo_buf(%rip), %rsi
    mov %r13d, %edx
    int $0x80
    xor %r14d, %r14d            /* readdir loop over indices 0..7 */
dir_loop:
    mov $11, %eax
    mov %r14d, %edi
    lea fdo_dirbuf(%rip), %rsi
    mov $24, %edx
    int $0x80
    mov %eax, %r13d
    cmp $0, %eax
    je dir_done
    mov $1, %eax
    mov $1, %edi
    lea fdo_dirtag(%rip), %rsi
    mov $5, %edx
    int $0x80
    mov $1, %eax
    mov $1, %edi
    lea fdo_dirbuf(%rip), %rsi
    mov %r13d, %edx
    int $0x80
    inc %r14d
    jmp dir_loop
dir_done:
    mov $12, %eax               /* unlink("userfile", 8) */
    lea fdo_name(%rip), %rdi
    mov $8, %esi
    int $0x80
    mov $5, %eax                /* open again: must fail */
    lea fdo_name(%rip), %rdi
    mov $8, %esi
    xor %edx, %edx
    int $0x80
    cmp $-1, %rax
    jne fd_fail
    mov $1, %eax
    mov $1, %edi
    lea fdo_ok(%rip), %rsi
    mov $fdo_ok_len, %edx
    int $0x80
    mov $5, %eax                /* create "fromuser" for the shell to read */
    lea fdo_fname(%rip), %rdi
    mov $8, %esi
    mov $1, %edx
    int $0x80
    mov %eax, %r12d
    mov $1, %eax
    mov %r12d, %edi
    lea fdo_ftext(%rip), %rsi
    mov $fdo_ftext_len, %edx
    int $0x80
    mov $2, %eax
    xor %edi, %edi
    int $0x80
fd_fail:
    mov $1, %eax
    mov $1, %edi
    lea fdo_bad(%rip), %rsi
    mov $fdo_bad_len, %edx
    int $0x80
    mov $2, %eax
    mov $1, %edi
    int $0x80
1:  jmp 1b
fdo_name:
    .ascii "userfile"
fdo_text:
    .ascii "hello fd\n"
fdo_pre:
    .ascii "read: "
fdo_dirtag:
    .ascii "dir: "
fdo_ok:
    .ascii "fd: create, write, read, readdir and unlink ok\n"
.set fdo_ok_len, . - fdo_ok
fdo_bad:
    .ascii "fd: unlink did not remove the file\n"
.set fdo_bad_len, . - fdo_bad
fdo_fname:
    .ascii "fromuser"
fdo_ftext:
    .ascii "written by user\n"
.set fdo_ftext_len, . - fdo_ftext
.align 8
fdo_buf:
    .skip 32
fdo_dirbuf:
    .skip 32
bloodos_ublob_fdops_end:

.global bloodos_ublob_loader_start
.global bloodos_ublob_loader_end
bloodos_ublob_loader_start:
    lea ldr_a0(%rip), %rax
    lea ldr_argv(%rip), %rbx
    mov %rax, 0(%rbx)
    lea ldr_a1(%rip), %rax
    mov %rax, 8(%rbx)
    movq $0, 16(%rbx)
    lea ldr_e0(%rip), %rax
    lea ldr_envp(%rip), %rbx
    mov %rax, 0(%rbx)
    movq $0, 8(%rbx)
    mov $8, %eax                /* exec("init.elf", argv, envp) */
    lea ldr_name(%rip), %rdi
    mov $8, %esi
    lea ldr_argv(%rip), %rdx
    lea ldr_envp(%rip), %rcx
    int $0x80
    mov $1, %eax                /* exec failed */
    mov $1, %edi
    lea ldr_fail(%rip), %rsi
    mov $ldr_fail_len, %edx
    int $0x80
    mov $2, %eax
    mov $1, %edi
    int $0x80
1:  jmp 1b
ldr_name:
    .ascii "init.elf"
ldr_a0:
    .asciz "init.elf"
ldr_a1:
    .asciz "from-exec"
ldr_e0:
    .asciz "BLOODOS=1"
ldr_fail:
    .ascii "loader: exec(init.elf) failed\n"
.set ldr_fail_len, . - ldr_fail
.align 8
ldr_argv:
    .skip 24
ldr_envp:
    .skip 16
bloodos_ublob_loader_end:

.global bloodos_ublob_cow_start
.global bloodos_ublob_cow_end
bloodos_ublob_cow_start:
    lea cow_var(%rip), %rbx
    movb $65, (%rbx)            /* 'A' */
    mov $7, %eax                /* fork() */
    int $0x80
    cmp $0, %eax
    je 1f
    mov %eax, %r12d
    mov $10, %eax               /* wait(child, &status) */
    mov %r12d, %edi
    lea cow_status(%rip), %rsi
    int $0x80
    mov $1, %eax
    mov $1, %edi
    lea cow_par(%rip), %rsi
    mov $cow_par_len, %edx
    int $0x80
    mov $1, %eax
    mov $1, %edi
    lea cow_var(%rip), %rsi
    mov $1, %edx
    int $0x80
    mov $1, %eax
    mov $1, %edi
    lea cow_nl(%rip), %rsi
    mov $1, %edx
    int $0x80
    mov $2, %eax
    xor %edi, %edi
    int $0x80
1:  lea cow_var(%rip), %rbx
    movb $67, (%rbx)            /* 'C' in the child only */
    mov $1, %eax
    mov $1, %edi
    lea cow_ch(%rip), %rsi
    mov $cow_ch_len, %edx
    int $0x80
    mov $1, %eax
    mov $1, %edi
    lea cow_var(%rip), %rsi
    mov $1, %edx
    int $0x80
    mov $1, %eax
    mov $1, %edi
    lea cow_nl(%rip), %rsi
    mov $1, %edx
    int $0x80
    mov $2, %eax
    xor %edi, %edi
    int $0x80
2:  jmp 2b
cow_par:
    .ascii "cow: parent sees "
.set cow_par_len, . - cow_par
cow_ch:
    .ascii "cow: child sees "
.set cow_ch_len, . - cow_ch
cow_nl:
    .ascii "\n"
.align 8
cow_var:
    .skip 8
cow_status:
    .skip 8
bloodos_ublob_cow_end:
