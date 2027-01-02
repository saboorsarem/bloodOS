# BOOT — how the bloodOS kernel boots

This is the Phase 3 multiprocessing kernel image with isolated, preemptible ring-3
processes, copy-on-write `fork` over 4 KiB page tables, an ELF64 program loader for
`exec` (with argv/env), `wait`, bidirectional VFS-backed user file descriptors
(`open`/`read`/`write`/`readdir`/`unlink`),
and both `int 0x80` and `syscall`/`sysret` syscall entries with per-CPU GS state.
It is real: the kernel builds from Blood 0.0.30 sources
plus a minimal assembly/C hardware boundary, boots under QEMU x86-64, prints
`Hello from bloodOS!` on the serial console, runs a preemptive round-robin scheduler
over kernel threads and ring-3 processes, gives each process its own page tables with
supervisor-only kernel mappings, serves an in-memory VFS from the shell, dispatches
`int 0x80` / `syscall` syscalls (`write`, `exit`, `ticks`, `read`, `open`, `close`,
`fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`) with per-process capability
masks, loads a real ELF64 user program from the hosted VFS with argv/env, opens and
writes files in the Blood-published VFS and the built-in file table, recycles
page-table pages when processes exit, kills faulting user programs instead of
panicking, and panics through real IDT exception handlers for kernel faults. Nothing in
this document is a simulation unless it says so.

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
- **Ring-3 user mode with per-process address spaces.** `user_init()` installs a
  7-entry GDT (null, kernel code/data, user code `0x1B`, user data `0x23`, TSS
  `0x28`). Each process gets its own PML4 + PDPT + user PD from a static page-table
  pool: `PDPT[0]` maps the shared kernel PD (the 1 GiB identity map) supervisor-only —
  U/S=0 at every level — and `PDPT[1]` maps one 2 MiB physical region (from a static
  16 MiB pool, one per slot) at user VA `0x40000000` with U/S=1. The demo blobs are
  assembled in `boot/boot.S` (section `.userblobs`), copied into the process region
  and entered by `iretq` via the `bloodos_user_start` trampoline. `sched_pick()`
  loads the process CR3 and installs the process's 16 KiB kernel stack in `TSS.rsp0`.
- **Preemptive ring 3.** User processes are ordinary scheduler slots that run with
  `IF=1`: the PIT timer preempts them, switches between ring-3 processes and kernel
  threads, and returns through `iretq`. `ps` shows user slots accumulating ticks.
