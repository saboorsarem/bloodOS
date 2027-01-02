# Gap analysis — what Blood 0.0.30 can and cannot do for an OS

This document is the honest ledger between bloodOS' goal (an operating system written
in pure Blood) and what the Blood 0.0.30 toolchain actually permits today. Every
"BLOCKED" item below was checked against the 0.0.30 release (compiler, stdlib and
documented guide) rather than assumed. If a future Blood release adds one of these
capabilities, the corresponding phase in [docs/ROADMAP.md](docs/ROADMAP.md) unblocks.

## Summary

| Capability an OS needs | Blood 0.0.30 | Consequence for bloodOS |
|---|---|---|
| Freestanding / bare-metal target | **Missing** — targets are Linux, macOS, Windows and wasm32 only | Phase 1 cannot produce a bootable image |
| Inline assembly | **Missing** — no `asm` construct in the language | No boot stubs, no IDT/GDT loads, no `syscall`/`iret` emission |
| Custom entry point & linker-script control | **Missing** — the runtime owns `main` and links libc | Cannot place code at `0x7C00` or an ELF entry without a runtime |
| No-allocation (`no_std`) mode | **Missing** — the runtime allocates on startup | Early boot path cannot be allocation-free |
| Raw syscall ABI (issue `syscall` with raw registers) | **Missing** — every host call goes through typed `std.sys.*` services over libc | A bloodOS syscall table cannot be invoked from Blood code |
| `unsafe` / raw memory access | **Partially present but constrained** — no pointer arithmetic outside `@ptr` FFI slices | Cannot walk page tables, MMIO registers, or descriptor tables |
| FFI / `extern` declarations | **Prohibited by project rule** — bloodOS ships zero `extern` bindings | No C shims, no assembly glue, no borrowed libraries |
| Volatile memory access | **Missing** | Cannot talk to MMIO devices reliably |
| Fixed-width and unaligned load/store primitives (`u16`/`u32`/`u64` at an address) | **Missing** — values live in typed memory, not raw addresses | No GDT/IDT/page-table construction |
| Interrupt / exception handling hooks | **Missing** | No fault handlers, no timer interrupts |
| Port I/O (`in`/`out`) | **Missing** | No serial, PS/2, or PCI access without memory-mapped I/O |
| Threads / concurrency primitives usable in a kernel | **Present for hosts only** (`std.tasks`) | Phase 2 scheduler cannot be written on top of host threads |
| Explicit memory layout control (`repr(C)`-style structs) | **Partial** (`@derive(Copy)` exists; layout guarantees not documented for OS use) | Structs cannot yet be relied on for hardware-defined layouts |

## What Phase 0 uses, and why it is enough for now

Blood 0.0.30 can build ordinary native programs on Linux, macOS and Windows. That is
exactly the surface Phase 0 needs. The delivered modules (`paths`, `args`, `envx`,
`fileops`, `procinfo`, `version`, CLI `bloodos`) are written 100 % in Blood, use only
`std.sys.*`, `std.bytes`, `std.os`, `std.fs_ops`, and `std.fs_ops.walk_dir`, and make no
direct host calls. The phase is honest because it claims nothing beyond
"a userspace tool set written in Blood".

The modules were chosen so that later phases can point them at a bloodOS runtime
instead of the host: `fileops` behind a VFS, `envx`/`procinfo` behind kernel-provided
process state, `args` behind a future process bootstrap, `paths` unchanged.

## Gap detail — by OS layer

### 1. Boot and early init (Phase 1)

- **Missing:** freestanding target, inline asm, custom linker script, custom entry
  symbol, no-runtime linking.
- **Needed from Blood:** a `--target freestanding` (or `none`) that emits an object/ELF
  with no libc and no runtime prologue; an `asm { ... }` construct for a handful of
  instructions; a way to set the entry symbol and load address.
- **Alternative unblock:** a documented `@naked` / `@entry` function attribute that
  compiles to a raw symbol with no prologue — this removes most of the need for inline
  asm at boot.

### 2. Memory management (Phase 1–2)

- **Missing:** raw pointer load/store, volatile access, page-table walks, physical
  address access.
- **Needed from Blood:** a small `unsafe` model (or `@ptr` read/write with explicit
  alignment and volatile qualifiers) plus a way to express "integer to pointer" and
  "pointer to integer" conversions.
- **What bloodOS will do when available:** a physical frame allocator over the boot
  memory map and a bump allocator for early state, reusing Phase 0's size-formatting
  and byte helpers.

