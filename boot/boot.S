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

    mov $stack_top, %rsp
    xor %rbp, %rbp

    /* TLS thread pointer for the Blood runtime: FS:0 holds the thread pointer,
     * and TLS variables live at negative offsets from it. */
    lea tls_tp(%rip), %rax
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
