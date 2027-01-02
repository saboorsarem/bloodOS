# Changelog

All notable changes to bloodOS are recorded here. The project follows a phased plan
described in [docs/ROADMAP.md](docs/ROADMAP.md); versions below v1.0.0 are
**experimental** and carry no stability promise.

## [Unreleased] — Phase 1 and kernel bring-up

This section tracks the pure-Blood userspace core, kernel-adjacent prototypes and the
bootable x86-64 kernel image developed on `main`. Nothing here is tagged or released
yet; version 0.1.0 remains the Phase 0 baseline.

### Changed

- e1000 transmit path: every descriptor now owns its own 2 KiB buffer (the
  single shared buffer could be overwritten by the next send while the previous
  frame was still in flight) and the TXDW interrupt is unmasked and counted in
  the ISR alongside the receive interrupts. `net_tx` still waits for the
  descriptor's DD bit before returning, so completion is polled per frame.
- The in-tree UEFI loader (`boot/efi/loader.c` + `boot/efi/jump.S`) now boots
  the Blood kernel: it reads `\EFI\BOOT\KERNEL.ELF` from the ESP through
  `EFI_LOADED_IMAGE_PROTOCOL` → `EFI_SIMPLE_FILE_SYSTEM_PROTOCOL`, copies the
  ELF64 `PT_LOAD` segments to their linked physical addresses (leaving the 28 MB
  `.bss` to the kernel stub, since `allocate_pages(AllocateAddress)` for it fails
  under OVMF), hands the kernel a zeroed multiboot block with magic `0x2BADB002`,
  exits boot services and — in `jump.S` — switches back to 32-bit protected mode
  with paging off before jumping to `e_entry`. Parameter passing follows the MS
  x64 ABI (`rcx`/`rdx`/`r8`), as the loader is a Windows PE target.
  `scripts/boot-efi-loader-test.sh` now requires the loader banner and the
  kernel's own `Hello from bloodOS!` under OVMF. The hand-off block carries no
  memory map or RSDP yet, so that path boots a single CPU.
- The in-kernel FAT32 ESP writer now emits long-file-name entries: a
  `fat_checksum` over the 8.3 short name and `fat_lfn_entry` for the 13-character
  UTF-16 chunks, used for a `bloodOS notes.txt` file in the root directory
  (two LFN entries in front of its `BLOODN~1.TXT` short entry). It also writes a
  third directory level, `/EFI/BOOT/EXTRA/notes.txt`. `scripts/run-esp-install-test.sh`
  reassembles the LFN entries, verifies the checksum and reads both new files
  back from the image.
- The e1000 receive path is interrupt-driven: the controller's PCI interrupt line is
  read from config space, an IDT gate is installed for its vector after the IDT is
  built, the PIC mask is cleared and RXT0/LSC are unmasked; `bloodos_eth_isr`
  acknowledges the device, drains the RX ring into a 12-frame software queue and EOIs
  the PIC, and `net_rx` pops from that queue with a polled drain kept as a safety net.
  Disabling the polled drain still passes the ARP/DHCP/UDP and TCP tests, which is
  what proves the ISR delivers the frames. TX completion is still polled.
- Hardened the slot recycle path for the intermittent `run 2` fault: a user
  slot's initial kernel frame is now built `KSTACK_TOP_RESERVE` (512) bytes
  below the stack top, so the frame a ring-3 timer interrupt pushes there can
  never land on a slot that is being recycled; a kernel thread's TSS `rsp0`
  points at the boot stack instead of a recycled slot's stack; and a spawn
  waits briefly for a CPU that is still switching away from the slot it wants.
- TCP moved from a single global connection to a four-slot socket table with a
  backlog: several sockets can be open at once, an incoming SYN on a listener
  creates a child socket in SYN-RCVD state that `accept` hands out, segments
  arriving ahead of the expected sequence wait in a small per-socket reorder
  buffer, and an ICMP unreachable quoting one of our segments marks the matching
  socket failed instead of waiting for a timeout. New shell commands `net multi
  <port>` (three sockets at once) and `net backlog <port>` (two queued host
  connections), covered by `scripts/run-tcp-multi-test.sh` and
  `scripts/run-tcp-backlog-test.sh`; the existing TCP client and listener tests
  still pass unchanged.