### 3. Interrupts, timer, devices (Phase 2)

- **Missing:** IDT/GDT construction, `iret`/`syscall`/`int` emission, port I/O,
  volatile MMIO.
- **Needed from Blood:** inline asm (or builtins) for descriptor-table loads, interrupt
  return, port I/O, and `hlt`/`cli`/`sti`; volatile raw memory access.
- **Unblocked without asm:** serial output over a pre-configured COM port via MMIO would
  still need volatile access.

### 4. Syscall ABI and Linux compatibility (Phase 3)

- **Missing:** the ability to issue a raw syscall and to write the kernel-side entry
  that receives one; an x86-64 `syscall` entry that saves registers.
- **Needed from Blood:** inline asm (or an intrinsic `syscall(nr, a1..a6)`) and a way
  to define the kernel entry stub with a custom calling convention.
- **Scope note:** even with those, Phase 3 is a multi-release effort. bloodOS commits
  only to the syscall families listed in [docs/SYSCALLS.md](docs/SYSCALLS.md) and marks
  the rest out of scope.

## What is explicitly NOT a gap (already available)

- Text, bytes, vectors, maps, slicing, options/results, error sets — all in `std`.
- Deterministic VM tests (`blood test --engine vm`) — used for every Phase 0 module.
- Soundness/style lints (`blood lint`) and ownership checking (`blood check`).
- Native compilation to Linux/macOS/Windows binaries.
- WASM compilation — not used by bloodOS today, noted as available.

## Rules bloodOS holds itself to

1. No claim of kernel or boot until a real image boots under QEMU in CI.
2. No C, Rust, TypeScript, Node, or FFI in the repository.
3. No copied Linux kernel code, no borrowed project names.
4. Every BLOCKED item here must be removed only when the toolchain actually provides
   the capability — verified by compiling a test in CI, not by documentation alone.

## Re-checking this document

When a new Blood release ships, rerun the Phase 1 probes referenced in
[docs/ROADMAP.md](docs/ROADMAP.md). If `asm`, freestanding targets, or volatile memory
land in the language, update the table above and move the matching phase from
"blocked" to "startable" in the same commit.

---

## Phase 1 verification — what was tested in userspace, what stays blocked

Phase 1 (unreleased) built the parts of the OS that Blood 0.0.30 can actually
express and test. Nothing in the gap below was removed; Phase 1 simply filled the
space between "userspace utilities" and "kernel".

### Built and VM-tested on the host (not blocked)

- In-memory VFS abstraction (`vfs`) — path normalization, files/dirs, listing,
  tree removal.
- Process table (`proctable`) — spawn, state transitions, exit, reap, children.
- Host/config facts (`sysinfo`) — env-derived OS/home/shell/tmpdir, PATH counting.
- Shell/pipeline layer (`shell`) + CLI `shell` / `-c` — in-process composition.
- Allocator prototype (`allocs`), ring buffer (`ringbuf`), round-robin scheduler
  simulation (`schedsim`), syscall dispatch simulation (`syscallsim`).

These prove the data structures and interfaces. They do not prove a kernel.

### Still BLOCKED for real kernel prototypes / Phase 2 — exact Blood changes needed

| # | Blood change needed | Exact ask | Unblocks |
|---|---|---|---|
| 1 | Freestanding target | a `--target freestanding` (or `none`) that emits an object/ELF with no libc and no runtime prologue | Phase 1C boot path, Phase 2 kernel image |
| 2 | Custom entry point and linker layout | a way to name the entry symbol (`_start` / boot stub) and control section placement/load address | Boot entry, `0x7C00` or ELF entry |
| 3 | Inline assembly (or privileged intrinsics) | an `asm { ... }` construct or builtins for `lgdt`, `lidt`, `sti`, `cli`, `hlt`, `iretq`, `invlpg`, `syscall` and register saves | IDT/GDT setup, interrupt returns, syscall entry, context switch |
| 4 | Unsafe / raw memory access | `unsafe` blocks or explicit raw pointer load/store with volatile qualifiers and integer↔pointer conversions | Page tables, physical frame allocator, MMIO, descriptor tables |
| 5 | No-allocation runtime mode | a `no_std`/no-alloc build mode (or explicit allocator hook) so early boot never calls the host allocator | Early boot, panic path, kernel heap design |
| 6 | Raw syscall / ABI layer | a way to issue a syscall by number with register arguments and receive a value/errno, plus a way to enter the kernel from user mode | Phase 3 Linux ABI compatibility |
| 7 | Volatile MMIO and port I/O | volatile typed loads/stores at fixed addresses, and `in`/`out` if port I/O is used | Serial console, timer, keyboard, PCI |
| 8 | Interrupt/exception hook model | a way to install handlers for hardware interrupts and CPU faults | Phase 2 interrupts, timer tick, scheduler |
| 9 | Concurrency usable without a host | a kernel-safe task/context primitive (host `std.tasks` cannot run in ring 0) | Scheduler, per-process execution |
| 10 | Documented struct layout guarantees | stable layout for structs used at hardware boundaries (GDT/IDT/page-table entries) | Hardware interface structs |

