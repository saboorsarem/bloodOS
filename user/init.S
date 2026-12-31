/* bloodOS userland init: a static ELF64 program.
 * ABI at entry: rdi = argc, rsi = argv (char **), rdx = envp (char **).
 * Syscalls via the syscall instruction (rax = number, rdi/rsi/rdx = args). */

.section .text
.global _start
_start:
    mov %rdi, %r12              /* argc */
    mov %rsi, %r13              /* argv */
    mov %rdx, %r14              /* envp */

    lea msg_banner(%rip), %rsi
    mov $msg_banner_len, %edx
    call puts

    cmp $2, %r12
    jb no_arg
    mov 8(%r13), %rsi           /* argv[1] */
    call puts_cstr
no_arg:
    xor %ebx, %ebx
env_loop:
    mov (%r14, %rbx, 8), %rsi
    test %rsi, %rsi
    jz env_done
    push %rsi
    lea msg_env(%rip), %rsi
    mov $msg_env_len, %edx
    call puts
    pop %rsi
    call puts_cstr
    inc %rbx
    jmp env_loop
env_done:
    lea msg_done(%rip), %rsi
    mov $msg_done_len, %edx
    call puts
    mov $2, %eax                /* exit(42) */
    mov $42, %edi
    syscall
1:  jmp 1b

/* write(1, rsi, rdx) */
puts:
    mov $1, %eax
    mov $1, %edi
    syscall
    ret

/* write(1, cstr at rsi) */
puts_cstr:
    mov %rsi, %r8
    xor %ecx, %ecx
1:  cmpb $0, (%r8, %rcx)
    je 2f
    inc %rcx
    jmp 1b
2:  mov %rcx, %rdx
    mov $1, %eax
    mov $1, %edi
    mov %r8, %rsi
    syscall
    ret

.section .rodata
msg_banner:
    .ascii "init.elf: argv[1]="
.set msg_banner_len, . - msg_banner
msg_env:
    .ascii "init.elf: env="
.set msg_env_len, . - msg_env
msg_done:
    .ascii "init.elf: done\n"
.set msg_done_len, . - msg_done