- Hunted the intermittent `run 2` crash that turned Kernel CI red. Reproduced locally
  (`PANIC: unhandled CPU exception`, vector 6, after `spawned user pid 50`), and the
  panic dump now records the faulting CPU, the current slot, CS, RSP, the words above
  the exception frame and the last eight scheduler switches. The evidence so far: the
  fault is on CPU 0 with the freshly recycled slot 1 loaded, the kernel-mode `rip`
  lands inside the `threads` array, and the return slot on that stack was overwritten
  with a thread pointer. `bloodos_spawn_user` no longer recycles a slot another CPU is
  still executing (`slot_running_anywhere`), and the per-CPU AP run queue is 32 deep
  instead of 4 so `work 8` always queues all eight jobs rather than a racy four.
- `scripts/run-qemu.sh` now paces its typing like the other QEMU tests: it waits for
  the boot prompt, waits for `bloodOS> ` to reappear (by counting prompt occurrences in
  the serial log) and lets output settle before the next command, so a command is no
  longer swallowed or merged into the previous command's output (`churn 30` landing on
  the `run 3` line, whose `work: queued 8 job(s) on APs` line then never appeared).
- Upgraded the pinned Blood toolchain to `0.0.30` (`package.blood`, `kernel/package.blood`); README, localized READMEs, docs, CI workflows, `src/version.blood` and the cover now reference `0.0.30`. Blood 0.0.30 is a point release with no `std`/`pkg` signature changes.

### Documentation

- Rewrote `README.md` for visitors: a "Why bloodOS?" comparison of the two
  artifacts, an architecture diagram (`docs/assets/architecture.svg`), a scannable
  kernel capability table with proof commands, subsystem shell commands, updated
  repository layout, CI test matrix, documentation index, and corrected
  limitations (NVMe/BOFS storage, AP user slots, networking, USB and framebuffer).

- Added a QEMU kernel-shell screenshot (`docs/screenshots/kernel-shell.png`) to the
  Kernel shell section of `README.md` and all 23 localized READMEs.
- Added a refined logo suite under `assets/`: a sculpted droplet/power-symbol mark
  (`logo-mark.svg`), transparent light/dark lockups (`logo-light.svg`,
  `logo-dark.svg`, `logo.svg`), PNG exports, and a 1280×640 repository cover
  (`cover.svg`, `cover.png`).
- Rewrote `README.md` around the current state: overview, userspace and kernel
  capabilities, quick start, kernel shell and `run N` demos, CLI reference,
  repository layout, testing/CI, roadmap and limitations. The README header uses
  the theme-aware logo and the cover banner.
- Refreshed the brand assets with the new bloodOS icon (rounded obsidian tile,
  crimson droplet, white power symbol): updated `assets/logo.svg`,
  `assets/logo-dark.svg`, `assets/logo-light.svg`, their PNG exports and the
  1280×640 `assets/cover.svg` / `cover.png`, and imported the icon pack
  (SVG, PNG sizes, maskable, mono, favicon, preview) under `assets/icon/`.
- Added a language selector to `README.md` and 23 localized READMEs under
  `docs/readmes/` (Español, Português, Deutsch, Français, 简体中文, 繁體中文, 한국어,
  日本語, العربية, Русский, Italiano, Nederlands, Polski, Čeština, Bahasa Indonesia,
  Bahasa Melayu, ไทย, हिन्दी, עברית, Tiếng Việt, Türkçe, Magyar, دری), plus X
  follow badges (`assets/badges/x-follow.svg`, `assets/badges/x-follow-us.svg`).

### Added