**Project rule stays:** FFI is not an acceptable workaround. BloodOS does not add C,
Rust, TypeScript, Node or `extern` bindings; if Blood cannot express something, the
gap stays documented here until a Blood release adds the capability.

### What Phase 2 will need that Phase 1 prototypes already shape

- `allocs` → physical frame allocator once raw memory and the boot memory map exist.
- `ringbuf` → console/log ring once MMIO serial output exists.
- `schedsim` → real scheduler once a timer interrupt and context switch exist.
- `syscallsim` → syscall table once `syscall` entry and user-memory access exist.
- `vfs` / `proctable` → kernel-backed VFS and process table once the kernel owns memory.


---

## Phase 2 — COW fork, bidirectional VFS, locking and the SMP shape through a boundary

A real x86-64 kernel boots in QEMU, runs a Blood serial shell, schedules kernel threads
and isolated ring-3 processes preemptively, serves a bidirectional in-memory VFS,
loads a static ELF64 user program with argv/env, forks with copy-on-write pages, waits
on children, and exposes a user FD surface (open/create/read/write/close/readdir/
unlink). Both `int 0x80` and `syscall`/`sysret` work with `swapgs` per-CPU GS state,
and spinlocks guard shared allocators.

Delivered this pass (inside the documented boundary):

- **COW fork.** The user region is now 512 × 4 KiB PTEs over a refcounted 16 MiB page
  pool (was one 2 MiB huge page per slot). `fork` copies PTEs, clears writable and
  sets a software `PTE_COW` bit in both processes, and bumps page refcounts. A write
  to a shared page raises `#PF`; the exception stub now supports resuming (`iretq`
  when the C handler returns 1) and `cow_fault` gives the writer a private copy (or
  re-enables write when it is the sole owner). `run 13` proves the isolation: the
  child writes `C`, the parent still sees `A`. Process exit/fault/kill drop every
  page reference and reclaim the page-table pages.
- **Bidirectional VFS/FD sync.** The Blood shell publishes `vfs write` files into the
  boundary's hosted table (user `open` sees them); `bloodos_vfs_host_read` and
  `bloodos_vfs_host_dir` expose the hosted table back to the shell, so `vfs read`
  and `vfs list` show files user programs created, wrote or unlinked (`run 11`
  leaves `fromuser`; the shell prints `vfs: fromuser = written by user`).
- **Locking for the SMP shape.** `spin_lock_irqsave`/`spin_unlock_irqrestore` guard
  the page pool, page-table pool and hosted VFS table.
- **SMP bring-up.** `acpi_collect_cpus` walks RSDP -> XSDT/RSDT -> MADT (LAPIC and
  x2APIC entries) to count the CPUs; the BSP enables x2APIC (`IA32_APIC_BASE` bit 10,
  SVR 0x1FF) and starts each AP with INIT-SIPI-SIPI. `boot/ap_trampoline.S` is copied to
  physical 0x8000: the AP walks 16 -> 32 -> 64-bit through a temporary GDT (0x08 code32,
  0x10 data, 0x18 code64), then loads the kernel GDT copy, its stack, IDT, CR3 and
  `cpu_local` (via `IA32_GS_BASE`) and enters `ap_main`. Online APs idle with
  interrupts enabled and answer TLB shootdown IPIs (vector 0x81: reload CR3, x2APIC EOI,
  bump `cpu_ipis`). `smp_tlb_shootdown()` fires on every COW resolution and process
  teardown. `cpus` prints per-CPU online state, BSP timer ticks, AP idle loops and IPI
  counts; verified in QEMU with `-smp 2` and `-smp 4`. Each AP also gets its own
  LAPIC timer (periodic, vector 0x82) that ticks its `cpu_ticks` entry, so `cpus`
  shows independent per-CPU time.