- **Syscalls (`int 0x80`).** The DPL3 gate's stub saves the full frame, calls the
  dispatcher (it writes the return value into the frame's `rax`) and `iretq`s. The
  dispatcher rejects any call whose saved CS is not CPL3 and validates user pointers
  against the process's own region. Syscalls: `1 write(fd, buf, len)`,
  `2 exit(code)`, `3 ticks()`, `4 read(fd, buf, len)` (fd 0 console, nonblocking;
  file FDs), `5 open(path, path_len, flags)`, `6 close(fd)`. `open` serves a small
  read-only kernel file table (`motd`, `info`), not the Blood VFS.
- **Capability/quota model (basic).** Every slot carries a capability mask
  (`console=1`, `vfs=2`, `ticks=4`) enforced per syscall; the `nocap` demo has
  only `console` and gets `-1` from `open`. Fixed quotas: 2 MiB user region, 8
  process slots, 8 FDs, 64 page-table pages.
- **User fault recovery.** When an exception arrives with CS at CPL3, the handler
  prints `USERFAULT: ring-3 process killed` with vector/name, error code, RIP (and
  CR2 for #PF), marks the slot exited with status 139 and schedules another thread;
  the shell keeps running. Kernel faults still panic and halt.
- **fork (copy-on-write) / wait / exec / ELF loader.** `fork()` (syscall 7) shares the
  caller's user pages with a fresh slot: it allocates the child's page tables, copies
  each PTE, clears writable and sets the software `PTE_COW` (bit 0x200) in both
  processes, bumps the page refcounts, reloads the parent CR3 and synthesises a child
  context that resumes with `rax=0` (the parent gets the child's pid) through a
  `bloodos_user_start_fork` trampoline. A write to a shared page raises `#PF`; the
  exception handler now has a resume path (the stub returns through `iretq` when the C
  handler returns 1) and `cow_fault` gives the faulting process a private copy when the
  refcount is > 1 (or just re-enables write). `run 13` forks a child that writes `C`
  to a shared variable while the parent still sees `A`. `wait(pid, status_ptr)` (syscall 10)
  yields the parent until a child slot exits, stores the child's exit code in
  `*status_ptr` and marks it reaped. `exec(name, len, argv, envp)` (syscall 8)
  resolves `name` against the hosted VFS first (an ELF64 image is parsed: ET_EXEC,
  x86-64, PT_LOAD segments mapped into the process's 2 MiB region at their v_addrs,
  `e_entry` honoured), then against the built-in blobs (`hello`, `fault`, `spin`,
  `file`, `nocap`, `peek`, `read0`, `fork`, `exec`, `sysq`, `waitfork`,
  `fdops`, `loader`). Up to 4 argv and 4 envp strings (32 bytes each) are copied to the
  top of the new region and passed at entry as `rdi=argc`, `rsi=argv`, `rdx=envp`.
  The ELF image itself is a real static binary built at build time: `user/init.S`
  (freestanding assembly using the `syscall` instruction) is assembled and linked at
  `0x40000000` with `user/user.ld` and embedded into the kernel boundary as
  `initrd.h`, then published as the hosted VFS file `init.elf` at boot. `run 12`
  execs it with argv `[init.elf, from-exec]` and envp `[BLOODOS=1]`; it prints both
  and exits 42.
- **Bidirectional VFS-backed user FDs and FD surface.** When the Blood shell writes a
  VFS file it publishes the name and data into the boundary's hosted-file table
  (`bloodos_vfs_publish`, 12 files × 8 KiB); user `open()` searches hosted files
  first, then the built-in `motd`/`info` table. The direction back is
  `bloodos_vfs_host_read` / `bloodos_vfs_host_dir`: the Blood shell's `vfs read` and
  `vfs list` consult the hosted table first, so files created/written/unlinked by user
  programs show up in the shell (`run 11` leaves `fromuser` and the shell's
  `vfs read fromuser` prints `written by user`). Hosted-table access is guarded by a
  spinlock. The FD surface is `open` (with
  `flags & 1` = O_CREAT), `read`, `write` (overwrites the hosted file content),
  `close`, `readdir(index, buf, cap)` (next hosted name) and `unlink`. The QEMU
  test writes `motd` from the shell and reads it from user mode, then creates
  `userfile`, writes and reads it, lists it with `readdir` and removes it with
  `unlink`.
- **Page-table reclamation.** `pt_owner[64]` records which slot owns each 4 KiB
  page-table page; `pt_free_slot` returns a slot's three pages to the pool on exit,
  fault, `kill` and slot reuse. The `churn N` shell command spawns and reaps N
  processes (`wait_pid` yields until the slot exits); 30 cycles would exhaust the
  64-page pool without freeing.
- **`syscall` / `sysret` with per-CPU GS state.** `EFER.SCE` is set, `STAR` = kernel
  CS 0x08 / user base 0x10, `LSTAR` = `bloodos_syscall_entry`, `SFMASK` clears IF
  and DF. The GDT was reordered so `sysret` loads CS=0x23 (user code, GDT index 4)
  and SS=0x1B (user data, index 3). A per-CPU struct (`cpu_local`: `gs:0` kernel
  stack top, `gs:8` user-RSP scratch) is installed through `IA32_GS_BASE`, and every
  user↔kernel transition swaps GS: `swapgs` in all four stubs (timer, #exc,
  `int 0x80`, `syscall`) and the two `iretq` entry trampolines. The `syscall` entry
  parks the user RSP in `gs:8`, takes the process kernel stack from `gs:0`, builds the
  same frame the `int 0x80` stub builds, calls the dispatcher and returns with
  `sysretq`. This is the shape SMP needs (one `cpu_local` per core); the build is
  still single CPU. `int 0x80` remains available; the `sysq` demo uses `syscall`.
- **SMP bring-up.** Simple spinlocks with `irq_save`/`irq_restore`
  (`spin_lock_irqsave`) guard the physical page pool, the page-table pool and the
  hosted VFS table. `smp_init()` finds the RSDP in the F-segment, walks the XSDT/RSDT
  to the MADT and collects the LAPIC/x2APIC entries, enables x2APIC on the BSP
  (`IA32_APIC_BASE` bits 10-11, SVR 0x1FF) and sends INIT-SIPI-SIPI to every AP with
  APIC id != the BSP's. `boot/ap_trampoline.S` is copied to physical 0x8000: the AP
  starts in real mode, installs a temporary GDT (0x08 32-bit code, 0x10 data, 0x18
  64-bit code) from 0x8C00, enters protected mode, loads the BSP's CR3, sets PAE/SSE,
  EFER.LME and CR0.PG, switches to the 64-bit selector 0x18, then lgdt's the kernel GDT
  copy at 0x8B00 and far-returns to the kernel selector 0x08. It then takes its stack
  (0x1240060 + i*8 KiB), its `cpu_local` through `IA32_GS_BASE`, the BSP's IDT and
  calls `ap_main(i)`. APs enable x2APIC, mark themselves online, `sti` and idle. A TLB
  shootdown is a fixed IPI on vector 0x81: `bloodos_ipi_isr` reloads CR3, writes the
  x2APIC EOI and bumps `cpu_ipis`. Each AP programs its own LAPIC
  timer (divide 16, periodic, vector 0x82 → `bloodos_apitimer_isr` bumps that CPU's
  `cpu_ticks` and writes the x2APIC EOI), so every CPU keeps its own time. The
  scheduler is still one run queue on the BSP — per-CPU run queues are the next SMP
  step — and `cpus` shows the per-CPU online state, timer ticks, AP idle loops and IPIs.
  Each CPU gets its own TSS descriptor (`GDT_TSS_BASE + 2*cpu`, selector
  `0x28 + 16*cpu`) with its own `rsp0`; the kernel GDT copy handed to the AP is 168
  bytes and its `lgdt` pointer lives at 0x8AE0 (putting it at 0x8B40 clobbered the TSS
  descriptors). The AP loads its own TSS with `ltr` in `ap_main`, and
  `current_thread` is per-CPU via `gs:16`. `runap N` gives a user slot to an AP
  (`thread.owner = cpu`): the AP's loop calls `ap_run_slot`, sets its TSS `rsp0` and
  the process CR3, switches into the slot's prebuilt ring-3 frame and, on exit or
  yield, `sched_pick` switches back to the AP's idle context; `cpus` reports per-CPU
  `user N` entries.
- **Polled ATA PIO + per-CPU run queues.** `disk [lba]` reads one 512-byte sector from
  the primary IDE channel (LBA28 READ SECTORS, polled, IRQ14 acknowledged and ignored),
  publishes the text as `disk0` in the hosted VFS and prints it. `work N` enqueues N
  jobs into the APs' per-CPU run queues; each AP runs its own queue in `ap_main`
  (`cpu_current` = 1 while a job runs) and counts `cpu_work`, so `cpus` shows
  `work N` per CPU.
- **BOFS read-only filesystem.** LBA 1 of the ATA disk holds a superblock (`BOFS`,
  entry count) followed by 24-byte directory entries (16-byte name, u32 LBA, u32 size);
  `fs ls` prints the directory, `fs read <name>` reads a file's sector and prints it,
  `fs write <name> <text>` rewrites that file in place (ATA WRITE SECTORS + cache flush,
  superblock size updated) and `fs mount` publishes every file into the hosted VFS so
  `vfs list`/`vfs read` see them. File creation remains blocked.

### Framebuffer console and PS/2 keyboard

`bloodos_boot_init` reads the multiboot info the loader passes: when flag bit 12
is set and the framebuffer is direct RGB at 32 bpp, that address, pitch and
geometry are used. Otherwise the shim programs the Bochs VBE registers
(`0x1CE/0x1CF`) for 1024×768×32 and reads the aperture from PCI BAR0 of the VGA
device (`00:02.0`). The aperture is mapped through a dedicated page directory
(`pdpt[3]`, the 3–4 GiB window) that every user address space also carries, and
the kernel reports the mode on COM1:

```
[fb] linear framebuffer 00000000fd000000 0400x0300 00001000
```

`serial_putc` mirrors every character to that framebuffer with a built-in 5×7
font (8×8 cells, wrapping and scrolling), so the banner and the shell appear on
screen while COM1 stays the primary console.

The NVMe driver (`nvme_boot`) scans PCI for a controller (class/subclass/prog-if
`0x010802`), enables memory space and bus mastering, maps BAR0 through the same
3–4 GiB window, stops the controller, sets up a 64-entry admin queue pair in
static 4 KiB arrays (identity mapped, so their virtual addresses are physical),
enables the controller, runs Identify Controller, creates one IO completion and
submission queue pair and issues an NVM read (opcode 0x02, nsid 1, LBA 1). It
reports:

```
[nvme] controller online, bar febf0000
[nvme] read lba 1: BOFS ok
```

`scripts/run-nvme-test.sh` boots QEMU with `-device nvme,drive=nvme0` and a
namespace whose LBA 1 carries the BOFS superblock, and asserts that line.

The keyboard driver is plain port I/O: IRQ1 is unmasked by `pic_remap`, a gate
is installed on vector 0x21, the ISR reads the scancode from port 0x60, decodes
set 1 into ASCII and pushes it into a 64-byte ring; `bloodos_serial_getc` drains
that ring before falling back to COM1. It handles the shift keys (0x2A/0x36, release
0xAA/0xB6) with a full shifted symbol map, and the 0xE0 extended prefix (keypad enter,
keypad slash and asterisk, cursor left as backspace, cursor right as space).

`scripts/run-kbd-test.sh` drives it with QEMU's monitor `sendkey` (no serial input),
types `help` and `echo SHIFT!` (shifted keys), checks that the shell answered, then
dumps the screen to assert the framebuffer console has ink.

**USB HID keyboards (xHCI)** work. `xhci_kbd_boot` runs after the NVMe probe: it finds
the controller on PCI (class 0x0C0330), maps BAR0, halts and resets it, programs
CONFIG/DCBAAP/CRCR and the event ring segment table, then runs Enable Slot, Address
Device (EP0 max packet 64 on high speed, 8 otherwise), reads the device descriptor,
updates EP0 with the real bMaxPacketSize0, reads the configuration descriptor, issues
SET_CONFIGURATION, SET_IDLE and SET_PROTOCOL(boot) over control transfers, and finally
Configure Endpoint for the interrupt-IN endpoint. 8-byte boot-protocol reports are
decoded into the same key ring the PS/2 driver feeds, with the shift modifiers applied,
and both the interrupt-IN ring and the event ring are polled from `bloodos_serial_getc`.
`scripts/run-usb-kbd-test.sh` boots `-device qemu-xhci -device usb-kbd`, types `help`
through the monitor and asserts `[usb] xHCI keyboard online`, `[usb] HID report
received` and the shell's answer.

Known limits: contexts are built with 32-byte strides (QEMU models CSZ=1 controllers
that way and CSZ=0 hardware agrees), there is no hot-plug or port-change handling, no
hub traversal and the driver only consumes the six-key boot report.

### IPv4, UDP and DHCP

Above the polled e1000: an IPv4 header builder with checksums, a UDP send/receive pair
and a DHCP client. `net dhcp` does DISCOVER → OFFER → REQUEST → ACK against QEMU's
user-mode DHCP server and prints `net: dhcp ip 10.0.2.15/255.255.255.0 gw 10.0.2.2
dns 10.0.2.3`; `net udp` resolves the gateway with ARP, sends a DNS query and waits for
the reply. Waits are tick based (`timer_ticks`), everything is polled.

### In-kernel installer

`install list` enumerates the block devices, `install bofs <0|1>` writes an MBR with a
0x99 BOFS partition at LBA 2048 and a superblock plus one file, and `install esp <0|1>`
formats a FAT32 EFI system partition (BPB, FSInfo, two 1024-sector FATs, root cluster 2)
and writes `/EFI/BOOT/grub.cfg`, `/boot/grub/grub.cfg` and `/install.txt`. The GRUB boot
stages themselves (`BOOTX64.EFI`, `boot.img`/`core.img`) are still installed by the host
through `tools/install-disk.sh`; the kernel has no GRUB binaries and no copy of its own
ELF image to place on the ESP (the in-tree loader below boots from a host-built ESP with the
kernel ELF next to it). The host tools remain the supported install path and the GRUB
stages are still installed by them.

### In-tree UEFI loader (boot/efi/loader.c + boot/efi/jump.S)

`tools/build-efi.sh` builds `boot/efi/loader.c` with `boot/efi/jump.S` into a PE32+ EFI
application (`clang --target=x86_64-unknown-windows -fuse-ld=lld`, `/subsystem:efi_application`,
`/entry:efi_main`), `tools/make-efi-esp.py` lays down a FAT32 ESP holding it as
`\EFI\BOOT\BOOTX64.EFI` together with `\EFI\BOOT\KERNEL.ELF`, and
`scripts/boot-efi-loader-test.sh` boots that image under OVMF. This is a real loader now:

- it reads `\EFI\BOOT\KERNEL.ELF` through `EFI_LOADED_IMAGE_PROTOCOL` → `device_handle` →
  `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL` → `open_volume`/`open`/`read` into a static 2 MiB buffer and
  prints `bloodOS EFI loader loaded the kernel ELF`;
- `elf_parse` collects the ELF64 `PT_LOAD` segments; `elf_copy` copies only `p_filesz` bytes to
  each segment's linked physical address (0x100000 upward). The 28 MB `.bss` segment at
  0x155000 is left alone because `allocate_pages(AllocateAddress)` for it fails under OVMF (the
  UEFI memory hole below 8 MiB cannot hold it) — the kernel's own stub zeroes `__bss_start`.
- a zeroed 32-entry `multiboot_info` is passed with magic `0x2BADB002`; with the framebuffer
  flag clear the kernel programs Bochs VBE itself, and it reports `no MADT: single CPU only`
  because the block carries no RSDP or memory map yet;
- `efi_jump_to_kernel` (`jump.S`) does the mode switch: a far return from 64-bit long mode into
  the 32-bit code selector, then paging off, `EFER.LME` off, PAE off, `cr3` zeroed, `esp`
  set to 0x90000, `EAX` = magic, `EBX` = multiboot info and `jmp *entry`. All firmware calls
  (the ConOut banner, the file read, `exit_boot_services`) happen before that jump; a ConOut
  call after `exit_boot_services` faults (`#UD` at RIP 0xB0001).

The same three things that broke the earlier attempts still matter: the image needs a `.reloc`
directory (a `volatile` table of function pointers forces data directory 5), the ESP must be a
FAT32 volume with enough clusters (70 MB; a small volume makes OVMF print
`failed to load Boot0002 "UEFI QEMU HARDDISK": Not Found` and fall through to the next boot
option), and — because the loader is a Windows PE target — the arguments follow the MS x64 ABI
(`rcx`/`rdx`/`r8`). Reading them from the SysV slots (`rdi`/`rsi`/`rdx`) jumped into garbage,
which showed up as one stray byte on COM1 and no kernel output.

### TCP

A single-connection TCP client sits next to the UDP code: `net tcp <port>` opens a socket
(`bloodos_tcp_socket`), connects to `10.0.2.2:<port>` with SYN / SYN-ACK / ACK, sends one
segment with retransmission on timeout, receives in-order data (ACKing it) and closes with
FIN. The payload length comes from the IPv4 total length because Ethernet pads short frames.
`scripts/run-tcp-test.sh` starts a host echo server and forwards it with QEMU's user-net
`hostfwd`.

### TCP listener, ICMP and the ARP cache

`net listen <port>` puts the TCP code in a listening state: an incoming SYN is answered with
SYN-ACK, the peer address and port are latched and the final ACK completes the handshake, after
which the shell receives one line and echoes it. `net ping` sends an ICMP echo request to the
gateway and prints the reply with its round trip in ticks. An 8-entry ARP cache
(`net_arp_resolve`) is filled from ARP replies and used by every unicast path; `net cache`
prints it with a hit counter.

### USB hot-plug and hubs

PORTSC connect status is checked on every poll: a disconnect disables the slot, a
reconnect re-enumerates the port with fresh rings. A device whose device descriptor
reports class 0x09 is treated as a USB hub — its hub descriptor is read, downstream
ports are powered, their status is polled and a connected port is reset and addressed
with the hub route string. One hub level and one keyboard are supported.

### Framebuffer primitives

`fb_rect`, `fb_line` (Bresenham), `fb_text` (the 5×7 font scaled by 1..N) draw into a
1024×768×32 back buffer (`fb_back`, 3 MiB of .bss) and `fb_flip` copies it to the
framebuffer; the console keeps drawing straight to the framebuffer so text stays
immediate. The `fb` shell command draws a demo frame — window chrome from rectangles, a
diagonal line and two scaled labels — and flips it; `scripts/run-kbd-test.sh` types `fb`
through the PS/2 keyboard and asserts the screendump gains ink (>20k pixels). There is no
GPU acceleration, no alpha blending and no window system.

### e1000 network interface

`net_boot` finds the Intel 82540EM on PCI (class 0x020000), maps BAR0, resets the
controller, reads the MAC from the EEPROM, programs the receive and transmit descriptor
rings and the MAC filter registers, and reports `[net] e1000 52:54:00:12:34:56 online`.
`net_tx` posts one descriptor, sets TDT and waits for the device to consume it (DD bit or
TDH advance); `net_rx` drains the receive ring. The `net` shell command prints the MAC and
`net arp` sends an ARP request for 10.0.2.2, polls for the reply and prints
`net: ARP reply from 10.0.2.2`. There is no TCP/IP stack: framing stops at ARP.

### Kernel-fault probe recovery

`bloodos_exception_handler` now receives a pointer to the saved register frame (the
exception stub passes `rsp` in `r8`). `bloodos_probe_read(addr, out)` in `boot.S` sets
`probe_active`, performs the load inside `probe_start .. probe_fixup` and returns 1 on
success; if the load faults, the handler recognises the faulting RIP, clears the flag and
rewrites the frame's RIP (`frame[17]`) to `probe_fixup`, so the instruction returns 0
instead of panicking. The `probe ADDR` shell command prints the value or
`probe: kernel fault recovered at N`, and the shell keeps running. Only this probe window
is recoverable: any other kernel-mode fault still prints the panic frame and halts.

### Installing to a disk

`tools/install-disk.sh <image-or-device> [--size-mb N] [--boot auto|uefi|bios|none] [--yes] [files...]`
is the installer:

- writes an MBR with partition 1 = ESP (type 0xEF, 32 MiB) and partition 2 = BOFS (type
  0x99) filling the rest of the disk;
- writes the BOFS superblock and installs the kernel image plus any extra files into
  partition 2 (the same layout `fs ls` reports, now at the partition's LBA);
- creates a FAT32 ESP with `mkfs.vfat`, mounts it through a loop device, copies
  `/boot/kernel.elf` and `/boot/grub/grub.cfg`, and runs `grub-install` for
  `x86_64-efi` (`--removable --no-nvram`) and `i386-pc` so the disk boots on UEFI
  firmware and on legacy BIOS;
- prints the dd / Rufus steps for writing the image to a USB stick. `--boot none` skips the
  bootloader and needs no root, so it also runs on Windows under Git Bash.

### In-kernel installer

The kernel shell can do part of the job by itself:

- `install list` — enumerate block devices (disk 0 = ATA primary master, disk 1 = NVMe
  namespace 1 when one came up) with their sector counts.
- `install bofs <0|1>` — write an MBR whose partition 1 is type 0x99 at LBA 2048 and lay a
  BOFS superblock plus `install.txt` at LBA 2048/2049 on the chosen disk.

Installing GRUB from the kernel is out of reach for now (it needs a FAT writer and the GRUB
core/EFI image): the host tool below supplies both through `mkfs.vfat` and `grub-install`.
`scripts/run-inkernel-install-test.sh` boots with a blank disk, runs both commands and
checks the image for the 0x55AA MBR signature, the BOFS magic at LBA 2048 and the file
bytes.

`scripts/run-install-test.sh` builds an image with the installer and boots it: on CI (root,
grub tools) it boots the finished disk directly under OVMF and asserts the kernel banner;
without those tools it boots the kernel with the image attached and asserts the BOFS volume
is found in partition 2 at LBA 67584.

### Partitioned BOFS volumes and NVMe

`tools/make-bofs-disk.sh` builds a partitioned disk image: LBA 0 is an MBR whose first
partition is type 0x99 (BOFS) starting at LBA 2048, the BOFS superblock sits at that
partition's first sector and the kernel image plus any extra files follow. `fs_cmd`
probes LBA 0 for the MBR signature and mounts the first partition whose sector starts
with the BOFS magic (falling back to LBA 1 for a raw volume), so `fs ls` reports the
volume's LBA. `scripts/run-bofs-disk-test.sh` boots such an image and asserts the mount,
the listing and a read/write round trip.

When an NVMe controller came up, `bloodos_disk_read`/`bloodos_disk_write` route every
sector through the NVMe IO queue pair (NVM read 0x02 / NVM write 0x01) instead of ATA
PIO, so the same BOFS commands work on an NVMe namespace.
`scripts/run-nvme-test.sh` attaches the partitioned image as `-device nvme,drive=nvme0`
and asserts that `fs write` lands in the namespace image.

**Completion interrupts.** After the IO queues exist, `nvme_msix_prepare` walks the PCI
capability list for MSI-X (capability 0x11), maps the table through its BAR and points the
first entries at vector 0x83 on this CPU (`0xFEE00000 | apic_id << 12`, data 0x83). The
IDT gate for 0x83 is installed with the other gates and `nvme_msix_enable` sets the
enable bit once that gate exists; the ISR just counts (`bloodos_nvme_isr`), and the IO
completion queues are created with IEN set so the device actually raises the message. The
command wait loop still polls the completion queue, so a missed interrupt cannot hang a
read. The `nvme` shell command prints the interrupt count and the queue count.
- **Shell commands:** `help`, `status`, `ticks`, `ps`, `cpus`, `work N`, `disk`, `fs ls|read|mount`, `heap`, `spawn`, `kill N`,
  `ls`, `vfs mkdir|write|read|list`, `run N` (0 hello, 1 fault, 2 spin, 3 file,
  4 nocap, 5 peek, 6 read0, 7 fork, 8 exec, 9 syscall/sysret, 10 waitfork, 11 fdops,
  12 loader/ELF, 13 cow), `churn N`, `echo`, `panic`, `halt`.

## Booting on real hardware (UEFI / USB)

`tools/build-iso.sh` produces a hybrid GRUB ISO: the legacy BIOS path uses GRUB's
multiboot loader, and when `grub-efi-amd64-bin` is installed `grub-mkrescue` also adds
an El Torito EFI boot image, so the same ISO boots on UEFI x86-64 firmware.
`scripts/boot-uefi-qemu.sh` boots it under OVMF in QEMU (CI runs it and checks the
kernel banner); `scripts/make-disk.sh` copies the ISO into a raw image for
`dd if=build/kernel/bloodos-disk.img of=/dev/sdX bs=4M conv=fsync` or Rufus (DD mode).

## Why there is assembly and C at all

Blood 0.0.30 compiles for host targets (Linux, macOS, Windows, wasm32) and has no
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

Requirements: Blood 0.0.30, clang/lld (LLVM), QEMU (`qemu-system-x86_64`), and for
the ISO: `grub-mkrescue`.

```bash
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

`scripts/run-qemu.sh` types a scripted session one character at a time (the UART FIFO
is 16 bytes): `help`, `status`, `ticks` ×2, `run 0`, `run 3`, `run 4`,
`run 5`, `run 1`, `run 6`, `run 7` (fork), `run 8` (exec), `run 9`
(syscall/sysret), `run 10` (waitpid), `run 11` (FD ops), `run 12` (ELF loader),
`vfs write motd hello vfs`, `run 3` (VFS-backed FD), `churn 30` (page-table
reclamation), `run 2` ×2, `ps`, `kill 1`, `ps`, `spawn` ×2, `ps`,
`vfs mkdir`, `vfs write`, `vfs read`, `vfs list`, `ls`, `ps`, `kill 1`,
`ps`, `ticks`, `panic`. It asserts the ring-3 `hello`, fork parent+child
branches, exec replacing the image, `hello via syscall/sysret`, the `waitpid` reap
(`wait: reaped child exit status 3`), the FD surface (`read: hello fd`,
`dir: userfile`, `fd: create, write, read, readdir and unlink ok`), the ELF loader
(`init.elf: argv[1]=from-exec`, `init.elf: env=BLOODOS=1`, `init.elf: done`), the
VFS-backed `file says: hello vfs`, `churn: ok 30`, `open denied`, two `USERFAULT`
kills (a `#PF` at `cr2=0x100000` and a `#UD`), two ring-3 spin processes with ticks,
workers, `kill`, the VFS round-trip, and the `#UD` panic; it requires QEMU exit code
35 (the panic path).

## What is NOT real yet (honest BLOCKED list)

- **Loader gaps**: static ET_EXEC ELF64 only (no dynamic linking, no `PT_INTERP`,
  no relocations/ASLR, no writable data beyond the 2 MiB region); argv/env are capped
  at 4 entries × 32 bytes; `exec` from hosted files only (the Blood shell's own VFS
  text files hold ≤24 bytes and are not ELF); `fork` copies the whole 2 MiB region
  (no copy-on-write).
- **VFS bridge limits**: user FDs see files the Blood shell published
  (`bloodos_vfs_publish`, 12 files × 8 KiB) plus the built-in `motd`/`info`;
  user writes/creates/unlinks change the boundary's hosted table only — the Blood
  shell's own VFS view is not updated back, and there is no user-visible directory
  hierarchy (flat names only).
- **Quotas**: fixed slot, region and FD caps with capability masks; no byte-level
  accounting, and page-table recycling is fixed-size (64 pages, 3 per process).
- **`syscall`/`sysret` caveats**: no per-CPU GS base or KPTI; the entry stub uses
  global scratch variables, which is safe on one CPU only.
- **Exception recovery**: user faults kill the process slot and switch to another
  thread; kernel faults still panic and halt. No signal delivery or demand paging.
- **`syscall` surface gaps**: no `wait`, no pipes, no file writes, no `stat`.
- **Persistent storage**: the VFS is volatile memory; no NVMe/ATA driver, no
  filesystem on disk.
- **SMP / AP bring-up**: single CPU only. The per-CPU GS state and spinlocks are in
  place, but there is no MADT/IPI/AP trampoline work, no AP scheduling and no TLB
  shootdowns.
- **Preemption fidelity**: all kernel threads share one TLS block and one address
  space; `kill` marks a thread exited but does not reclaim its stack or run cleanup.
- **Runtime allocator**: the Blood heap does not work inside the kernel; all kernel
  data structures are fixed-size arrays.