- **TCP listener:** `bloodos_tcp_listen` / `bloodos_tcp_accept` and the `net listen <port>` shell
  command. An incoming SYN is answered with SYN-ACK, the peer is latched and the connection is
  accepted; the shell then receives a line and echoes it. `scripts/run-tcp-listen-test.sh` has the
  host connect through QEMU's user-net `hostfwd` and checks the echo.
- **ICMP echo and an ARP cache:** `net ping` sends an ICMP echo request and reports the reply,
  and a fixed 8-entry ARP cache (`net cache`) backs every unicast path so the gateway is resolved
  once. `scripts/run-net-test.sh` asserts both.

- **TCP client and socket-shaped API:** `bloodos_tcp_socket` / `_connect` / `_send` / `_recv` /
  `_close` do the three-way handshake, one-segment send with retransmission, in-order receive
  with ACKs and a FIN close. The `net tcp <port>` shell command connects to `10.0.2.2:<port>`,
  sends a line and prints the reply; `scripts/run-tcp-test.sh` runs a host echo server through
  QEMU's user-net `hostfwd` and asserts the echoed line.

- **In-kernel FAT32 ESP writer:** `install esp <0|1>` formats partition 1 (type 0xEF at
  LBA 2048) as FAT32 — BPB, FSInfo, two FATs, cluster allocation and a directory tree —
  and writes `/EFI/BOOT/grub.cfg`, `/boot/grub/grub.cfg` and `/install.txt` through
  `Console.disk_write`. `scripts/run-esp-install-test.sh` parses the image from the host
  side and checks the BPB, the FAT chain and the file contents.

- **IPv4, UDP and a DHCP client over the e1000:** `net dhcp` runs DISCOVER → OFFER →
  REQUEST → ACK and prints the lease (ip/mask/gw/dns); `net udp` sends a DNS query over
  UDP to the DHCP resolver and reports the reply. `scripts/run-net-test.sh` boots QEMU's
  user-mode network and asserts ARP, the DHCP lease and the UDP round trip.

- **USB hot-plug and hub support (xHCI):** PORTSC connect polling drops a removed keyboard
  and re-enumerates a re-plugged one without a reboot (`scripts/run-usb-hotplug-test.sh`),
  and a USB hub is enumerated, its ports powered, its downstream port status polled and the
  keyboard behind it addressed through the hub route string
  (`scripts/run-usb-hub-test.sh`).

- **NVMe active-namespace list:** Identify (CNS=2) at boot enumerates the active namespace
  IDs, prints `[nvme] active namespaces: ...` and uses the first one for all I/O instead
  of a hardcoded namespace 1.

- **Framebuffer graphics primitives:** 1024×768×32 back buffer, `fb_rect`/`fb_line`/
  scaled `fb_text` and `fb_flip`; new `fb` shell command draws a demo frame and
  `scripts/run-kbd-test.sh` asserts the screendump gains ink.

- **e1000 network driver (polled):** PCI scan, BAR0 MMIO, reset, EEPROM MAC, RX/TX
  descriptor rings, MAC filter; `net` and `net arp` shell commands. `scripts/run-qemu.sh`
  asserts the controller line and an ARP reply from QEMU's user-mode gateway 10.0.2.2.
  No TCP/IP stack yet.

- **Kernel-fault probe recovery:** the exception stub passes the register frame to the
  handler; `bloodos_probe_read` (boot.S) marks a probe window whose fault is turned into a
  return to the fixup label (frame RIP rewrite) instead of a panic. New `probe ADDR` shell
  command and assertions in `scripts/run-qemu.sh`.

- **In-kernel installer:** `install list` enumerates the block devices (ATA primary master,
  NVMe namespace 1) and `install bofs <0|1>` writes an MBR plus a BOFS volume at LBA 2048
  with a file; `scripts/run-inkernel-install-test.sh` asserts the MBR signature, the BOFS
  magic and the file bytes in the image. In-kernel GRUB installation is documented BLOCKED.
  New boundary calls `bloodos_disk_capacity`/`bloodos_disk_select`.