What is still BLOCKED and what Blood would need:

| Need | Status | What remains blocked |
|---|---|---|
| Freestanding target (no libc, no runtime) | Missing — boundary shim | every kernel without the shim |
| Inline assembly / privileged intrinsics | Missing — traps, GDT/TSS, CR3, MSRs, swapgs, page tables in the boundary | kernel/scheduler code written wholly in Blood |
| No-allocation runtime mode | Missing — fixed pools | kernel objects must come from static pools |
| SMP | Working (kernel jobs + single user slots on APs) — ACPI/MADT parse, INIT-SIPI-SIPI trampoline, x2APIC IPIs, TLB shootdown, per-CPU LAPIC timer (0x82), per-CPU run queue/current slot, per-CPU TSS with its own `rsp0`, per-CPU `current_thread` via `gs`, and `runap N` hands a user slot to an AP which switches into it with its own TSS `rsp0` and the process CR3, runs the program in ring 3 and switches back on exit. New user slots go to the least-loaded AP and `balance` moves ready slots off an overloaded AP; the BSP still owns kernel threads and the shell. **Migrating a running slot is BLOCKED:** it needs a stop-the-slot IPI (a new vector, e.g. 0x84, delivered to the CPU that owns the slot) whose handler saves the full register frame and instruction pointer into the slot, releases the per-CPU kernel stack and TSS `rsp0`, marks the slot ready on the target CPU and switches that CPU away; then the target CPU must resume from the saved frame with the slot's CR3, re-arm `current_thread`/`owner`/`cpu`, and the TLB shootdown for the old CPU must be ordered before the new one runs the slot. The kernel has per-CPU current/owner tracking and the IPI machinery (0x81 TLB, 0x82 timer) but no context save/restore for a running user slot outside the interrupt return path | full multi-core user scheduling with preemptive balancing |
| Dynamic ELF (`PT_INTERP`, relocations, ASLR) | Blocked — static ET_EXEC only, loaded at its linked `0x40000000`. A dynamic loader needs: parsing `PT_INTERP`/`PT_DYNAMIC` from the ELF program headers, mapping the interpreter, reading the dynamic section (DT_NEEDED/DT_STRTAB/DT_SYMTAB/DT_RELA/DT_RELASZ), applying RELA relocations over the mapped segments, filling the GOT/PLT, and a linker path plus shared-object pool in the VFS — none of that exists in the kernel or the image, and Blood 0.0.30 has no shared-library build mode for the target | libc-linked/distro binaries |

| Kernel-fault recovery | Partial — kernel faults still panic and halt, but a *probe* of an address is recoverable: `bloodos_probe_read` (boot.S) marks `probe_active`, reads the qword and the exception handler compares the faulting RIP with the probe window; a hit rewrites the saved frame's RIP to the fixup label (the stub now passes the register frame as the 5th handler argument) instead of panicking, and the function returns 0. The `probe ADDR` shell command exercises it (a shell command continues to run afterwards). A general fixup table for arbitrary kernel faults and a setjmp-style recovery frame for Blood code are still missing | general kernel-fault recovery for Blood code |
| Kernel-fault recovery | Blocked — kernel-mode faults still panic and halt; only user faults and COW resolution resume | recovering from kernel faults |
| Quotas / accounting | Basic — capability masks, fixed slot/region/FD pools and a byte quota on the shell VFS (`vfs quota <bytes>`); no per-process byte accounting | resource limits per process |
| VFS model | Flat hosted table (12 × 8 KiB) + built-in files; no directories, no persistence | real filesystems |
| Persistent storage | Partial — polled ATA PIO plus a `BOFS` volume (superblock at LBA 1, 24-byte directory entries, files at their LBA) that `fs ls|read|mount` exposes and mounts into the hosted VFS; `fs write` rewrites an existing file in place and updates its superblock size, and the bytes persist in the disk image. No file creation, no allocator, no NVMe | NVMe/ATA drivers, full writable filesystem |
| In-kernel Blood heap | Partial — a Blood bump allocator over a 512-byte static arena (the `heap` shell self-test) works; kernel objects still come from fixed pools because Blood cannot allocate from a raw pointer | dynamic kernel allocations |

**Next:** dynamic ELF needs a relocator and more than one region; user-process load
balancing and migration across CPUs.

