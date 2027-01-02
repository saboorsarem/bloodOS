/* Drop from the UEFI 64-bit environment to 32-bit protected mode without
 * paging and enter the bloodOS multiboot entry point.
 *
 *   void efi_jump_to_kernel(u64 entry, u64 multiboot_info, u64 magic);
 *
 * entry -> the kernel entry (32-bit code, paging off, EAX = magic, EBX = mbi).
 * The loader is built for x86_64-unknown-windows, so the incoming registers
 * follow the MS x64 ABI (rcx, rdx, r8).
 *
 * The switch is done in two steps: a far return from 64-bit long mode into a
 * compatibility-mode code segment (still long mode, LMA=1), then paging and
 * EFER.LME are cleared while running 32-bit code, which leaves IA-32e mode
 * with a plain 32-bit CS/DS. */

.section .data
.align 8
efi_gdt:
    .quad 0x0000000000000000          /* 0x00 null */
    .quad 0x00CF9A000000FFFF          /* 0x08 32-bit code, ring 0 */
    .quad 0x00CF92000000FFFF          /* 0x10 32-bit data, ring 0 */
efi_gdt_ptr:
    .word efi_gdt_ptr - efi_gdt - 1
    .quad efi_gdt
efi_idt_zero:
    .word 0
    .quad 0

.section .text
.global efi_jump_to_kernel
.code64
efi_jump_to_kernel:
    cli
    /* the loader is a PE image: MS x64 ABI passes args in rcx/rdx/r8 */
    mov %rcx, %rdi
    mov %rdx, %rsi
    mov %r8, %rdx
    lgdt efi_gdt_ptr(%rip)
    lidt efi_idt_zero(%rip)
    /* far return into the 32-bit code segment: compatibility mode */
    pushq $0x08
    lea efi_compat(%rip), %rax
    pushq %rax
    lretq

.code32
efi_compat:
    mov %edx, %ebp                    /* keep the magic while the mode bits change */
    mov $0x10, %ax
    mov %ax, %ds
    mov %ax, %es
    mov %ax, %ss
    mov %ax, %fs
    mov %ax, %gs

    /* paging off, then leave long mode, then PAE off */
    mov %cr0, %eax
    and $0x7FFFFFFF, %eax
    mov %eax, %cr0
    mov $0xC0000080, %ecx
    rdmsr
    and $0xFFFFFEFF, %eax
    wrmsr
    mov %cr4, %eax
    and $-33, %eax
    mov %eax, %cr4
    xor %eax, %eax
    mov %eax, %cr3

    mov $0x00090000, %esp
    mov %esi, %ebx                    /* multiboot info */
    mov %ebp, %eax                    /* multiboot magic */
    jmp *%edi
