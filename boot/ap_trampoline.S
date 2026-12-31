/* AP bring-up trampoline.
 * The BSP copies this blob to physical 0x8000 and sends SIPI vector 0x08.
 * The AP starts in real mode and walks 16 -> 32 -> 64-bit. While still in
 * 32-bit mode it uses a small temporary GDT (32-bit code at 0x08) prepared by
 * the BSP at 0x8C00; once long mode is on it loads the kernel GDT copy at
 * 0x8B00 and far-jumps to the kernel 64-bit code selector 0x08.
 *
 * Low-memory layout written by the BSP before SIPI:
 *   0x8B00  kernel GDT copy (56 bytes), 0x8B40 = 10-byte lgdt pointer for it
 *   0x8C00  temporary AP GDT (0x08 32-bit code, 0x10 data, 0x18 64-bit code)
 *   0x8E00  6-byte lgdt pseudo-descriptor for the temporary GDT
 *   0x8F00  u64 cpu index
 *   0x8F18  u64 idt base
 *   0x8F20  u64 idt limit
 *   0x8F28  u64 cr3
 *   0x8F30  u64 stack top
 *   0x8F38  u64 GS base (cpu_local *)
 *   0x8F40  u64 entry point (ap_main)
 */
#define TRAMP_BASE 0x8000

.section .aptramp, "ax"
.code16
.global ap_trampoline
.global ap_trampoline_end
ap_trampoline:
    cli
    xor %ax, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov %ax, %fs
    mov %ax, %gs
    mov $0x8F00, %esp
    lgdt 0x8E00
    mov %cr0, %eax
    or $1, %eax
    mov %eax, %cr0
    .byte 0x66, 0xEA
    .long TRAMP_BASE + (pm32 - ap_trampoline)
    .word 0x08

.code32
pm32:
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov %ax, %fs
    mov %ax, %gs
    mov 0x8F28, %eax            /* cr3 */
    mov %eax, %cr3
    mov %cr4, %eax
    or $((1 << 5) | (1 << 9) | (1 << 10)), %eax
    mov %eax, %cr4
    mov $0xC0000080, %ecx
    rdmsr
    or $(1 << 8), %eax
    wrmsr
    mov %cr0, %eax
    and $~(1 << 2), %eax
    or $(1 << 1), %eax
    or $((1 << 31) | (1 << 0)), %eax
    mov %eax, %cr0
    .byte 0xEA
    .long TRAMP_BASE + (lm64 - ap_trampoline)
    .word 0x18

.code64
lm64:
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov %ax, %fs
    mov %ax, %gs
    lgdt 0x8B40                 /* kernel GDT is now in force */
    lea lm64k(%rip), %rax
    push $0x08
    push %rax
    lretq

lm64k:
    mov 0x8F30, %rax            /* stack top */
    mov %rax, %rsp
    xor %rbp, %rbp
    mov 0x8F38, %rax            /* GS base = cpu_local for this AP */
    mov %rax, %rdx
    shr $32, %rdx
    mov $0xC0000101, %ecx
    wrmsr
    sub $16, %rsp
    mov 0x8F20, %rax            /* idt limit */
    mov %ax, 0(%rsp)
    mov 0x8F18, %rax            /* idt base */
    mov %rax, 2(%rsp)
    lidt (%rsp)
    add $16, %rsp
    mov 0x8F00, %rdi            /* cpu index */
    mov 0x8F40, %rax            /* entry */
    call *%rax
1:  hlt
    jmp 1b
ap_trampoline_end:
