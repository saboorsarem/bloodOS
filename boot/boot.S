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
pml4_table:
pdpt_table:
    .skip 4096
pd_table:
    .skip 4096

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
    or $0x83, %eax                    /* present | writable | huge page */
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
    call bloodos_exception_handler
1:  cli
    hlt
    jmp 1b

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
