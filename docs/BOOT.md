# BOOT — how the bloodOS kernel boots

This is the Phase 3 multiprocessing kernel image with the first ring-3 user mode and
syscall path. It is real: the kernel builds from Blood 0.0.28 sources plus a minimal
assembly/C hardware boundary, boots under QEMU x86-64, prints `Hello from bloodOS!` on
the serial console, runs a preemptive round-robin scheduler over kernel threads, serves
an in-memory VFS from the shell, enters ring 3 through `iretq` with a TSS stack switch
and `int 0x80` syscalls, kills faulting user programs instead of panicking, and
panics through real IDT exception handlers for kernel faults. Nothing in this document
is a simulation unless it says so.

## What is real today

- `boot/boot.S` — multiboot header, the 32→64-bit long-mode trampoline (1 GiB
  identity map with U/S set, 2 MiB pages, GDT, TLS base, OSXSAVE/AVX), 32 exception
  stubs (`isr_exc0..31`), the timer entry (`isr_timer`), the `int 0x80` syscall
  entry (`isr_syscall`), `bloodos_context_switch`, the thread trampoline, the
  ring-3 enter/resume helpers and the two demo user programs.
- `boot/shim.c` — a freestanding hardware boundary: COM1 serial, QEMU exit, the IDT
  (vectors 0-31 → exception stubs, vector 32 → PIT timer, vector 0x80 → DPL3 syscall
  gate), the runtime GDT + TSS (kernel/user code and data segments, TSS rsp0 stack),
  the PIC/PIT, the panic and user-fault printers, the syscall dispatcher (`write`,
  `exit`), the kernel thread table with its context-switch glue, and the minimal C
  library surface the Blood runtime links against.
- `kernel/src/kernel.blood` — the Blood kernel: the serial shell, the command
  dispatch, the in-memory VFS (fixed-size table, no heap) and the `ps`/`spawn`/
  `kill`/`ticks`/`panic`/`vfs` commands. All kernel policy lives here.
- `boot/linker.ld` — loads the ELF at 1 MiB (multiboot convention).
- `tools/build-kernel.sh`, `tools/build-iso.sh`, `scripts/run-qemu.sh`,
  `.github/workflows/kernel.yml` — build, GRUB ISO, scripted QEMU boot test and CI.

## Boot sequence

```
GRUB2 (multiboot loader, from bloodos.iso)
   │  loads kernel.elf at 0x100000, 32-bit protected mode
   ▼
boot/boot.S : _start (32-bit)
   │  zero .bss · 2 MiB page tables identity-map 0..1 GiB
   │  CR4: PAE + OSFXSR + OSXMMEXCPT + OSXSAVE · XCR0 = x87|SSE|AVX
   │  CR0: PG|PE · EFER.LME · GDT · ljmp 0x08:long_mode_start
   ▼
boot/boot.S : long_mode_start (64-bit)
   │  stack · TLS block + FS base (MSR 0xC0000100)
   │  call bloodos_boot_init(multiboot_info, magic)
   │     [shim: serial init, IDT (0-31 + timer 32), PIC remap, PIT 100 Hz,
   │      thread table: slot 0 = shell thread, scheduling enabled]
   │  call bloodos_entry()                            [Blood kernel]
   ▼
kernel/src/kernel.blood : entry()
   │  Console.puts("Hello from bloodOS!")
   │  shell(): read a line on COM1 → dispatch command
   ▼
PIT IRQ0 (vector 32) every 10 ms → bloodos_timer_isr
   │  ticks++ · thread ticks++ · EOI
   │  every 5 ticks: round-robin pick next live thread, bloodos_context_switch()
   ▼
halt → bloodos_qemu_exit(0x10) → QEMU debug-exit code 33
panic → #UD → bloodos_exception_handler → vector/error/RIP on serial → exit 0x11 (35)
```

## What the kernel really does now

- **Exception handlers.** IDT vectors 0-31 point at real stubs that push the vector
  and error code and call `bloodos_exception_handler(vector, errcode, rip)`. The
  handler prints the vector index and name, the error code, `RIP` (and `CR2` for
  `#PF`) on COM1 and then halts the machine with QEMU exit code 0x11. Exceptions are
  not recovered from — they panic. The `panic` shell command executes `ud2` and is
  the test path.
- **Timer and scheduler.** The PIT fires at 100 Hz on vector 32. `bloodos_timer_isr`
  counts ticks, charges the running thread's tick counter, sends the PIC EOI and, every
  5 ticks, picks the next live thread round-robin and swaps the whole callee-saved
  register set with `bloodos_context_switch`. New threads start on their own 16 KiB
  stack in `bloodos_thread_entry` (a counter-increment loop), which re-enables
  interrupts before running. The shell is slot 0 (`shell`); `spawn` adds a
  `worker`.
- **Process table.** A fixed 6-slot kernel thread table lives in `boot/shim.c`
  (identity: index, pid, state ready/running/exited, ticks, work counter, name). The
  Blood `ps` command reads it through the boundary, and `spawn`/`kill` drive it.
- **In-memory VFS.** A fixed 8-entry flat table in Blood (`VEntry`: 16-byte path,
  24-byte data, kind dir/file) implements `vfs mkdir`, `vfs write`, `vfs read`,
  `vfs list` and `ls`. It is volatile and has no directories beyond the flat name.