- **NVMe MSI-X completion interrupts + namespace identify:** PCI capability walk for
  MSI-X, table entry programmed for vector 0x83 on the local CPU, IDT gate and enable once
  the gate exists, IO completion queues created with IEN, ISR counting completions, and
  Identify Namespace 1 at boot. New `nvme` shell command reports the interrupt and queue
  counts; `scripts/run-nvme-test.sh` asserts an interrupt was counted.

- **USB HID keyboard over xHCI:** PCI scan for class 0x0C0330, controller halt/reset,
  command ring + event ring + device context array, Enable Slot, Address Device,
  Evaluate Context, control transfers for the device/configuration descriptors,
  SET_CONFIGURATION/SET_IDLE/SET_PROTOCOL, Configure Endpoint for the interrupt-IN
  endpoint and boot-protocol report decoding into the shell's key ring (polled).
  `scripts/run-usb-kbd-test.sh` covers it with `-device qemu-xhci -device usb-kbd`
  and CI runs it.

- **Installer (`tools/install-disk.sh`):** partitions a disk image or block device (MBR:
  ESP type 0xEF + BOFS type 0x99), creates the BOFS volume with the kernel image and extra
  files, makes a FAT32 ESP, copies `/boot/kernel.elf` and a GRUB config and runs
  `grub-install` for `x86_64-efi` and `i386-pc`, then prints the dd / Rufus steps;
  `--boot none` does the layout without root. `scripts/run-install-test.sh` boots the
  installed disk (UEFI under OVMF on CI) or checks the layout, and CI runs it.
- **NVMe: two IO queue pairs.** Sectors rotate across queue 1 and queue 2; completion is
  still polled.
- **USB HID keyboards documented as BLOCKED** (xHCI: command/event rings, slot and address
  device, descriptor parsing, interrupt-IN endpoint, HID report decoding) in docs/BOOT.md
  and GAP_ANALYSIS.md.

- **Partitioned BOFS disk tool and MBR-aware mount:** `tools/make-bofs-disk.sh`
  creates a raw image with an MBR whose first partition (type 0x99, BOFS) starts at
  LBA 2048 and holds the BOFS superblock plus the kernel image and extra files, then
  prints the dd / Rufus steps. `fs_cmd` now probes LBA 0 for the MBR signature and
  mounts the first partition whose sector starts with the BOFS magic, falling back to
  LBA 1 for raw volumes, and reports the volume's LBA.
  `scripts/run-bofs-disk-test.sh` boots a partitioned image and asserts mount, listing
  and a read/write round trip.
- **NVMe write path:** NVM write (opcode 0x01) next to the read, and
  `bloodos_disk_read`/`bloodos_disk_write` now route through the NVMe IO queue pair
  whenever a controller came up, so BOFS read and write work on an NVMe namespace.
  `scripts/run-nvme-test.sh` attaches a partitioned BOFS image as `-device nvme` and
  asserts that `fs write` lands in the namespace image.
- **PS/2 shift and extended keys:** the keyboard ISR tracks left/right shift with a
  shifted symbol map and decodes the 0xE0 prefix (keypad enter/slash/asterisk, cursor
  left as backspace, cursor right as space). `scripts/run-kbd-test.sh` types
  `echo SHIFT!` through QEMU `sendkey` and asserts the answer.
- **USB HID keyboards documented as BLOCKED** in docs/BOOT.md and GAP_ANALYSIS.md
  (an xHCI driver is the next step; QEMU can emulate `usb-kbd`).

- **NVMe driver (read path):** `boot/shim.c` gets PCI config-space access
  (`0xCF8/0xCFC`), scans for an NVMe controller, maps BAR0 through the 3–4 GiB
  identity window, brings the controller up with a 64-entry admin queue pair,
  creates one IO queue pair and reads LBA 1 into a static 4 KiB buffer, reported
  as `[nvme] controller online` / `[nvme] read lba 1: BOFS ok`.
  `scripts/run-nvme-test.sh` boots QEMU with `-device nvme,drive=nvme0` and
  asserts the read; a kernel built without an NVMe controller prints
  `[nvme] no controller`.

