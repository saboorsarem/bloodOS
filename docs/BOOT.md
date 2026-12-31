# BOOT — how the bloodOS kernel boots

This is the Phase 3 multiprocessing kernel image. It is real: the kernel builds from
Blood 0.0.28 sources plus a minimal assembly/C hardware boundary, boots under QEMU
x86-64, prints `Hello from bloodOS!` on the serial console, runs a preemptive
round-robin scheduler over kernel threads, serves an in-memory VFS from the shell, and
panics through real IDT exception handlers. Nothing in this document is a simulation
unless it says so.

## What is real today

- `boot/boot.S` — multiboot header, the 32→64-bit long-mode trampoline (1 GiB
  identity map, 2 MiB pages, GDT, TLS base, OSXSAVE/AVX), 32 exception stubs
  (`isr_exc0..31`), the timer entry (`isr_timer`), `bloodos_context_switch` and the
  fresh-thread trampoline (`bloodos_thread_trampoline`).
- `boot/shim.c` — a freestanding hardware boundary: COM1 serial, QEMU exit, the IDT
  (vectors 0-31 → exception stubs, vector 32 → PIT timer), the PIC/PIT, the panic
  printer, the kernel thread table with its context-switch glue, and the minimal C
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
- **Shell commands:** `help`, `status`, `ticks`, `ps`, `spawn`, `kill N`,
  `ls`, `vfs mkdir|write|read|list`, `echo`, `panic`, `halt`.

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
is 16 bytes): `help`, `status`, `ticks`, `spawn` ×2, `ps`, `vfs mkdir`,
`vfs write`, `vfs read`, `vfs list`, `ls`, `ps`, `kill 1`, `ps`, `ticks`,
`panic`. It asserts real ticks, worker threads with non-zero tick and work counters,
an `exited` thread after `kill`, the VFS round-trip, and the `#UD` panic output,
and requires QEMU exit code 35 (the panic path).

## What is NOT real yet (honest BLOCKED list)

- **User mode / ring 3**: there is no privilege separation, no `syscall`/sysret path
  and no system call ABI; everything runs in ring 0.
- **Protected address spaces**: one identity-mapped 1 GiB map for everything; no
  per-process page tables, no capability or quota enforcement.
- **Exception recovery**: handlers always panic and halt; there is no fault recovery,
  no signal-like delivery and no demand paging.
- **Persistent storage**: the VFS is volatile memory; no NVMe/ATA driver, no
  filesystem on disk.
- **SMP**: single CPU only; no AP bring-up, no locking beyond interrupt masking.
- **Preemption fidelity**: all kernel threads share one TLS block and one address
  space; `kill` marks a thread exited but does not reclaim its stack or run cleanup.
- **Runtime allocator**: the Blood heap does not work inside the kernel; all kernel
  data structures are fixed-size arrays.
