<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — fokozatos x86-64 operációs rendszer projekt Bloodban" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Licenc: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  **Fokozatos operációs rendszer projekt Bloodban írva.**<br>
  Tiszta Blood felhasználói tér CLI és könyvtárréteg, valamint indítható x86-64 kernelkép ring 3-as folyamatokkal, COW fork-kal, statikus ELF64 betöltővel, memóriabeli VFS-szel és SMP bring-up-pal.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="bloodOS borító — indítható x86-64 kernel, ring 3, COW fork, statikus ELF64, SMP bring-up" width="100%">
</p>

## Nyelv

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <strong>Magyar</strong> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Kövess az X-en"></a>
</p>

> **Projekt állapota: kísérleti (`0.1.0`, még nincs címkézett kiadás).** A `main` az aktív kernel bring-up munkát és az 1. fázis felhasználói tér magját tartalmazza. A kernel elindul a QEMU-ban és átmegy egy szkriptelt CI boot teszten, de **még nem használható operációs rendszer**: az ütemező egyetlen futtatási sort futtat a BSP-n, a tároló illékony, az ELF betöltő csak statikus `ET_EXEC` képeket kezel, a kernelhibák pedig panic-hoz vezetnek. Lásd [Korlátok](#korlátok) és [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Tartalom

- [Áttekintés](#áttekintés)
- [Jelenlegi képességek](#jelenlegi-képességek)
- [Gyors kezdés](#gyors-kezdés)
- [Kernel shell](#kernel-shell)
- [CLI-referencia](#cli-referencia)
- [Tároló szerkezete](#tároló-szerkezete)
- [Tesztek és CI](#tesztek-és-ci)
- [Ütemterv](#ütemterv)
- [Korlátok](#korlátok)
- [Közreműködés](#közreműködés)
- [Licenc](#licenc)

## Áttekintés

A bloodOS kísérlet egy operációs rendszer építésére [Blood](https://github.com/anomalyco/blood) 0.0.30-ban, miközben nyíltan jelzi, mit tud és mit nem tud kifejezni az eszközlánc. A tároló fázisokra van osztva, mindegyiknek ellenőrizhető kilépési kritériuma van:

1. **Felhasználói tér alap (`src/`)** — működő `bloodos` CLI, könyvtár modulok és 48 VM teszt. Ez a kód tiszta Blood, nincs külső függősége és nem használ FFI-t.
2. **Felhasználói tér mag és prototípusok (`src/`)** — memóriabeli VFS, folyamattábla, hoszt-tény réteg, shell/csővezeték motor, valamint tesztelhető kernel alakú adatszerkezet prototípusok (first-fit foglaló, gyűrűpuffer, round-robin ütemező, rendszerhívás diszpécser tábla).
3. **Indítható kernel bring-up (`boot/`, `kernel/`, `user/`)** — valódi x86-64 kernelkép, amely GRUB multiboot ISO-n keresztül bootol QEMU-ban. A kernel politika — soros shell, parancs diszpécser, memóriabeli VFS és szál döntések — Blood. A hardver határ (boot stub, leírótáblák, kivétel/időzítő stubok, kontextusváltás és runtime shim) szándékosan minimális assembly/C, mert a Blood 0.0.30-nak nincs freestanding célja, inline assembly-je vagy illékony nyers memória hozzáférése.

A projekt két dolgot választ szét: a **felhasználói tér `bloodos` CLI** normál hosztfolyamat és `kernel none`-t jelent; a **kernelkép** külön artefakt, amely a `kernel/` és `boot/` könyvtárakból épül.

## Jelenlegi képességek

### Felhasználói tér (`bloodos` CLI)

- **Tiszta Blood, nulla függőség** — a `blood pkg lock` nulla ellenőrzött függőséget jelent; a `src/`-ben nincs C, Rust, TypeScript, Node vagy FFI.
- **14 könyvtár modul** — útvonalak, argumentum elemzés, környezet hozzáférés, fájlműveletek, folyamat információ, verzió metaadatok, memóriabeli VFS, folyamattáblák, hoszt tények, shell csővezetékek, foglaló, gyűrűpuffer, ütemező és rendszerhívás diszpécser szimulációk.
- **48 VM teszt** a Blood determinisztikus memória rétegein, valamint shell integrációs csomag.
- **Szkriptelt csővezetékek** a `bloodos -c 'env | grep PATH | count'` vagy `bloodos shell` segítségével.

### Indítható x86-64 kernel

- **Boot és shell** — GRUB multiboot ISO → 32→64 bites long mode trambulin → Blood kernel belépés; COM1 soros shell kernelbeli parancs diszpécserrel.
- **Időzítő és preemptív ütemező** — PIT 100 Hz-en az IDT 32 vektoron; round-robin ütemezés 5 tickenként a kernel szálak és a ring 3 folyamatok között.
- **Kivételek és hibaizoláció** — az IDT 0–31 vektorok kinyomtatják a vektort, nevet, hibakódot és RIP-et (plusz CR2 a `#PF`-hez) leállás előtt; a felhasználói módú hibák megölik a vétkes folyamatot (`status 139`) és visszaadják a vezérlést a shellnek.
- **Ring 3 folyamatok** — folyamatonkénti laptáblák csak szupervizor kernel leképezésekkel, dedikált felhasználói régió a `0x40000000` címen, TSS veremváltás, preemptálható felhasználói slotok és folyamatonkénti képességmaszkok (`console`, `vfs`, `ticks`) rögzített kvótákkal.
- **Rendszerhívások** — mind az `int 0x80`, mind a `syscall`/`sysret` (CPU-nkénti GS állapottal, `swapgs`-szel): `write`, `exit`, `ticks`, `read`, `open` (`O_CREAT` is), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **Copy-on-write `fork`** — 4 KiB laptáblák hivatkozásszámlált 16 MiB lapkészlet felett; a megosztott lapokra írás csapdát vált ki és másol; a laptáblák és lapok kilépéskor visszanyerhetők (`churn 30`).
- **Statikus ELF64 betöltő** — az `exec` a hosztolt VFS-ből tölti be az `ET_EXEC` képeket `argc`, `argv` és `envp` paraméterekkel; a `user/init.S` build időben valódi statikus `init.elf`-fé lesz összeszerelve.
- **Memóriabeli VFS és felhasználói FD-k** — a Blood shell VFS-e könyvtár-tudatos (a szülők létrehozáskor/íráskor ellenőrzöttek), konfigurálható bájt kvótát kényszerít ki (`vfs quota <bytes>`), és a `vfs list`-ben jelenti a használt/kapacitás bájtokat; fájlokat publikál egy hosztolt táblába (12 fájl × 8 KiB), ahol a felhasználói `open`/`read`/`write`/`readdir`/`unlink` működik, és a shell `vfs read`/`vfs list` látja a felhasználó által létrehozott fájlokat.
- **SMP bring-up** — ACPI MADT elemzés, x2APIC engedélyezés, AP indítás INIT-SIPI-SIPI-vel a `boot/ap_trampoline.S` segítségével, CPU-nkénti állapot és TLB shootdown IPI-k (`0x81` vektor); a spinlockok védik a lapkészletet, a laptábla készletet és a hosztolt VFS táblát. Az AP-k saját LAPIC időzítőket futtatnak és független CPU-nkénti tick számlálókat tartanak, de az ütemező futtatási sora a BSP-n marad.
- **CI-vel ellenőrzött boot** — a `Kernel` workflow felépíti a kernelt és az ISO-t, `-smp 2`-vel bootolja QEMU-ban, és ellenőrzi a szkriptelt munkamenetet (ring 3 demók, fork/exec/ELF, COW, FD felület, VFS oda-vissza, churn, SMP online/IPI-k, panic útvonal).

### Állapot egy pillantásra

| | |
|---|---|
| Verzió | `0.1.0` (kísérleti; még nincs címkézett kiadás) |
| Felhasználói tér CLI | Tiszta Blood 0.0.30, nulla függőség, 48 VM teszt |
| Kernelkép | Indítható x86-64 `kernel.elf` / GRUB ISO; Blood kernel + minimális boot határ |
| Kernel CI | Check, lint, build, ISO, szkriptelt QEMU boot (`-smp 2`) |
| Licenc | MIT (csak eredeti kód — lásd [Licenc](#licenc)) |

## Gyors kezdés

### Előfeltételek

- **Blood 0.0.30** (rögzítve a `package.blood` és `kernel/package.blood` fájlokban)
- **Clang/LLD** (Clang 16+) a natív linkeléshez és kernel assembly-hez
- **A kernelképhez:** QEMU (`qemu-system-x86_64`), az ISO-hoz pedig `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Blood 0.0.30 telepítése:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### A felhasználói tér CLI építése és futtatása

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

A `bloodos info` jelenti a build fázist és kifejezetten kimondja, hogy a felhasználói tér CLI nem kernel:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### A kernel építése és indítása

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Várható kezdeti soros kimenet:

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

A `scripts/run-qemu.sh` szkriptelt munkamenetet futtat és elbukik, ha nem jelenik meg minden várt jelölő (ring 3 hello/hiba/képesség ellenőrzések, fork, exec, ELF betöltő, `syscall`/`sysret`, waitpid, FD műveletek, COW fork, kétirányú VFS, churn, SMP online/IPI-k, kernel panic).

## Kernel shell

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="bloodOS kernel shell a QEMU-ban: help kimenet és a bloodOS> prompt a COM1-en" width="100%">
</p>

<p align="center">
  <sub>QEMU soros konzol — <code>help</code> kimenet és a <code>bloodOS&gt;</code> prompt a COM1-en.</sub>
</p>

A kernel shell sorokat olvas a COM1-ről. A teljes parancslistához futtassa a `help`-et.

| Parancs | Leírás |
|---|---|
| `help` | Kiírja a shell parancslistáját. |
| `status` | Kernel boot állapot, időzítő, ütemező, CPU, felhasználói mód és VFS összegzés. |
| `ticks` | Kiírja a PIT időzítő tick számlálóját. |
| `ps` | Kiírja a szál táblát: index, PID, típus, állapot, tickek, munka számláló, kilépési kód, képességek, név. |
| `spawn` / `kill N` | Kernel munkaszálat indít / megöli az `N` indexű szálat. |
| `cpus` | CPU-nkénti online állapot, BSP időzítő tickek, AP tétlen ciklusok és TLB-shootdown IPI számlálók. |
| `ls` | Listázza a memóriabeli VFS-t. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Könyvtárak létrehozása, fájlok írása/olvasása, memóriabeli VFS listázása és a tárolt bájtok korlátozása. |
| `run N` | Az `N` felhasználói programot saját címterében indítja (lásd lent). |
| `churn N` | `N` folyamatot hoz létre és takarít be a laptábla visszanyerés teszteléséhez. |
| `echo X` | Kiírja az `X`-et. |
| `panic` | Kiváltja a `#UD`-t és a kernel panic útvonalat (a boot teszt használja). |
| `halt` | Leállítja a kernelt a QEMU debug-exit eszközén keresztül. |

### `run N` demóprogramok

| N | Demó | Mit vizsgál |
|---|---|---|
| 0 | `hello` | Ring 3 belépés, `write` rendszerhívás, `exit`. |
| 1 | `fault` | Érvénytelen opkód ring 3-ban → `USERFAULT`, folyamat megölve, a shell túlél. |
| 2 | `spin` | Két preemptálható ring 3 folyamat időzítő tickeket halmoz fel. |
| 3 | `file` | `open`/`read` beépített és VFS-ben publikált fájlokon. |
| 4 | `nocap` | A képességmaszk megtagadja az `open`-t. |
| 5 | `peek` | Felhasználói olvasás csak szupervizor kernel memóriából hibát okoz (`CR2=0x100000`). |
| 6 | `read0` | Nem blokkoló konzol olvasás 0 bájtot ad vissza. |
| 7 | `fork` | Fork külön szülő/gyermek ágakkal. |
| 8 | `exec` | Az `exec` beépített blobbal cseréli a folyamat képét. |
| 9 | `syscall`/`sysret` | `syscall` utasítás útvonal CPU-nkénti GS állapottal. |
| 10 | `waitfork` | A szülő blokkol a `wait`-ben és begyűjti a gyermek kilépési állapotát. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` a hosztolt VFS-en. |
| 12 | `loader` | Statikus ELF64 `init.elf` betöltve `argv`/`envp`-vel. |
| 13 | `cow` | Copy-on-write `fork`: a gyermek `C`-t lát, a szülő még mindig `A`-t. |

## CLI-referencia

A `bloodos <parancs> [args...]` normál folyamatként fut a hoszton.

| Parancs | Leírás |
|---|---|
| `bloodos version` | Kiírja: `bloodOS <version> (<stage>)`. |
| `bloodos info` | Folyamat összegzés: verzió, fázis, eszközlánc, cwd, argv/env számok, Unix idő, `kernel none`. |
| `bloodos env [name]` | Környezetet `NAME=value` sorokként listázza, vagy egy változót ír ki (hiba: `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Útvonal szegmenseket fűz össze dupla elválasztók nélkül. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Útvonal felbontás. |
| `bloodos path normalize <value>` | Összevonja a `.`, `..` és ismételt elválasztókat; a gyökérnél megáll. |
| `bloodos stat <path>` | Kiírja: `size <n> bytes (<human>)` vagy `missing: <path>`. |
| `bloodos ls [path]` | Könyvtárat listáz, a könyvtárakat `/` jellel jelöli. |
| `bloodos cat <path>` | Kiír egy fájlt. |
| `bloodos wc <path>` | Kiírja: `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Hoszt tények: OS, cwd, home, shell, tmpdir, env szám, PATH bejegyzések, Unix idő, `kernel none`. |
| `bloodos vfs demo` | Memóriabeli VFS demó: írás, olvasás, listázás, törlés. |
| `bloodos proc demo` | Folyamattábla demó: indítás, állapot, kilépés, begyűjtés. |
| `bloodos alloc-sim` | First-fit foglaló demó: hasítás, felszabadítás, újrahasználat, egyesítés. |
| `bloodos sched-sim [quantum] [work...]` | Round-robin ütemező szimuláció (alapértelmezett quantum 2, terhelések `7 4 5`). |
| `bloodos syscall-sim` | Rendszerhívás diszpécser szimuláció Linux x86-64 számokkal és errno formákkal. |
| `bloodos ring-sim` | Rögzített kapacitású gyűrűpuffer demó: megtöltés, felülírás, betekintés, kiürítés. |
| `bloodos shell [script]` | Szkript sorokat futtat `\|` csővezetékekkel; szkript nélkül stdin-t olvas. |
| `bloodos grep <needle>` | Kiszűri a `<needle>`-t tartalmazó cső bemeneti sorokat. |
| `bloodos count` | Megszámolja a cső bemeneti sorokat. |
| `bloodos help` | Kiírja a használatot, opciókat és példákat. |

**Globális opciók**

| Opció | Jelentés |
|---|---|
| `-h`, `--help` | Súgó megjelenítése. |
| `-V`, `--version` | Verzió megjelenítése. |
| `-o`, `--output <file>` | A parancs kimenetét fájlba írja stdout helyett. |
| `-c`, `--command <script>` | Shell szkript sorokat futtat csővezetékekkel, pl. `bloodos -c 'env \| grep PATH \| count'`. |

> **Megjegyzés:** a `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` és `proc demo` felhasználói tér prototípusok/szimulációk közönséges memórián. A valódi ütemező, foglaló és VFS az indítható kernelképen belül van.

## Tároló szerkezete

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

## Tesztek és CI

**Felhasználói tér**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

A Linux workflow (`.github/workflows/linux.yml`) lefuttatja a fentieket, felépíti a natív `bloodos` binárist és futtatja az integrációs csomagot az `ubuntu-latest`-en.

**Kernel**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

A kernel workflow (`.github/workflows/kernel.yml`) ellenőrzi és linteli a kernel csomagot, felépíti a `kernel.elf` és `bloodos.iso` fájlokat, majd `-smp 2`-vel bootolja az ISO-t QEMU-ban. A boot szkript ellenőrzi a ring 3 kimenetet, a képesség megtagadást, a felhasználói hiba helyreállítást, a fork/exec-et, a `syscall`/`sysret`-et, a `wait`-et, az FD felületet, az ELF64 betöltést `argv`/`envp`-vel, a COW izolációt, a kétirányú VFS láthatóságot, a laptábla visszanyerést (`churn 30`), mindkét CPU online állapotát AP TLB-shootdown IPI-kkel és a záró `#UD` panic útvonalat.

## Ütemterv

| Fázis | Cél | Állapot |
|---|---|---|
| 0 | Felhasználói tér segédprogramok és könyvtárréteg | Alapverzió `0.1.0`; tiszta Blood CLI és magmodulok |
| 1 | Felhasználói tér mag és kernelközeli prototípusok | VFS, folyamattábla, hoszt tények, shell csővezetékek, foglaló/gyűrű/ütemező/rendszerhívás szimulációk |
| Kernel bring-up | Indítható x86-64 kernel folyamatokkal, memóriával és SMP alapokkal | **A `main`-en (nem kiadott):** ring 3, rendszerhívások, COW fork, statikus ELF64, hosztolt VFS, lap visszanyerés, AP indítás és TLB shootdown IPI-k |
| Linux ABI kompatibilitás | Módosítatlan statikus Linux binárisok futtatása | Nem kezdődött el; hiányok maradnak a rendszerhívás felületen és a betöltőben |

A teljes fázisok, kilépési kritériumok és blokkolók a [docs/ROADMAP.md](../../docs/ROADMAP.md) fájlban vannak. A jelenlegi prioritások a LAPIC időzítőkkel táplált CPU-nkénti futtatási sorok, gazdagabb VFS/tároló, dinamikus ELF támogatás és erősebb kvóták/elszámolás.

## Korlátok

**Eszközlánc hiányosságok (Blood 0.0.30)**

- Nincs freestanding/bare-metal cél; a Blood hoszt platformokat céloz és runtime-ot linkel.
- Nincs inline assembly vagy privilegizált intrinsic leírótáblákhoz, csapdákhoz, laptáblákhoz vagy `syscall` belépéshez.
- Nincs illékony/unsafe nyers memória modell MMIO-hoz, laptáblákhoz vagy leíró struktúrákhoz.
- Nincs allokációmentes runtime mód; ezért a kernel adatszerkezetek rögzített méretű készleteket használnak.
- Nincs nyers rendszerhívás ABI vagy egyéni belépés/linker elrendezés vezérlés.

Ezek a hiányosságok az oka, hogy a kernel minimális assembly/C hardver határt (`boot/`) használ explicit FFI szimbólumlistával a `kernel/package.blood` fájlban; a Blood marad a kernel politikai réteg.

**Jelenlegi kernel korlátok**

- **SMP:** az AP-k online vannak, saját LAPIC időzítő tickeket kapnak és TLB shootdown IPI-ket szolgálnak ki, de a futtatási sor és az ütemező továbbra is csak a BSP-n van; az AP-ken nem fut felhasználói munka és a CPU-nkénti futtatási sorok még nincsenek implementálva.
- **ELF:** csak statikus `ET_EXEC` x86-64 — nincs `PT_INTERP`, dinamikus linkelés, relokációk vagy ASLR; az `argv`/`envp` 4 bejegyzés × 32 bájtra korlátozott.
- **Tároló és VFS:** csak illékony memória — nincs blokkmeghajtó vagy tartós fájlrendszer. A shell VFS 8 bejegyzést tart könyvtár-tudatos útvonalakkal, bájt kvótával és bájt elszámolással; a hosztolt felhasználói fájltábla lapos (nincs könyvtár) és 12 × 8 KiB-ra rögzített.
- **Memória és kvóták:** rögzített készletek (slotok, régiók, FD-k, laptábla lapok) alap képességmaszkokkal és shell VFS bájt kvótával; nincs folyamatonkénti bájt elszámolás, igény szerinti lapozás vagy szignálok.
- **Hibák:** a felhasználói hibák megölik a folyamatot; a kernelhibák panic-hoz és leálláshoz vezetnek.
- **Kernel heap:** a Blood heap nem használható a kernelben; a kernel struktúrák statikus készleteket használnak.
- **Linux ABI:** nincs implementálva. A kernel saját rendszerhívás számokat használ 1–12; a `syscallsim` csak Linux számozású diszpécser táblát szimulál.

A teljes hiánylista a [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) és [docs/BUGS.md](../../docs/BUGS.md) fájlokban van.

## Közreműködés

Az issue-kat és pull request-eket szívesen fogadjuk. PR megnyitása előtt:

1. Futtassa a felhasználói tér kapukat (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Kernel változtatásokhoz futtassa a kernel check/lint-et és a QEMU boot tesztet, vagy erősítse meg, hogy a `Kernel` workflow átmegy.
3. Tartsa az állításokat a kódhoz és tesztekhez kötve; ha a Blood 0.0.30 nem tud kifejezni valamit, dokumentálja a [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) fájlban ahelyett, hogy másolt vagy kölcsönzött kóddal kerülné meg.
4. Ne adjon hozzá a Linux kerneltől vagy más projektektől másolt kódot; a Linux csak olvasható referenciaként tanulmányozott az interfészek formájához.

## Licenc

MIT a tároló eredeti kódjára — lásd [LICENSE](../../LICENSE). A Linux kernel csak olvasható referenciaként tanulmányozott arról, hogyan formálódik egy rendszerhívás réteg; itt semmilyen kernel forráskód nem másolódik, portolódik vagy terjesztődik újra, és a Linux kernel licenc nem terjed ki erre a kódra.