- **Linear framebuffer console and PS/2 keyboard:**
  - `boot/shim.c`: framebuffer taken from the multiboot info when present,
    otherwise Bochs VBE (1024×768×32) with the aperture read from PCI BAR0; the
    kernel reports `[fb] linear framebuffer <addr> <w>x<h> <pitch>` on COM1.
  - `boot/shim.c`: a built-in 5×7 bitmap font renders the console (wrapping and
    scrolling) so the banner and shell appear on screen; COM1 stays primary.
  - `boot/shim.c` + `boot/boot.S`: PS/2 keyboard driver (i8042 port 0x60, IRQ1
    on IDT vector 0x21) that decodes scancode set 1 and feeds the shell's ring.
  - `boot/boot.S`: `pml4_table` and `pdpt_table` are now separate pages and a
    `pdpt[3]` window maps the 3–4 GiB MMIO range (framebuffer) in kernel and
    user address spaces.
  - `scripts/run-kbd-test.sh`: QEMU monitor `sendkey` types `help` (no serial
    input) and asserts the shell answered, then a `screendump` asserts the
    framebuffer console has ink. `scripts/run-qemu.sh` asserts the `[fb]` line.

- **Bootable multiprocessing kernel image (Phases 2–3, in progress):**
  - `boot/boot.S` + `boot/shim.c` + `boot/linker.ld`: multiboot entry, x86-64
    long-mode trampoline, COM1 serial, QEMU exit, IDT (vectors 0-31 exception stubs +
    vector 32 PIT timer), PIC/PIT 100 Hz, panic printer, kernel thread table,
    preemptive round-robin context switch, minimal runtime boundary.
  - Real CPU exceptions panic: vector, name, error code, RIP (and CR2 for `#PF`) on
    COM1, then halt through the QEMU debug-exit device.
  - `kernel/` Blood package: `@export("bloodos_entry")` prints
    `Hello from bloodOS!` and runs a serial shell (`help`, `status`, `ticks`,
    `ps`, `spawn`, `kill N`, `ls`, `vfs mkdir|write|read|list`, `echo`,
    `panic`, `halt`).
  - Kernel-resident thread table and in-memory VFS (fixed-size arrays, no heap);
    `ps` reports live thread state, tick and work counters.
  - `tools/build-kernel.sh`, `tools/build-iso.sh`, `scripts/run-qemu.sh`.
  - CI workflow `.github/workflows/kernel.yml` builds and boots the ISO in QEMU and
    drives a scripted session (ticks, two spawned workers making progress, VFS
    round-trip, `kill`, `panic`), requiring exit code 35.
  - **First ring-3 user mode + syscall path:** runtime GDT with user code/data
    segments and a TSS (`rsp0` stack switch), `iretq` into CPL3, DPL3 `int 0x80`
    gate with a `write`/`exit` dispatcher that rejects non-CPL3 callers; `user`
    runs a tiny ring-3 program that prints `hello from ring 3` and exits.
  - **User fault recovery:** a ring-3 exception prints `USERFAULT: ring-3 process
    killed` with vector/error/RIP and returns to the shell (status 139) instead of
    panicking; `fault` runs a user program whose `ud2` takes that path. Kernel
    faults still panic.
  - **Isolated, preemptible ring-3 processes:** per-process page tables (PML4/PDPT/user
    PD from a static pool; kernel identity map supervisor-only, one 2 MiB user region
    at VA 0x40000000 per slot), CR3 and TSS `rsp0` switched on every context switch,
    ring 3 running with `IF=1` as a scheduler slot (PIT-preempted).
  - **Syscalls via `int 0x80`:** `write`, `exit`, `ticks`, `read`, `open`,
    `close` with per-process file descriptors and pointer validation; return values
    written into the saved `rax`; non-CPL3 callers rejected.
  - **Capability/quota model (basic):** per-slot capability mask (console=1, vfs=2,
    ticks=4) enforced per syscall; fixed slot/region/FD quotas.
  - **New demos and tests:** `run N` shell command (hello, fault, spin, file, nocap,
    peek, read0); the QEMU test covers kernel-memory `#PF` isolation (`cr2=0x100000`),
    two preempted ring-3 spin processes accumulating ticks, capability denial, file
    open/read/close, and user-fault kill recovery.
  - **fork / exec / loader:** `fork` clones the caller's 2 MiB region, page tables,
    kernel stack, FDs and capabilities into a free slot (child resumes with `rax=0`);
    `exec` replaces the image with a built-in program blob; `run 7`/`run 8` test both.
  - **VFS-backed user FDs:** the Blood shell publishes `vfs write` files through
    `bloodos_vfs_publish`; user `open()` sees the published VFS file before the
    built-in `motd`/`info` table.
  - **Page-table reclamation:** `pt_owner` tracks page ownership and `pt_free_slot`
    returns a slot's three pages on exit/fault/kill; `churn 30` proves 30 spawn/exit
    cycles fit a 64-page pool.
  - **`syscall`/`sysret`:** EFER.SCE/STAR/LSTAR/SFMASK setup, reordered GDT
    (CS=0x23, SS=0x1B), entry stub switching to the process kernel stack; `run 9`
    prints `hello via syscall/sysret`. `int 0x80` still works.
  - **ELF64 loader for exec:** `user/init.S` is built at build time into a static
    ELF at `0x40000000` and embedded as the hosted VFS file `init.elf`; `exec` maps
    PT_LOAD segments into the process region and passes `argc/argv/envp` at entry.
    `run 12` execs it with arguments and env.
  - **waitpid + fork semantics:** syscall 10 `wait(pid, &status)` yields until a child
    exits and returns its status; `fork` records the parent.
  - **FD surface:** `open` with O_CREAT, `write` to files, `readdir`, `unlink` on a
    hosted VFS table increased to 12 files × 8 KiB; `run 11` exercises them.
  - **Per-CPU GS state:** `cpu_local` via `IA32_GS_BASE` and `swapgs` on every
    user↔kernel transition; the `sysretq` path no longer shifts the user RSP.
  - **Copy-on-write fork:** 4 KiB page tables over a refcounted 16 MiB page pool;
    `fork` shares pages with a `PTE_COW` bit and the `#PF` handler copies on write
    (exception handler can resume via `iretq`); `run 13` shows the parent keeping
    `A` while the child writes `C`.
  - **Bidirectional VFS/FD sync:** `bloodos_vfs_host_read`/`bloodos_vfs_host_dir`
    let the Blood shell's `vfs read`/`vfs list` see files user programs create and
    write (`vfs read fromuser`).
  - **In-kernel Blood heap:** a bump allocator over a 512-byte static arena
    (`heap` shell command) with alloc/store/load self-test and an oversized-request
    rejection; kernel tables still use fixed pools.
  - **UEFI boot path:** `tools/build-iso.sh` now reports whether the GRUB ISO is
    hybrid (BIOS + El Torito EFI image with `grub-efi-amd64-bin`), the CI installs
    `grub-efi-amd64-bin` + `ovmf` and runs `scripts/boot-uefi-qemu.sh` under OVMF as
    a second boot smoke test, and `scripts/make-disk.sh` turns the ISO into a raw
    disk/USB image with dd/Rufus instructions.
  - **SMP load balancing:** `bloodos_smp_spawn` picks the least-loaded online AP
    (round robin on ties) and the new `balance` shell command moves ready user slots
    from an AP with two or more queued slots to an idle AP, reporting per-CPU ready
    counts.
  - **AP user scheduling:** `runap N` hands a user process slot to an AP: the BSP
    claims the slot (`thread.owner`), the AP's loop switches into it with the AP's own
    TSS `rsp0` and the process CR3, the program runs in ring 3 and syscalls/exit on that
    CPU, and the AP returns to its idle context. Root cause of the earlier ring-3 #GP:
    the AP's `lgdt` pointer at 0x8B40 overlapped the 168-byte kernel GDT copy and
    corrupted the per-CPU TSS descriptors; the pointer now lives at 0x8AE0.
  - **Per-CPU current thread:** `current_thread` is no longer a global — it resolves to
    `cpus[cpu].current` through `gs:16`, and the GS base is installed before the first
    timer IRQ so the timer/syscall/exception paths are per-CPU. `sched_pick` uses the
    local CPU's `rsp0`/kstack.
  - **Per-CPU TSS:** one TSS descriptor per CPU (`0x28 + 16*cpu`) with its own
    `rsp0`; the AP loads its own TSS with `ltr`. Prerequisite for running user
    threads on the APs (still BSP-only).
  - **BOFS write:** `fs write <name> <text>` rewrites an existing BOFS file in place
    through a polled ATA WRITE SECTORS path (plus cache flush) and updates the size in
    the superblock; the QEMU test asserts the new content both from `fs read` and in
    the disk image after shutdown.
  - **BOFS read-only filesystem on ATA PIO:** `fs ls|read <name>|mount` parses a
    superblock + directory table from LBA 1, reads files from their sectors and mounts
    them into the hosted VFS; the QEMU disk image carries two files and the test asserts
    the listing, the read and the mounted copy.
  - **Per-CPU run queue:** each CPU has its own run queue/current slot; `work N`
    enqueues jobs on the APs, which execute them in `ap_main` and count them in
    `cpus` (`work N`).
  - **Polled ATA PIO read path:** `disk [lba]` reads a sector from the primary IDE
    channel (IRQ14 handled) and publishes it as `disk0` in the hosted VFS; the QEMU
    test attaches a raw disk image and asserts the file content.
  - **VFS quota + directories:** `vfs quota <bytes>` caps total stored bytes
    (writes over the cap fail with `vfs: quota exceeded`), paths must resolve their
    parent directory, and `vfs list` reports `used/cap` bytes.
  - **Per-CPU LAPIC timer:** each AP programs its own periodic LAPIC timer (vector
    0x82); `cpus` now shows independent per-CPU ticks.
  - **SMP:** ACPI MADT parse (RSDP -> XSDT/RSDT -> LAPIC/x2APIC entries), x2APIC
    enable plus INIT-SIPI-SIPI AP start via `boot/ap_trampoline.S` (real -> 32-bit ->
    64-bit, temporary and kernel GDT hand-off), per-CPU `cpu_local`/`cpu_online`/
    `cpu_ticks`/`cpu_idle`/`cpu_ipis` state, and TLB shootdown IPIs (vector 0x81,
    CR3 reload, x2APIC EOI) on COW resolution and process teardown. The shell gained
    `cpus`; the QEMU test boots with `-smp 2` and asserts both CPUs online and AP IPI
    delivery. The run queue is still BSP-only; APs idle.
  - **Locking:** `spin_lock_irqsave` guards the page pool, page-table pool and hosted
    VFS table (SMP shape only; AP bring-up remains blocked).
  - `docs/BOOT.md` documents the boot path, the boundary and the blocked list.