- **Ring-3 user mode.** `user_init()` installs a 7-entry GDT (null, kernel code/data,
  user code `0x1B`, user data `0x23`, TSS `0x28`) and loads the TSS with a dedicated
  16 KiB `rsp0` stack, so `int 0x80` from ring 3 switches stacks in hardware.
  `bloodos_run_user()` parks the kernel context in `bloodos_user_enter` and `iretq`s
  into ring 3; the demo program (`bloodos_user_prog`) executes
  `int 0x80` with `rax=1 write(fd, buf, len)`, then `rax=2 exit(code)`. The syscall
  stub saves the full register frame, calls `bloodos_syscall_handler` and returns via
  `iretq`; the handler rejects any call whose saved CS is not CPL3.
- **User fault recovery.** When an exception arrives with CS at CPL3 and a user run is
  active, `bloodos_exception_handler` prints `USERFAULT: ring-3 process killed`,
  the vector/name, error code, RIP (and CR2 for #PF) and resumes the kernel through
  `bloodos_user_resume`; the shell keeps running (exit status 139). Kernel faults
  still panic and halt. The `fault` shell command runs a user program whose `ud2`
  takes that path.
- **Limitations of this ring-3 path (honest):** the identity map has U/S=1 on every
  level, so ring 3 can reach all of the 1 GiB map — there are no per-process address
  spaces or capability checks. User code runs with `IF=0` (it is not preempted; only
  `int 0x80` traps into the kernel). The two syscalls are `write` and `exit`;
  there is no `fork`, `exec`, `read`, or scheduler integration for user
  processes. A user fault ends the whole run rather than a scheduler-managed task.
- **Shell commands:** `help`, `status`, `ticks`, `ps`, `spawn`, `kill N`,
  `ls`, `vfs mkdir|write|read|list`, `user`, `fault`, `echo`, `panic`,
  `halt`.

## Why there is assembly and C at all

Blood 0.0.28 compiles for host targets (Linux, macOS, Windows, wasm32) and has no
freestanding target, no inline assembly, no custom entry point and no way to control
the linker layout from Blood. The kernel therefore uses the smallest possible hardware
boundary outside Blood:

- **Assembly (`boot/boot.S`)**: multiboot header, page tables, long-mode transition,
  GDT, TLS base, descriptor-table stubs for exceptions/timer, context switch and the
  thread entry trampoline.
- **C (`boot/shim.c`)**: serial port access, debug-exit, IDT/PIC/PIT programming,
  the panic printer, thread-table storage and the C library symbols the Blood runtime
  expects at link time (`memcpy`, `malloc`, `write`, …).

Kernel policy — the shell, command dispatch, the VFS and all thread decisions surfaced
in `ps` — is Blood. The boundary is intentionally small.

The Blood runtime expects a TLS thread pointer and emits AVX/BMI, so the boot stub sets
`FS_BASE` and enables OSXSAVE/XCR0, and QEMU runs with `-cpu max`. Kernel data
structures avoid the Blood heap (which the runtime's allocator path does not service
inside the kernel): fixed-size arrays only.

## Build and boot locally

Requirements: Blood 0.0.28, clang/lld (LLVM), QEMU (`qemu-system-x86_64`), and for
the ISO: `grub-mkrescue`.

```bash
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

`scripts/run-qemu.sh` types a scripted session one character at a time (the UART FIFO
is 16 bytes): `help`, `status`, `ticks` ×2, `user`, `fault`, `spawn` ×2,
`ps`, `vfs mkdir`, `vfs write`, `vfs read`, `vfs list`, `ls`, `ps`,
`kill 1`, `ps`, `ticks`, `panic`. It asserts `hello from ring 3` and exit
status 0 from the user program, the `USERFAULT` kill path for the faulting user
program (with the shell still answering afterwards), real ticks, worker threads with
non-zero tick and work counters, an `exited` thread after `kill`, the VFS
round-trip, and the `#UD` panic output; it requires QEMU exit code 35 (the panic
path).

## What is NOT real yet (honest BLOCKED list)

- **Protected address spaces**: the first ring-3 path exists, but there is one
  identity-mapped 1 GiB map with U/S=1 everywhere; no per-process page tables, no
  isolation from kernel memory, no capability or quota enforcement.
- **System call surface**: only `int 0x80` with `write` and `exit`; no
  `syscall`/`sysret` path, no file descriptors, no `fork`/`exec`/`read`, no
  user-mode preemption (ring 3 runs with `IF=0`), and user runs are not
  scheduler-managed task slots.
- **Exception recovery**: user faults kill the current run and return to the shell;
  kernel faults still panic and halt. There is no signal delivery or demand paging.
- **Persistent storage**: the VFS is volatile memory; no NVMe/ATA driver, no
  filesystem on disk.
- **SMP**: single CPU only; no AP bring-up, no locking beyond interrupt masking.
- **Preemption fidelity**: all kernel threads share one TLS block and one address
  space; `kill` marks a thread exited but does not reclaim its stack or run cleanup.
- **Runtime allocator**: the Blood heap does not work inside the kernel; all kernel
  data structures are fixed-size arrays.