## Not started — bootloader, drivers, installer (design notes)

| Item | Status | What it needs |
|---|---|---|
| UEFI bootloader | Working — `tools/build-iso.sh` builds a hybrid GRUB ISO (BIOS multiboot + El Torito EFI image when `grub-efi-amd64-bin` is installed), `scripts/boot-uefi-qemu.sh` boots it under OVMF in QEMU and CI asserts the kernel banner under UEFI. `scripts/make-disk.sh` turns the ISO into a raw disk/USB image (dd / Rufus). An in-tree PE32+ EFI loader now exists (`boot/efi/loader.c`, built by `tools/build-efi.sh` with `clang --target=x86_64-unknown-windows -fuse-ld=lld`): `tools/make-efi-esp.py` puts it on a FAT32 ESP as `\EFI\BOOT\BOOTX64.EFI` `scripts/boot-efi-loader-test.sh` boots it under OVMF, requires the loader banner and the kernel's own `Hello from bloodOS!`, and the follow-up hand-off is described below. Two requirements were what made the earlier attempts fall through to the next boot option: the image needs a `.reloc` directory (forced by a `volatile` table of function pointers) and the ESP must be a FAT32 volume with enough clusters (a small image makes OVMF report `Not Found` and skip the boot option even with the file present; 70 MB works). The loader now hands off to the kernel: it reads `\EFI\BOOT\KERNEL.ELF` through `EFI_LOADED_IMAGE_PROTOCOL` -> device handle -> `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL` into a static 2 MiB buffer, parses the ELF64 `PT_LOAD` segments, copies `p_filesz` bytes to their linked physical addresses (0x100000 upward; the 28 MB `.bss` is left to the kernel stub because `allocate_pages(AllocateAddress)` for it fails in the UEFI memory hole), passes a zeroed `multiboot_info` with magic `0x2BADB002`, exits boot services, and `boot/efi/jump.S` drops to 32-bit protected mode with paging off and jumps to `e_entry` (EAX = magic, EBX = mbi). `scripts/boot-efi-loader-test.sh` now requires both the loader banner and `Hello from bloodOS!` under OVMF. The mode-switch caller reads its arguments in `rcx`/`rdx`/`r8`: the loader is a Windows PE target, so the MS x64 ABI applies. Still missing: the hand-off block carries no memory map or RSDP, so the EFI path reports `no MADT: single CPU only`; GRUB is still what the in-kernel ESP writer targets and what the ISO path uses | memory map/RSDP in the hand-off, writing the loader and kernel ELF from inside the kernel |
| Linear framebuffer console | Working — the kernel takes the framebuffer from the multiboot info when the loader supplies one (GRUB/UEFI) and otherwise programs the Bochs VBE interface of the standard VGA adapter for a 1024×768×32 linear mode, reading the aperture from PCI BAR0. Every serial character is mirrored to the screen with a built-in 5×7 font, with wrapping and scrolling; COM1 stays the primary console. QEMU asserts the mode line on COM1 and a screendump with ink | no font scaling, no graphics primitives, no double buffering |
| PS/2 keyboard | Working — i8042 port-I/O driver, IRQ1 on vector 0x21 (IDT gate installed alongside the PIT/IPI gates), scancode set 1 decoded into ASCII with the shift map (left/right shift, uppercase letters and the shifted symbols), the 0xE0 extended prefix (keypad enter/slash/asterisk, cursor left as backspace, cursor right as space) and a 64-byte ring the shell drains; COM1 input still works. QEMU's monitor `sendkey` types `help` and `echo SHIFT!` and the shell answers | caps lock, Ctrl/Alt, cursor movement in the line editor, USB (HID/xHCI) keyboards, keyboard LEDs |
| NVMe | Working (read, write, two IO queue pairs, MSI-X completion interrupts, namespace list) — the shim scans PCI for class 0x010802, maps BAR0 through the 2–4 GiB identity window, brings the controller up with a 64-entry admin queue pair (Identify Controller) and reads the Active Namespace ID list (CNS=2), picks the first active namespace and identifies it (printing its sector count), creates two IO queue pairs with IEN set, walks the PCI capability list for MSI-X, points its first table entry at vector 0x83 on this CPU and enables it once the IDT gate is installed, and serves the block layer through NVM read (0x02) / NVM write (0x01) commands; the completion interrupt arrives on vector 0x83 and is counted (`nvme` shell command), while the command wait loop still polls the completion queue as a fallback. Sectors rotate across the two IO queues | per-CPU queues, queue count from Identify Controller, namespace management beyond namespace 1 |
| Network | Working (IPv4, UDP, DHCP, TCP sockets, ICMP echo, ARP cache; interrupt-driven RX) — an e1000 (82540EM): PCI scan for class 0x020000, BAR0 MMIO, reset, MAC from the EEPROM, RX and TX descriptor rings. The controller's PCI interrupt line is read from config space, an IDT gate is installed for `0x20 + irq` after the IDT is built, the PIC mask is cleared and RXT0/LSC are unmasked: `bloodos_eth_isr` acknowledges the device, drains the RX ring into a 12-frame software queue and EOIs the PIC, and `net_rx` pops from that queue (a polled drain stays as a safety net). Disabling the polled drain still passes the ARP/DHCP/UDP and TCP tests, which is what proves the ISR delivers the frames. TX completion is waited on per descriptor (DD bit) although the TXDW interrupt is enabled and counted in the ISR; each descriptor owns its own transmit buffer. An 8-entry ARP cache resolves and remembers next hops (`net arp` requests, `net cache` prints it); IPv4 builds headers with checksums; UDP sends and receives datagrams; DHCP does DISCOVER → OFFER → REQUEST → ACK (`net dhcp`); ICMP echo (`net ping`) sends a request to the gateway and reports the reply; TCP keeps a four-slot socket table: a client (`net tcp <port>`: SYN/SYN-ACK/ACK, one segment with retransmission, in-order receive with ACKs, FIN close), several sockets open at once (`net multi <port>`: three sockets, one line each, every reply printed), a listener (`net listen <port>`) and a listener with a backlog (`net backlog <port>`: an incoming SYN creates a child socket in SYN-RCVD state and accept hands out the completed ones). Segments are demultiplexed by 4-tuple, segments that arrive ahead of the expected sequence wait in a small per-socket reorder buffer and drain when the gap fills, and an ICMP destination-unreachable or time-exceeded quoting one of our segments marks the matching socket failed. `scripts/run-net-test.sh`, `scripts/run-tcp-test.sh`, `scripts/run-tcp-listen-test.sh`, `scripts/run-tcp-multi-test.sh` and `scripts/run-tcp-backlog-test.sh` cover all of it against QEMU's user-mode network. Still missing: a 1400-byte receive buffer per socket, no window scaling, a backlog of at most four sockets, ICMP errors surface only through connect/send/recv, TX completion is polled, and the receive queue holds 12 frames | larger windows and buffers, deferred TX reclamation |
| Graphics | Partial — framebuffer primitives with a 1024×768×32 back buffer: `fb_rect`, Bresenham `fb_line`, scaled text from the built-in 5×7 font and `fb_flip`; the `fb` shell command draws a demo frame and the keyboard test asserts the screendump ink. No GPU acceleration, alpha blending, clipping stacks or window system | compositor, more fonts, acceleration |
| Installer / USB image | Partial — `tools/install-disk.sh` (host) partitions a disk (ESP type 0xEF at LBA 2048, BOFS type 0x99 filling the rest), formats the ESP with `mkfs.vfat` and installs GRUB for `x86_64-efi` and `i386-pc`; `tools/make-bofs-disk.sh` builds a BOFS-only image. Inside the kernel `install list` enumerates block devices, `install bofs <0|1>` writes an MBR + BOFS superblock + file through `Console.disk_write`, and `install esp <0|1>` formats a FAT32 EFI system partition (BPB, FSInfo, two FATs, cluster 2 root) and writes `/EFI/BOOT/grub.cfg`, `/boot/grub/grub.cfg` and `/install.txt`; `scripts/run-esp-install-test.sh` parses the resulting image from the host side to prove the filesystem is valid. **BLOCKED — the boot stages.** The kernel cannot write the GRUB stages: `BOOTX64.EFI` (`x86_64-efi`) and `boot.img`/`core.img` (`i386-pc`) are GRUB build artefacts that are not part of this repository, and the kernel has no GRUB modules to synthesise them. Nor does it have a copy of its own ELF image: it runs from memory and cannot read the boot medium. Two in-tree replacement-loader attempts were made with a PE32+ EFI application (`clang --target=x86_64-unknown-windows` + `lld-link /subsystem:efi_application`), embedded in the kernel with its flat image and an entry-address file and written to a FAT32 ESP with multi-cluster chains (verified from the host side). The first image had no `.reloc` directory and OVMF never executed it; adding a volatile table of function pointers produced `.reloc` (data directory 5 at 0x4000, 12 bytes) and OVMF then ran it once — the page fault at 0xA5003 was inside the loader, which had called its console helper before `EFI_SYSTEM_TABLE` was set — but after that fix the firmware fell through to the next boot option without executing the image at all, repeatably across rebuilds. Both attempts were reverted; an in-tree UEFI loader needs debugging under OVMF before it can be shipped, and legacy BIOS would still need GRUB stages; the writer emits FAT32 long-file-name entries (checksummed 13-character UTF-16 chunks) and a third directory level, both parsed back by `scripts/run-esp-install-test.sh` | in-tree UEFI loader that OVMF runs reliably, GRUB stage blobs, a kernel-self-image path |
| USB HID keyboards (xHCI) | Working (polled, hot-plug, one hub level) — the shim finds the xHCI controller on PCI (class 0x0C0330), maps BAR0, halts and resets it, sets up the command ring, event ring and device context array, then Enable Slot → Address Device (64-byte EP0 on high speed, 8-byte otherwise) → Evaluate Context to the device's real bMaxPacketSize0 → control transfers to read the device and configuration descriptors → SET_CONFIGURATION / SET_IDLE / SET_PROTOCOL(boot) → Configure Endpoint for the interrupt-IN endpoint. 8-byte boot-protocol reports are decoded (letters, digits, shifted symbols = modifiers 0x02/0x20) into the same key ring the PS/2 driver fills; the endpoint ring and event ring are polled from `bloodos_serial_getc`. **Hot-plug:** PORTSC connect status is watched on every poll; a lost connection disables the slot and prints `[usb] keyboard disconnected`, a reconnect re-enumerates the port with fresh rings and keeps the shell working without a reboot (`scripts/run-usb-hotplug-test.sh` drops and re-adds the device through the QEMU monitor). **Hubs:** a device whose device descriptor says class 0x09 is enumerated with its own control ring, its hub descriptor (bNbrPorts) is read, every downstream port is powered (SetPortFeature PORT_POWER), GetPortStatus is polled and a connected port is reset and its device addressed with the hub route string (`scripts/run-usb-hub-test.sh` plugs the keyboard into port 1.2 of a `usb-hub`). Contexts are built with 32-byte strides (HCCPARAMS1.CSZ=1 controllers are handled like QEMU models them); one hub level and one keyboard are supported, the hub's own ports are polled rather than interrupt driven, there is no interrupt-IN interrupt and no NKRO beyond the six-key boot report | xHCI interrupts, cascaded hubs, NKRO reports |
| Open flake — `run 2` invalid opcode | Not fixed — root cause narrowed, reproducible about one QEMU run in four (a shortened reproducer with only the demo programs, `churn 30`, `runap 0` and `run 2` was clean in 18 consecutive runs, so the trigger needs the fuller command sequence). A second catch showed a general-protection fault with `rip` inside the `threads` array and the frame words `rax = &threads[1]`, `rcx = 0x1501000`, `rdx = 1` with a ring-3 timer frame above them (rip `0x40000003`, the spin loop). The symptom is `PANIC: unhandled CPU exception`, vector 6, right after `run 2` prints `spawned user pid 50` (which is what turns Kernel CI red: the next assertion, `net: online 1 mac`, never matches). The panic dump now prints the faulting CPU, current slot, CS, RSP, the eight words above the exception frame and the last eight scheduler switches. What those showed: the fault is in ring 0 on CPU 0 with the freshly recycled slot 1 loaded, the `rip` sits inside the `threads` array (a data pointer had become the jump target) and a sibling slot-1 word had been replaced by `&threads[1]`. Mitigations landed: a slot that any CPU is still executing is never recycled (`slot_running_anywhere`), the per-CPU AP run queue is 32 deep so `work 8` always queues all eight jobs, and `scripts/run-qemu.sh` waits for the `bloodOS> ` prompt plus a quiet line before typing the next command (that alone fixed the separate "swallowed command" failures). What remains blocked: pinning which writer overwrites the top of the recycled slot's kernel stack — the next step is a switch-trace run that catches the fault with the new `sw:` dump | a scheduler/stack-lifetime fix |

Kernel-fault recovery stays blocked as before: kernel-mode faults panic and halt; only
user faults and COW resolution resume.