- **Userspace core modules** with VM tests:
  - `bloodos.vfs` — in-memory VFS abstraction: `Vfs`, `Entry`, `NodeKind`, `mkdir`,
    `write`, `read`, `remove`, `children`, `exists`, `is_dir`, `count`, `file_count`,
    `dir_count`, `total_bytes`, `snapshot`, with normalized paths and parent creation.
  - `bloodos.proctable` — process table: `spawn`, `get`, `set_state`, `exit`, `reap`,
    `alive`, `children`, `all`, `state_name`.
  - `bloodos.sysinfo` — host/config facts: `snapshot`, `os_name`, `cwd`, `home`,
    `shell`, `tmpdir`, `entry_count` (PATH-style segment counting).
  - `bloodos.shell` — script line splitting, pipeline splitting, quote-aware
    tokenization, and `grep_lines` for piped input.
- **Kernel-adjacent prototypes** (userspace simulations, each with VM tests):
  - `bloodos.allocs` — first-fit allocator with split, free, coalescing and
    consistency checking.
  - `bloodos.ringbuf` — fixed-capacity byte ring buffer with push/pop/peek/overwrite.
  - `bloodos.schedsim` — round-robin scheduler simulation with quanta and completion
    ticks.
  - `bloodos.syscallsim` — syscall dispatch table simulation with Linux x86-64
    numbers (`read`, `write`, `close`, `getpid`, `exit`, `clock_gettime`, `openat`)
    and errno-shaped responses.
