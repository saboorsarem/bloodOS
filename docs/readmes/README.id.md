<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — proyek sistem operasi x86-64 bertahap dalam Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Lisensi: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  **Proyek sistem operasi bertahap yang ditulis dalam Blood.**<br>
  CLI dan lapisan pustaka ruang pengguna dalam Blood murni, plus image kernel x86-64 yang dapat di-boot dengan proses ring 3, fork COW, loader ELF64 statis, VFS in-memory, dan bring-up SMP.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="Sampul bloodOS — kernel x86-64 yang dapat di-boot, ring 3, fork COW, ELF64 statis, bring-up SMP" width="100%">
</p>

## Bahasa

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <strong>Bahasa Indonesia</strong> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Ikuti saya di X"></a>
</p>

> **Status proyek: eksperimental (`0.1.0`, belum ada rilis bertag).** `main` membawa bring-up kernel yang aktif dan inti ruang pengguna Fase 1. Kernel dapat di-boot di QEMU dan lulus uji boot berskrip di CI, tetapi **belum menjadi sistem operasi yang dapat dipakai**: penjadwal menjalankan satu antrean di BSP, penyimpanan bersifat volatil, loader ELF hanya menangani image `ET_EXEC` statis, dan kesalahan kernel berujung panic. Lihat [Batasan](#batasan) dan [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Daftar isi

- [Ikhtisar](#ikhtisar)
- [Kemampuan saat ini](#kemampuan-saat-ini)
- [Mulai cepat](#mulai-cepat)
- [Shell kernel](#shell-kernel)
- [Referensi CLI](#referensi-cli)
- [Struktur repositori](#struktur-repositori)
- [Pengujian dan CI](#pengujian-dan-ci)
- [Peta jalan](#peta-jalan)
- [Batasan](#batasan)
- [Berkontribusi](#berkontribusi)
- [Lisensi](#lisensi)

## Ikhtisar

bloodOS adalah upaya membangun sistem operasi dalam [Blood](https://github.com/anomalyco/blood) 0.0.30 sambil secara eksplisit menyatakan apa yang bisa dan tidak bisa diekspresikan toolchain. Repositori diorganisir dalam fase, masing-masing dengan kriteria keluar yang dapat diperiksa:

1. **Dasar ruang pengguna (`src/`)** — CLI `bloodos` yang berfungsi, modul pustaka, dan 48 uji VM. Kode ini adalah Blood murni, tanpa dependensi eksternal dan tanpa FFI.
2. **Inti ruang pengguna dan prototipe (`src/`)** — VFS in-memory, tabel proses, lapisan fakta host, mesin shell/pipeline, plus prototipe struktur data berbentuk kernel yang dapat diuji (alokator first-fit, ring buffer, penjadwal round-robin, tabel dispatch panggilan sistem).
3. **Bring-up kernel yang dapat di-boot (`boot/`, `kernel/`, `user/`)** — image kernel x86-64 nyata yang di-boot di QEMU melalui ISO multiboot GRUB. Kebijakan kernel — shell serial, dispatch perintah, VFS in-memory, dan keputusan thread — ditulis dalam Blood. Batas perangkat keras (stub boot, tabel deskriptor, stub exception/timer, context switch, dan shim runtime) sengaja dijaga minimal dalam assembly/C karena Blood 0.0.30 tidak memiliki target freestanding, assembly inline, maupun akses memori mentah volatil.

Proyek memisahkan dua hal: **CLI `bloodos` ruang pengguna** adalah proses host biasa dan melaporkan `kernel none`; **image kernel** adalah artefak terpisah yang dibangun dari `kernel/` dan `boot/`.

## Kemampuan saat ini

### Ruang pengguna (CLI `bloodos`)

- **Blood murni, tanpa dependensi** — `blood pkg lock` melaporkan nol dependensi terverifikasi; tidak ada C, Rust, TypeScript, Node, atau FFI di `src/`.
- **14 modul pustaka** mencakup path, parsing argumen, akses lingkungan, operasi file, info proses, metadata versi, VFS in-memory, tabel proses, fakta host, pipeline shell, alokator, ring buffer, penjadwal, dan simulasi dispatch panggilan sistem.
- **48 uji VM** pada lapisan memori deterministik Blood, plus rangkaian integrasi shell.
- **Pipeline berskrip** melalui `bloodos -c 'env | grep PATH | count'` atau `bloodos shell`.

### Kernel x86-64 yang dapat di-boot

- **Boot dan shell** — ISO multiboot GRUB → trampolin long mode 32→64 bit → entri kernel Blood; shell serial COM1 dengan dispatch perintah di dalam kernel.
- **Timer dan penjadwal preemptif** — PIT 100 Hz pada vektor IDT 32; penjadwalan round-robin setiap 5 tick antara thread kernel dan proses ring 3.
- **Exception dan isolasi kesalahan** — vektor IDT 0–31 mencetak vektor, nama, kode kesalahan, dan RIP (plus CR2 untuk `#PF`) sebelum berhenti; kesalahan mode pengguna membunuh proses yang melanggar (`status 139`) dan mengembalikan kendali ke shell.
- **Proses ring 3** — tabel halaman per proses dengan pemetaan kernel khusus supervisor, wilayah pengguna khusus di `0x40000000`, peralihan stack via TSS, slot pengguna yang dapat di-preempt, dan mask kemampuan per proses (`console`, `vfs`, `ticks`) dengan kuota tetap.
- **Panggilan sistem** — baik `int 0x80` maupun `syscall`/`sysret` (dengan `swapgs` dan status GS per CPU): `write`, `exit`, `ticks`, `read`, `open` (termasuk `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **`fork` copy-on-write** — tabel halaman 4 KiB di atas kumpulan halaman 16 MiB dengan hitungan referensi; penulisan ke halaman bersama memicu trap dan menyalin; tabel halaman dan halaman dipulihkan saat keluar (`churn 30`).
- **Loader ELF64 statis** — `exec` memuat image `ET_EXEC` dari VFS yang dihosting dengan `argc`, `argv`, dan `envp`; `user/init.S` dirakit menjadi `init.elf` statis nyata saat build.
- **VFS in-memory dan FD pengguna** — VFS shell Blood mengenali direktori (induk divalidasi saat membuat/menulis), menegakkan kuota byte yang dapat dikonfigurasi (`vfs quota <bytes>`), dan melaporkan byte terpakai/kapasitas di `vfs list`; ia mempublikasikan file ke tabel yang dihosting (12 file × 8 KiB) tempat `open`/`read`/`write`/`readdir`/`unlink` pengguna beroperasi, dan `vfs read`/`vfs list` shell melihat file buatan pengguna.
- **Bring-up SMP** — parsing ACPI MADT, pengaktifan x2APIC, start AP melalui INIT-SIPI-SIPI dengan `boot/ap_trampoline.S`, status per CPU, dan IPI TLB shootdown (vektor `0x81`); spinlock melindungi kumpulan halaman, kumpulan tabel halaman, dan tabel VFS yang dihosting. AP menjalankan timer LAPIC sendiri dan menyimpan penghitung tick per CPU yang independen, tetapi antrean penjadwal tetap di BSP.
- **Boot terverifikasi CI** — workflow `Kernel` membangun kernel dan ISO, mem-boot-nya di QEMU dengan `-smp 2`, dan memverifikasi sesi berskrip (demo ring 3, fork/exec/ELF, COW, permukaan FD, round-trip VFS, churn, SMP online/IPI, jalur panic).

### Status sekilas

| | |
|---|---|
| Versi | `0.1.0` (eksperimental; belum ada rilis bertag) |
| CLI ruang pengguna | Blood murni 0.0.30, nol dependensi, 48 uji VM |
| Image kernel | `kernel.elf` x86-64 yang dapat di-boot / ISO GRUB; kernel Blood + batas boot minimal |
| CI kernel | Check, lint, build, ISO, boot QEMU berskrip (`-smp 2`) |
| Lisensi | MIT (hanya kode asli — lihat [Lisensi](#lisensi)) |

## Mulai cepat

### Prasyarat

- **Blood 0.0.30** (dipin di `package.blood` dan `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) untuk linking native dan perakitan kernel
- **Untuk image kernel:** QEMU (`qemu-system-x86_64`) dan untuk ISO, `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Instal Blood 0.0.30:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### Bangun dan jalankan CLI ruang pengguna

```sh
git clone https://github.com/saboorsarem/bloodOS.git
cd bloodOS

blood pkg lock                         # verified dependencies: 0
blood check                            # ok: check
blood lint src/                        # ok: 0 lint findings
blood test --engine vm --all-reaching  # 48 executed, 48 passed
blood build bloodos.main -o bloodos    # native binary
./bloodos info
bash tests/integration.sh ./bloodos    # shell integration suite
```

`bloodos info` melaporkan tahap build dan menyatakan secara eksplisit bahwa CLI ruang pengguna bukan kernel:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Bangun dan boot kernel

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Keluaran serial awal yang diharapkan:

```text
[boot] long mode, serial online
Hello from bloodOS!
bloodOS kernel shell — Phase 3
type 'help' for commands
bloodOS> cpus
CPUs online: 0x0000000000000002
cpu 0 online 1 ticks ... idle 0 ipis ...
cpu 1 online 1 ticks 0 idle ... ipis ...
```

`scripts/run-qemu.sh` menjalankan sesi berskrip dan gagal kecuali semua penanda yang diharapkan muncul (pemeriksaan ring 3 hello/kesalahan/kemampuan, fork, exec, loader ELF, `syscall`/`sysret`, waitpid, operasi FD, fork COW, VFS dua arah, churn, SMP online/IPI, panic kernel).

## Shell kernel

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="Shell kernel bloodOS di QEMU: keluaran help dan prompt bloodOS> di COM1" width="100%">
</p>

<p align="center">
  <sub>Konsol serial QEMU — keluaran <code>help</code> dan prompt <code>bloodOS&gt;</code> di COM1.</sub>
</p>

Shell kernel membaca baris dari COM1. Jalankan `help` untuk daftar perintah lengkap.

| Perintah | Deskripsi |
|---|---|
| `help` | Mencetak daftar perintah shell. |
| `status` | Status boot kernel, timer, penjadwal, CPU, mode pengguna, dan ringkasan VFS. |
| `ticks` | Mencetak penghitung tick timer PIT. |
| `ps` | Mencetak tabel thread: indeks, PID, jenis, status, tick, penghitung kerja, kode keluar, kemampuan, nama. |
| `spawn` / `kill N` | Memulai thread pekerja kernel / membunuh thread indeks `N`. |
| `cpus` | Status online per CPU, tick timer BSP, loop idle AP, dan penghitung IPI TLB shootdown. |
| `ls` | Menampilkan VFS in-memory. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Membuat direktori, menulis/membaca file, menampilkan VFS in-memory, dan membatasi byte tersimpan. |
| `run N` | Menjalankan program pengguna `N` di ruang alamatnya sendiri (lihat di bawah). |
| `churn N` | Membuat dan memanen `N` proses untuk menguji pemulihan tabel halaman. |
| `echo X` | Mencetak `X`. |
| `panic` | Memicu `#UD` dan jalur panic kernel (dipakai uji boot). |
| `halt` | Menghentikan kernel melalui perangkat debug-exit QEMU. |

### Program demo `run N`

| N | Demo | Yang diuji |
|---|---|---|
| 0 | `hello` | Masuk ring 3, panggilan `write`, `exit`. |
| 1 | `fault` | Opcode tidak valid di ring 3 → `USERFAULT`, proses dibunuh, shell bertahan. |
| 2 | `spin` | Dua proses ring 3 yang dapat di-preempt mengakumulasi tick timer. |
| 3 | `file` | `open`/`read` pada file bawaan dan yang dipublikasikan VFS. |
| 4 | `nocap` | Mask kemampuan menolak `open`. |
| 5 | `peek` | Pembacaan pengguna atas memori kernel khusus supervisor gagal (`CR2=0x100000`). |
| 6 | `read0` | Pembacaan konsol non-blocking mengembalikan 0 byte. |
| 7 | `fork` | Fork dengan cabang induk/anak terpisah. |
| 8 | `exec` | `exec` mengganti image proses dengan blob bawaan. |
| 9 | `syscall`/`sysret` | Jalur instruksi `syscall` dengan status GS per CPU. |
| 10 | `waitfork` | Induk memblokir di `wait` dan memanen status keluar anak. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` pada VFS yang dihosting. |
| 12 | `loader` | `init.elf` ELF64 statis yang dimuat dengan `argv`/`envp`. |
| 13 | `cow` | `fork` copy-on-write: anak melihat `C`, induk tetap melihat `A`. |

## Referensi CLI

`bloodos <perintah> [args...]` berjalan sebagai proses biasa di host.

| Perintah | Deskripsi |
|---|---|
| `bloodos version` | Mencetak `bloodOS <version> (<stage>)`. |
| `bloodos info` | Ringkasan proses: versi, tahap, toolchain, cwd, jumlah argv/env, waktu Unix, `kernel none`. |
| `bloodos env [name]` | Menampilkan lingkungan sebagai baris `NAME=value`, atau mencetak satu variabel (gagal dengan `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Menggabungkan segmen path tanpa pemisah ganda. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Dekomposisi path. |
| `bloodos path normalize <value>` | Meruntuhkan `.`, `..`, dan pemisah berulang; berhenti di root. |
| `bloodos stat <path>` | Mencetak `size <n> bytes (<human>)` atau `missing: <path>`. |
| `bloodos ls [path]` | Menampilkan direktori, menandai direktori dengan `/`. |
| `bloodos cat <path>` | Mencetak file. |
| `bloodos wc <path>` | Mencetak `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Fakta host: OS, cwd, home, shell, tmpdir, jumlah env, entri PATH, waktu Unix, `kernel none`. |
| `bloodos vfs demo` | Demo VFS in-memory: tulis, baca, tampilkan, hapus. |
| `bloodos proc demo` | Demo tabel proses: buat, status, keluar, panen. |
| `bloodos alloc-sim` | Demo alokator first-fit: pisah, bebas, pakai ulang, gabung. |
| `bloodos sched-sim [quantum] [work...]` | Simulasi penjadwal round-robin (quantum bawaan 2, beban `7 4 5`). |
| `bloodos syscall-sim` | Simulasi dispatch panggilan sistem dengan nomor Linux x86-64 dan bentuk errno. |
| `bloodos ring-sim` | Demo ring buffer berkapasitas tetap: isi, timpa, intip, kuras. |
| `bloodos shell [script]` | Menjalankan baris skrip dengan pipeline `\|`; membaca stdin jika tidak ada skrip. |
| `bloodos grep <needle>` | Menyaring baris input pipa yang mengandung `<needle>`. |
| `bloodos count` | Menghitung baris input pipa. |
| `bloodos help` | Mencetak penggunaan, opsi, dan contoh. |

**Opsi global**

| Opsi | Arti |
|---|---|
| `-h`, `--help` | Tampilkan bantuan. |
| `-V`, `--version` | Tampilkan versi. |
| `-o`, `--output <file>` | Tulis keluaran perintah ke file alih-alih stdout. |
| `-c`, `--command <script>` | Jalankan baris skrip shell dengan pipeline, mis. `bloodos -c 'env \| grep PATH \| count'`. |

> **Catatan:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo`, dan `proc demo` adalah prototipe/simulasi ruang pengguna di atas memori biasa. Penjadwal, alokator, dan VFS yang sebenarnya ada di dalam image kernel yang dapat di-boot.

## Struktur repositori

```text
assets/                  Theme-aware logo lockups, icon set (SVG/PNG/favicon), PNG exports and 1280×640 cover
boot/
  boot.S                 Multiboot header, 32→64-bit trampoline, exception/timer/syscall stubs, context switch
  ap_trampoline.S        Application-processor startup trampoline (real → 32-bit → 64-bit)
  shim.c                 Freestanding hardware boundary: serial, IDT/PIC/PIT, paging, syscalls, SMP, panic
  linker.ld              Kernel link layout (1 MiB)
kernel/
  package.blood          Blood kernel package (bloodos.kernel, Blood 0.0.30, explicit FFI boundary symbols)
  src/kernel.blood       Blood kernel: entry, serial shell, command dispatch, in-memory VFS, scheduler policy
user/
  init.S                 Static ELF64 user program (syscall-based init) loaded by `run 12`
  user.ld                User-space linker script (0x40000000)
tools/
  build-kernel.sh        Blood staticlib + clang/lld -> kernel.elf (embeds init.elf)
  build-iso.sh           GRUB multiboot ISO builder
scripts/
  run-qemu.sh            QEMU boot + scripted serial-shell verification
src/
  main.blood             CLI entry: dispatch, help, errors, output redirection, script runner
  version.blood          Version, stage, toolchain and license constants
  args.blood             Option specs, parsing, usage rendering
  paths.blood            Path join/dirname/basename/ext/stem/segments/normalize
  envx.blood             Environment lookup and listing
  fileops.blood          Exists, read/write text, size, line/word/byte counts, format_size
  procinfo.blood         Process snapshot: cwd, argv, env count, clock
  vfs.blood              In-memory VFS abstraction
  proctable.blood        Userspace process table
  sysinfo.blood          Host/config facts
  shell.blood            Script lines, pipeline splitting, quote-aware tokenizer, grep filter
  allocsim.blood         First-fit allocator prototype
  ringbuf.blood          Fixed-capacity byte ring buffer prototype
  schedsim.blood         Round-robin scheduler simulation
  syscallsim.blood       Syscall dispatch simulation (Linux numbers, errno shape)
  *_tests.blood          VM tests for each module (48 tests)
docs/
  ARCHITECTURE.md        Module map, dependency rules, data flow and kernel layers
  BOOT.md                Boot sequence, hardware boundary, kernel features and open gaps
  ROADMAP.md             Phased plan and exit criteria
  SYSCALLS.md            Host calls used today and syscall-layer coverage
  BUGS.md                Known limitations and rough edges
  launch/                Launch notes and drafts
  screenshots/           Kernel shell capture used in this README
tests/
  integration.sh         Shell smoke suite over the built CLI
GAP_ANALYSIS.md          Capability gaps in Blood 0.0.30 and what remains blocked
CHANGELOG.md             Change history
```

## Pengujian dan CI

**Ruang pengguna**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Workflow Linux (`.github/workflows/linux.yml`) menjalankan semua di atas, membangun biner native `bloodos`, dan menjalankan rangkaian integrasi di `ubuntu-latest`.

**Kernel**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

Workflow kernel (`.github/workflows/kernel.yml`) memeriksa dan melint paket kernel, membangun `kernel.elf` dan `bloodos.iso`, lalu mem-boot ISO di QEMU dengan `-smp 2`. Skrip boot memverifikasi keluaran ring 3, penolakan kemampuan, pemulihan kesalahan pengguna, fork/exec, `syscall`/`sysret`, `wait`, permukaan FD, pemuatan ELF64 dengan `argv`/`envp`, isolasi COW, visibilitas VFS dua arah, pemulihan tabel halaman (`churn 30`), kedua CPU online dengan AP TLB-shootdown IPI, dan jalur panic `#UD` terakhir.

## Peta jalan

| Fase | Tujuan | Status |
|---|---|---|
| 0 | Utilitas ruang pengguna dan lapisan pustaka | Versi dasar `0.1.0`; CLI Blood murni dan modul inti |
| 1 | Inti ruang pengguna dan prototipe dekat kernel | VFS, tabel proses, fakta host, pipeline shell, simulasi alokator/ring/penjadwal/panggilan sistem |
| Bring-up kernel | Kernel x86-64 yang dapat di-boot dengan proses, memori, dan dasar SMP | **Di `main` (belum dirilis):** ring 3, panggilan sistem, fork COW, ELF64 statis, VFS yang dihosting, pemulihan halaman, start AP, dan TLB shootdown IPI |
| Kompatibilitas ABI Linux | Menjalankan biner Linux statis tanpa modifikasi | Belum dimulai; masih ada celah di permukaan panggilan sistem dan loader |

Fase lengkap, kriteria keluar, dan penghambat ada di [docs/ROADMAP.md](../../docs/ROADMAP.md). Prioritas saat ini adalah antrean eksekusi per CPU yang dipasok timer LAPIC, VFS/penyimpanan yang lebih kaya, dukungan ELF dinamis, dan kuota/pembukuan yang lebih kuat.

## Batasan

**Celah toolchain (Blood 0.0.30)**

- Tidak ada target freestanding/bare-metal; Blood menargetkan platform host dan menautkan runtime.
- Tidak ada assembly inline atau intrinsik istimewa untuk tabel deskriptor, trap, tabel halaman, atau entri `syscall`.
- Tidak ada model memori mentah volatil/unsafe untuk MMIO, tabel halaman, atau struktur deskriptor.
- Tidak ada mode runtime tanpa alokasi; karena itu struktur data kernel memakai kumpulan berukuran tetap.
- Tidak ada ABI panggilan sistem mentah atau kendali layout entri/linker khusus.

Celah inilah alasan kernel memakai batas perangkat keras minimal dalam assembly/C (`boot/`) dengan daftar simbol FFI eksplisit di `kernel/package.blood`; Blood tetap menjadi lapisan kebijakan kernel.

**Batas kernel saat ini**

- **SMP:** AP online, menerima tick timer LAPIC sendiri, dan melayani IPI TLB shootdown, tetapi antrean eksekusi dan penjadwal tetap hanya di BSP; tidak ada pekerjaan pengguna di AP dan antrean per CPU belum diimplementasikan.
- **ELF:** hanya `ET_EXEC` statis x86-64 — tanpa `PT_INTERP`, dynamic linking, relokasi, atau ASLR; `argv`/`envp` dibatasi 4 entri × 32 byte.
- **Penyimpanan dan VFS:** hanya memori volatil — tanpa driver blok atau sistem file persisten. VFS shell menyimpan 8 entri dengan path sadar-direktori, kuota byte, dan pembukuan byte; tabel file pengguna yang dihosting datar (tanpa direktori) dan tetap 12 × 8 KiB.
- **Memori dan kuota:** kumpulan tetap (slot, region, FD, halaman tabel) dengan mask kemampuan dasar dan kuota byte VFS shell; tanpa pembukuan byte per proses, demand paging, atau sinyal.
- **Kesalahan:** kesalahan pengguna membunuh proses; kesalahan kernel memicu panic dan berhenti.
- **Heap kernel:** heap Blood tidak dapat dipakai di dalam kernel; struktur kernel memakai kumpulan statis.
- **ABI Linux:** belum diimplementasikan. Kernel memakai nomor panggilan sistem sendiri 1–12; `syscallsim` hanya mensimulasikan tabel dispatch bernomor Linux.

Catatan celah lengkap ada di [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md), dan [docs/BUGS.md](../../docs/BUGS.md).

## Berkontribusi

Issue dan pull request diterima. Sebelum membuka PR:

1. Jalankan gerbang ruang pengguna (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Untuk perubahan kernel, jalankan check/lint kernel dan uji boot QEMU, atau pastikan workflow `Kernel` lulus.
3. Jaga klaim tetap terkait kode dan uji; jika Blood 0.0.30 tidak dapat mengekspresikan sesuatu, dokumentasikan di [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) alih-alih mengakalinya dengan kode salinan atau pinjaman.
4. Jangan menambah kode yang disalin dari kernel Linux atau proyek lain; Linux dipelajari hanya sebagai referensi baca-saja untuk bentuk antarmuka.

## Lisensi

MIT untuk kode asli di repositori ini — lihat [LICENSE](../../LICENSE). Kernel Linux dipelajari sebagai referensi baca-saja tentang bagaimana lapisan panggilan sistem dibentuk; tidak ada kode sumber kernel yang disalin, diporting, atau didistribusikan ulang di sini, dan lisensi kernel Linux tidak berlaku untuk kode ini.
