<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — projek sistem pengendalian x86-64 berperingkat dalam Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Lesen: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  **Projek sistem pengendalian berperingkat yang ditulis dalam Blood.**<br>
  CLI dan lapisan pustaka ruang pengguna dalam Blood tulen, serta imej kernel x86-64 yang boleh but dengan proses ring 3, fork COW, pemuat ELF64 statik, VFS dalam memori dan bring-up SMP.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="Kulit bloodOS — kernel x86-64 boleh but, ring 3, fork COW, ELF64 statik, bring-up SMP" width="100%">
</p>

## Bahasa

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <strong>Bahasa Melayu</strong> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Ikuti saya di X"></a>
</p>

> **Status projek: eksperimen (`0.1.0`, belum ada keluaran bertag).** `main` membawa bring-up kernel yang aktif dan teras ruang pengguna Fasa 1. Kernel boleh but dalam QEMU dan lulus ujian but berskrip dalam CI, tetapi **belum lagi menjadi sistem pengendalian yang boleh digunakan**: penjadual menjalankan satu baris gilir pada BSP, storan bersifat meruap, pemuat ELF hanya mengendalikan imej `ET_EXEC` statik, dan kesalahan kernel berakhir dengan panic. Lihat [Had](#had) dan [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Kandungan

- [Gambaran keseluruhan](#gambaran-keseluruhan)
- [Keupayaan semasa](#keupayaan-semasa)
- [Mula pantas](#mula-pantas)
- [Shell kernel](#shell-kernel)
- [Rujukan CLI](#rujukan-cli)
- [Struktur repositori](#struktur-repositori)
- [Ujian dan CI](#ujian-dan-ci)
- [Peta jalan](#peta-jalan)
- [Had](#had)
- [Menyumbang](#menyumbang)
- [Lesen](#lesen)

## Gambaran keseluruhan

bloodOS ialah cubaan membina sistem pengendalian dalam [Blood](https://github.com/anomalyco/blood) 0.0.30 sambil menyatakan secara jelas apa yang boleh dan tidak boleh dinyatakan oleh toolchain. Repositori disusun dalam fasa, setiap satu dengan kriteria keluar yang boleh disemak:

1. **Asas ruang pengguna (`src/`)** — CLI `bloodos` yang berfungsi, modul pustaka dan 48 ujian VM. Kod ini ialah Blood tulen, tanpa kebergantungan luaran dan tanpa FFI.
2. **Teras ruang pengguna dan prototaip (`src/`)** — VFS dalam memori, jadual proses, lapisan fakta hos, enjin shell/paip, serta prototaip struktur data berbentuk kernel yang boleh diuji (pengagih first-fit, penimbal gelang, penjadual round-robin, jadual penghantaran panggilan sistem).
3. **Bring-up kernel yang boleh but (`boot/`, `kernel/`, `user/`)** — imej kernel x86-64 sebenar yang but dalam QEMU melalui ISO multiboot GRUB. Dasar kernel — shell bersiri, penghantaran arahan, VFS dalam memori dan keputusan benang — ialah Blood. Sempadan perkakasan (stub but, jadual deskriptor, stub pengecualian/pemasa, pertukaran konteks dan shim masa jalan) sengaja dikekalkan minimum dalam pemasangan/C kerana Blood 0.0.30 tiada sasaran freestanding, pemasangan inline atau akses memori mentah yang meruap.

Projek memisahkan dua perkara: **CLI `bloodos` ruang pengguna** ialah proses hos biasa dan melaporkan `kernel none`; **imej kernel** ialah artifak berasingan yang dibina daripada `kernel/` dan `boot/`.

## Keupayaan semasa

### Ruang pengguna (CLI `bloodos`)

- **Blood tulen, sifar kebergantungan** — `blood pkg lock` melaporkan sifar kebergantungan disahkan; tiada C, Rust, TypeScript, Node atau FFI dalam `src/`.
- **14 modul pustaka** merangkumi laluan, penghuraian argumen, akses persekitaran, operasi fail, maklumat proses, metadata versi, VFS dalam memori, jadual proses, fakta hos, paip shell, pengagih, penimbal gelang, penjadual dan simulasi penghantaran panggilan sistem.
- **48 ujian VM** pada lapisan memori deterministik Blood, serta suite integrasi shell.
- **Paip berskrip** melalui `bloodos -c 'env | grep PATH | count'` atau `bloodos shell`.

### Kernel x86-64 yang boleh but

- **But dan shell** — ISO multiboot GRUB → trampolin mod panjang 32→64 bit → pintu masuk kernel Blood; shell bersiri COM1 dengan penghantaran arahan dalam kernel.
- **Pemasa dan penjadual preemptif** — PIT 100 Hz pada vektor IDT 32; penjadualan round-robin setiap 5 tik antara benang kernel dan proses ring 3.
- **Pengecualian dan pengasingan kesalahan** — vektor IDT 0–31 mencetak vektor, nama, kod ralat dan RIP (tambah CR2 untuk `#PF`) sebelum berhenti; kesalahan mod pengguna membunuh proses yang melanggar (`status 139`) dan mengembalikan kawalan kepada shell.
- **Proses ring 3** — jadual halaman per proses dengan pemetaan kernel khusus penyelia, kawasan pengguna khusus di `0x40000000`, pertukaran tindanan melalui TSS, slot pengguna yang boleh di-preempt dan topeng keupayaan per proses (`console`, `vfs`, `ticks`) dengan kuota tetap.
- **Panggilan sistem** — kedua-dua `int 0x80` dan `syscall`/`sysret` (dengan `swapgs` dan keadaan GS per CPU): `write`, `exit`, `ticks`, `read`, `open` (termasuk `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **`fork` salin-semasa-tulis** — jadual halaman 4 KiB di atas kumpulan halaman 16 MiB dengan kiraan rujukan; tulisan ke halaman dikongsi mencetuskan perangkap dan menyalin; jadual halaman dan halaman dipulihkan semasa keluar (`churn 30`).
- **Pemuat ELF64 statik** — `exec` memuatkan imej `ET_EXEC` daripada VFS yang dihoskan dengan `argc`, `argv` dan `envp`; `user/init.S` dipasang menjadi `init.elf` statik sebenar semasa binaan.
- **VFS dalam memori dan FD pengguna** — VFS shell Blood mengenali direktori (induk disahkan semasa cipta/tulis), menguatkuasakan kuota bait boleh konfigurasi (`vfs quota <bytes>`) dan melaporkan bait digunakan/kapasiti dalam `vfs list`; ia menerbitkan fail ke jadual yang dihoskan (12 fail × 8 KiB) tempat `open`/`read`/`write`/`readdir`/`unlink` pengguna beroperasi, dan `vfs read`/`vfs list` shell melihat fail ciptaan pengguna.
- **Bring-up SMP** — penghuraian ACPI MADT, pengaktifan x2APIC, permulaan AP melalui INIT-SIPI-SIPI dengan `boot/ap_trampoline.S`, keadaan per CPU dan IPI TLB shootdown (vektor `0x81`); spinlock melindungi kumpulan halaman, kumpulan jadual halaman dan jadual VFS yang dihoskan. AP menjalankan pemasa LAPIC sendiri dan menyimpan pembilang tik per CPU yang bebas, tetapi baris gilir penjadual kekal di BSP.
- **But disahkan CI** — aliran kerja `Kernel` membina kernel dan ISO, but dalam QEMU dengan `-smp 2` dan mengesahkan sesi berskrip (demo ring 3, fork/exec/ELF, COW, permukaan FD, perjalanan pergi balik VFS, churn, SMP dalam talian/IPI, laluan panic).

### Status sekilas pandang

| | |
|---|---|
| Versi | `0.1.0` (eksperimen; belum ada keluaran bertag) |
| CLI ruang pengguna | Blood tulen 0.0.30, sifar kebergantungan, 48 ujian VM |
| Imej kernel | `kernel.elf` x86-64 boleh but / ISO GRUB; kernel Blood + sempadan but minimum |
| CI kernel | Check, lint, binaan, ISO, but QEMU berskrip (`-smp 2`) |
| Lesen | MIT (kod asal sahaja — lihat [Lesen](#lesen)) |

## Mula pantas

### Prasyarat

- **Blood 0.0.30** (dipinkan dalam `package.blood` dan `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) untuk pemautan natif dan pemasangan kernel
- **Untuk imej kernel:** QEMU (`qemu-system-x86_64`) dan untuk ISO, `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Pasang Blood 0.0.30:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### Bina dan jalankan CLI ruang pengguna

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

`bloodos info` melaporkan peringkat binaan dan menyatakan dengan jelas bahawa CLI ruang pengguna bukan kernel:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Bina dan but kernel

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Keluaran bersiri awal yang dijangka:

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

`scripts/run-qemu.sh` menjalankan sesi berskrip dan gagal melainkan semua penanda yang dijangka muncul (semakan ring 3 hello/kesalahan/keupayaan, fork, exec, pemuat ELF, `syscall`/`sysret`, waitpid, operasi FD, fork COW, VFS dua hala, churn, SMP dalam talian/IPI, panic kernel).

## Shell kernel

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="Shell kernel bloodOS dalam QEMU: keluaran help dan gesaan bloodOS> pada COM1" width="100%">
</p>

<p align="center">
  <sub>Konsol bersiri QEMU — keluaran <code>help</code> dan gesaan <code>bloodOS&gt;</code> pada COM1.</sub>
</p>

Shell kernel membaca baris daripada COM1. Jalankan `help` untuk senarai arahan penuh.

| Arahan | Penerangan |
|---|---|
| `help` | Cetak senarai arahan shell. |
| `status` | Keadaan but kernel, pemasa, penjadual, CPU, mod pengguna dan ringkasan VFS. |
| `ticks` | Cetak pembilang tik pemasa PIT. |
| `ps` | Cetak jadual benang: indeks, PID, jenis, keadaan, tik, pembilang kerja, kod keluar, keupayaan, nama. |
| `spawn` / `kill N` | Mulakan benang pekerja kernel / bunuh benang indeks `N`. |
| `cpus` | Keadaan dalam talian per CPU, tik pemasa BSP, gelung melahu AP dan pembilang IPI TLB shootdown. |
| `ls` | Senaraikan VFS dalam memori. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Cipta direktori, tulis/baca fail, senaraikan VFS dalam memori dan hadkan bait tersimpan. |
| `run N` | Mulakan program pengguna `N` dalam ruang alamatnya sendiri (lihat di bawah). |
| `churn N` | Cipta dan tuai `N` proses untuk menguji pemulihan jadual halaman. |
| `echo X` | Cetak `X`. |
| `panic` | Cetaskan `#UD` dan laluan panic kernel (digunakan oleh ujian but). |
| `halt` | Hentikan kernel melalui peranti debug-exit QEMU. |

### Program demo `run N`

| N | Demo | Apa yang diuji |
|---|---|---|
| 0 | `hello` | Masuk ring 3, panggilan `write`, `exit`. |
| 1 | `fault` | Opkod tidak sah dalam ring 3 → `USERFAULT`, proses dibunuh, shell terselamat. |
| 2 | `spin` | Dua proses ring 3 yang boleh di-preempt mengumpul tik pemasa. |
| 3 | `file` | `open`/`read` pada fail terbina dalam dan yang diterbitkan VFS. |
| 4 | `nocap` | Topeng keupayaan menolak `open`. |
| 5 | `peek` | Bacaan pengguna memori kernel khusus penyelia gagal (`CR2=0x100000`). |
| 6 | `read0` | Bacaan konsol tidak menyekat mengembalikan 0 bait. |
| 7 | `fork` | Fork dengan cabang induk/anak berasingan. |
| 8 | `exec` | `exec` menggantikan imej proses dengan blob terbina dalam. |
| 9 | `syscall`/`sysret` | Laluan arahan `syscall` dengan keadaan GS per CPU. |
| 10 | `waitfork` | Induk menyekat dalam `wait` dan menuai status keluar anak. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` pada VFS yang dihoskan. |
| 12 | `loader` | `init.elf` ELF64 statik dimuatkan dengan `argv`/`envp`. |
| 13 | `cow` | `fork` salin-semasa-tulis: anak melihat `C`, induk masih melihat `A`. |

## Rujukan CLI

`bloodos <arahan> [args...]` berjalan sebagai proses biasa pada hos.

| Arahan | Penerangan |
|---|---|
| `bloodos version` | Cetak `bloodOS <version> (<stage>)`. |
| `bloodos info` | Ringkasan proses: versi, peringkat, toolchain, cwd, kiraan argv/env, masa Unix, `kernel none`. |
| `bloodos env [name]` | Senaraikan persekitaran sebagai baris `NAME=value`, atau cetak satu pemboleh ubah (gagal dengan `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Gabungkan segmen laluan tanpa pemisah berganda. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Penguraian laluan. |
| `bloodos path normalize <value>` | Runtuhkan `.`, `..` dan pemisah berulang; berhenti di akar. |
| `bloodos stat <path>` | Cetak `size <n> bytes (<human>)` atau `missing: <path>`. |
| `bloodos ls [path]` | Senaraikan direktori, menandakan direktori dengan `/`. |
| `bloodos cat <path>` | Cetak fail. |
| `bloodos wc <path>` | Cetak `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Fakta hos: OS, cwd, home, shell, tmpdir, kiraan env, entri PATH, masa Unix, `kernel none`. |
| `bloodos vfs demo` | Demo VFS dalam memori: tulis, baca, senarai, buang. |
| `bloodos proc demo` | Demo jadual proses: cipta, keadaan, keluar, tuai. |
| `bloodos alloc-sim` | Demo pengagih first-fit: pecah, bebas, guna semula, gabung. |
| `bloodos sched-sim [quantum] [work...]` | Simulasi penjadual round-robin (kuantum lalai 2, beban `7 4 5`). |
| `bloodos syscall-sim` | Simulasi penghantaran panggilan sistem dengan nombor Linux x86-64 dan bentuk errno. |
| `bloodos ring-sim` | Demo penimbal gelang berkapasiti tetap: isi, timpa, intai, kuras. |
| `bloodos shell [script]` | Jalankan baris skrip dengan paip `\|`; baca stdin jika tiada skrip. |
| `bloodos grep <needle>` | Tapis baris input paip yang mengandungi `<needle>`. |
| `bloodos count` | Kira baris input paip. |
| `bloodos help` | Cetak penggunaan, pilihan dan contoh. |

**Pilihan global**

| Pilihan | Maksud |
|---|---|
| `-h`, `--help` | Tunjukkan bantuan. |
| `-V`, `--version` | Tunjukkan versi. |
| `-o`, `--output <file>` | Tulis keluaran arahan ke fail dan bukan stdout. |
| `-c`, `--command <script>` | Jalankan baris skrip shell dengan paip, cth. `bloodos -c 'env \| grep PATH \| count'`. |

> **Nota:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` dan `proc demo` ialah prototaip/simulasi ruang pengguna atas memori biasa. Penjadual, pengagih dan VFS sebenar berada di dalam imej kernel yang boleh but.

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

## Ujian dan CI

**Ruang pengguna**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Aliran kerja Linux (`.github/workflows/linux.yml`) menjalankan semua di atas, membina binari natif `bloodos` dan menjalankan suite integrasi pada `ubuntu-latest`.

**Kernel**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

Aliran kerja kernel (`.github/workflows/kernel.yml`) menyemak dan melint pakej kernel, membina `kernel.elf` dan `bloodos.iso`, kemudian but ISO dalam QEMU dengan `-smp 2`. Skrip but mengesahkan keluaran ring 3, penolakan keupayaan, pemulihan kesalahan pengguna, fork/exec, `syscall`/`sysret`, `wait`, permukaan FD, pemuatan ELF64 dengan `argv`/`envp`, pengasingan COW, keterlihatan VFS dua hala, pemulihan jadual halaman (`churn 30`), kedua-dua CPU dalam talian dengan AP TLB-shootdown IPI dan laluan panic `#UD` terakhir.

## Peta jalan

| Fasa | Matlamat | Keadaan |
|---|---|---|
| 0 | Utiliti ruang pengguna dan lapisan pustaka | Versi asas `0.1.0`; CLI Blood tulen dan modul teras |
| 1 | Teras ruang pengguna dan prototaip dekat kernel | VFS, jadual proses, fakta hos, paip shell, simulasi pengagih/gelang/penjadual/panggilan sistem |
| Bring-up kernel | Kernel x86-64 boleh but dengan proses, memori dan asas SMP | **Pada `main` (belum dikeluarkan):** ring 3, panggilan sistem, fork COW, ELF64 statik, VFS dihoskan, pemulihan halaman, permulaan AP dan TLB shootdown IPI |
| Keserasian ABI Linux | Jalankan binari Linux statik tanpa ubah suai | Belum bermula; jurang permukaan panggilan sistem dan pemuat masih ada |

Fasa penuh, kriteria keluar dan penghalang ada di [docs/ROADMAP.md](../../docs/ROADMAP.md). Keutamaan semasa ialah baris gilir pelaksanaan per CPU yang dibekalkan pemasa LAPIC, VFS/storan yang lebih kaya, sokongan ELF dinamik dan kuota/perakaunan yang lebih kukuh.

## Had

**Jurang toolchain (Blood 0.0.30)**

- Tiada sasaran freestanding/bare-metal; Blood menyasarkan platform hos dan memautkan masa jalan.
- Tiada pemasangan inline atau intrinsik istimewa untuk jadual deskriptor, perangkap, jadual halaman atau pintu masuk `syscall`.
- Tiada model memori mentah meruap/tidak selamat untuk MMIO, jadual halaman atau struktur deskriptor.
- Tiada mod masa jalan tanpa peruntukan; oleh itu struktur data kernel menggunakan kumpulan bersaiz tetap.
- Tiada ABI panggilan sistem mentah atau kawalan susun atur pintu masuk/pemaut tersuai.

Jurang ini sebabnya kernel menggunakan sempadan perkakasan minimum dalam pemasangan/C (`boot/`) dengan senarai simbol FFI eksplisit dalam `kernel/package.blood`; Blood kekal sebagai lapisan dasar kernel.

**Had kernel semasa**

- **SMP:** AP dalam talian, menerima tik pemasa LAPIC sendiri dan melayan IPI TLB shootdown, tetapi baris gilir pelaksanaan dan penjadual masih hanya pada BSP; tiada kerja pengguna berjalan pada AP dan baris gilir per CPU belum dilaksanakan.
- **ELF:** hanya `ET_EXEC` statik x86-64 — tiada `PT_INTERP`, pemautan dinamik, pengalihan atau ASLR; `argv`/`envp` dihadkan kepada 4 entri × 32 bait.
- **Storan dan VFS:** memori meruap sahaja — tiada pemacu blok atau sistem fail kekal. VFS shell menyimpan 8 entri dengan laluan sedar-direktori, kuota bait dan perakaunan bait; jadual fail pengguna yang dihoskan adalah rata (tiada direktori) dan tetap pada 12 × 8 KiB.
- **Memori dan kuota:** kumpulan tetap (slot, rantau, FD, halaman jadual) dengan topeng keupayaan asas dan kuota bait VFS shell; tiada perakaunan bait per proses, penukaran halaman atas permintaan atau isyarat.
- **Kesalahan:** kesalahan pengguna membunuh proses; kesalahan kernel mencetuskan panic dan berhenti.
- **Himpunan kernel:** himpunan Blood tidak boleh digunakan dalam kernel; struktur kernel menggunakan kumpulan statik.
- **ABI Linux:** tidak dilaksanakan. Kernel menggunakan nombor panggilan sistem sendiri 1–12; `syscallsim` hanya mensimulasikan jadual penghantaran bernombor Linux.

Rekod jurang penuh ada di [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) dan [docs/BUGS.md](../../docs/BUGS.md).

## Menyumbang

Isu dan permintaan tarik dialu-alukan. Sebelum membuka PR:

1. Jalankan pintu ruang pengguna (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Untuk perubahan kernel, jalankan check/lint kernel dan ujian but QEMU, atau sahkan aliran kerja `Kernel` lulus.
3. Kekalkan dakwaan terikat pada kod dan ujian; jika Blood 0.0.30 tidak dapat menyatakan sesuatu, dokumentasikannya dalam [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) dan bukan mengakalinya dengan kod salinan atau pinjaman.
4. Jangan tambah kod yang disalin daripada kernel Linux atau projek lain; Linux dikaji hanya sebagai rujukan baca-sahaja untuk bentuk antara muka.

## Lesen

MIT untuk kod asal dalam repositori ini — lihat [LICENSE](../../LICENSE). Kernel Linux dikaji sebagai rujukan baca-sahaja tentang bagaimana lapisan panggilan sistem dibentuk; tiada kod sumber kernel disalin, diporting atau diedarkan semula di sini, dan lesen kernel Linux tidak meliputi kod ini.