- **CLI commands:** `sysinfo`, `vfs demo`, `proc demo`, `alloc-sim`, `sched-sim`,
  `syscall-sim`, `ring-sim`, `shell [script]`, `grep`, `count`, plus global
  `-c/--command '<script>'` for scripted pipelines.
- **Shell/pipeline mode:** `env | grep PATH | count` runs through the shared command
  dispatche; filters (`grep`, `count`) consume the previous stage's output.
- **Integration coverage:** the Linux workflow now exercises every new command and
  the pipeline path in `tests/integration.sh`.
- **Docs:** updated README, ARCHITECTURE, ROADMAP, SYSCALLS, GAP_ANALYSIS and this
  changelog for the Phase 1 layer.

### Changed

- Stage label in `bloodos` output is now `phase-1-dev` (version remains `0.1.0`,
  unreleased). The kernel line still states `none`.

### Still blocked

- Real kernel/boot work (Phase 1 kernel prototypes and Phase 2 drivers): no
  freestanding target, no inline assembly, no unsafe/volatile raw memory, no raw
  syscall ABI, no FFI. See `GAP_ANALYSIS.md`.

## [0.1.0] — 2026-12-31 — Phase 0 (experimental)

First milestone: the pure-Blood userspace layer that every later OS phase will reuse.
**Not a kernel, not bootable** — see [GAP_ANALYSIS.md](GAP_ANALYSIS.md) for what the
Blood 0.0.26 toolchain still lacks.

### Added

- **`bloodos` CLI** (pure Blood 0.0.26) with commands:
  `version`, `info`, `env`, `path join|dirname|basename|ext|stem|normalize`,
  `stat`, `ls`, `cat`, `wc`, `help`.
- **Global options:** `-h/--help`, `-V/--version`, `-o/--output <file>`.
- **Library modules** (each with VM tests):
  - `bloodos.paths` — lexical path handling, normalization, segment splitting.
  - `bloodos.args` — option specs, parsing, usage rendering.
  - `bloodos.envx` — environment lookup, fallback, sorted listing.
  - `bloodos.fileops` — exists/read/write/size and line/word/byte counts, size formatting.
  - `bloodos.procinfo` — process snapshot: cwd, argv count, env count, wall clock.
  - `bloodos.version` — version, stage, toolchain and licence constants.
- **Honest self-reporting:** `bloodos info` prints `kernel none` and the stage summary.
- **Linux CI** (`.github/workflows/linux.yml`): `blood check`, `blood lint src/`,
  `blood test --engine vm --all-reaching`, native build, and the shell integration
  suite on ubuntu-latest with Blood 0.0.26.
- **Documentation:** README, [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md),
  [docs/ROADMAP.md](docs/ROADMAP.md), [docs/SYSCALLS.md](docs/SYSCALLS.md),
  [docs/BUGS.md](docs/BUGS.md), [GAP_ANALYSIS.md](GAP_ANALYSIS.md).
- **Launch kit** under `docs/launch/`, kept private until the public flip.
- MIT licence, `package.blood` pinned to toolchain 0.0.26, zero dependencies.

### Notes

- 13 VM tests pass; `blood check` and `blood lint` are clean.
- Native linking needs a host C toolchain for the final link step (clang/lld on Linux).
- The repository is **private** until the owner announces the public flip.
