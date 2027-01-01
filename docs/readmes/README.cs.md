<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — etapový projekt operačního systému x86-64 v Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Licence: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  **Etapový projekt operačního systému napsaný v Blood.**<br>
  CLI a knihovní vrstva v uživatelském prostoru v čistém Blood a bootovatelný obraz jádra x86-64 s procesy ring 3, COW fork, statickým ELF64 loaderem, VFS v paměti a SMP bring-up.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="Obálka bloodOS — bootovatelné jádro x86-64, ring 3, COW fork, statický ELF64, SMP bring-up" width="100%">
</p>

## Jazyk

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <strong>Čeština</strong> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Sledujte mě na X"></a>
</p>

> **Stav projektu: experimentální (`0.1.0`, zatím žádné označené vydání).** `main` obsahuje aktivní bring-up jádra a uživatelský základ fáze 1. Jádro se bootuje v QEMU a prochází skriptovaným boot testem v CI, ale **zatím není použitelným operačním systémem**: plánovač provozuje jednu frontu na BSP, úložiště je volatilní, ELF loader zvládá jen statické obrazy `ET_EXEC` a chyby jádra končí panic. Viz [Omezení](#omezení) a [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Obsah

- [Přehled](#přehled)
- [Aktuální možnosti](#aktuální-možnosti)
- [Rychlý start](#rychlý-start)
- [Shell jádra](#shell-jádra)
- [Reference CLI](#reference-cli)
- [Struktura repozitáře](#struktura-repozitáře)
- [Testy a CI](#testy-a-ci)
- [Plán vývoje](#plán-vývoje)
- [Omezení](#omezení)
- [Přispívání](#přispívání)
- [Licence](#licence)

## Přehled

bloodOS je pokus postavit operační systém v [Blood](https://github.com/anomalyco/blood) 0.0.30 a být přitom otevřený o tom, co toolchain umí a neumí vyjádřit. Repozitář je uspořádán do fází, každá má ověřitelné kritérium dokončení:

1. **Základ uživatelského prostoru (`src/`)** — funkční CLI `bloodos`, knihovní moduly a 48 VM testů. Tento kód je čistý Blood, bez externích závislostí a bez FFI.
2. **Jádro uživatelského prostoru a prototypy (`src/`)** — VFS v paměti, tabulka procesů, vrstva faktů hostitele, shell/pipeline engine a testovatelné prototypy datových struktur ve stylu jádra (first-fit alokátor, kruhový buffer, round-robin plánovač, tabulka dispatch systémových volání).
3. **Bring-up bootovatelného jádra (`boot/`, `kernel/`, `user/`)** — skutečný obraz jádra x86-64, který se bootuje v QEMU přes multiboot ISO GRUB. Politika jádra — sériový shell, dispatch příkazů, VFS v paměti a rozhodování o vláknech — je Blood. Hardwarová hranice (boot stub, tabulky deskriptorů, stuby výjimek/časovače, přepínání kontextu a runtime shim) je záměrně jen minimem assembleru/C, protože Blood 0.0.30 nemá freestanding cíl, inline assembler ani volatilní přístup k surové paměti.

Projekt odděluje dvě věci: **CLI `bloodos` v uživatelském prostoru** je běžný proces hostitele a hlásí `kernel none`; **obraz jádra** je samostatný artefakt sestavovaný z `kernel/` a `boot/`.

## Aktuální možnosti

### Uživatelský prostor (CLI `bloodos`)

- **Čistý Blood, nula závislostí** — `blood pkg lock` hlásí nula ověřených závislostí; v `src/` není C, Rust, TypeScript, Node ani FFI.
- **14 knihovních modulů** pokrývajících cesty, parsování argumentů, přístup k prostředí, souborové operace, informace o procesech, metadata verze, VFS v paměti, tabulky procesů, fakta hostitele, shell pipelines, alokátor, kruhový buffer, plánovač a simulace dispatch systémových volání.
- **48 VM testů** nad deterministickými paměťovými vrstvami Blood a shell integrační sada.
- **Skriptované pipeline** přes `bloodos -c 'env | grep PATH | count'` nebo `bloodos shell`.

### Bootovatelné jádro x86-64

- **Boot a shell** — multiboot ISO GRUB → trampolína long mode 32→64 bitů → vstup jádra Blood; sériový shell COM1 s dispatch příkazů v jádře.
- **Časovač a preemptivní plánovač** — PIT 100 Hz na vektoru IDT 32; round-robin plánování každých 5 ticků mezi vlákny jádra a procesy ring 3.
- **Výjimky a izolace chyb** — vektory IDT 0–31 vytisknou vektor, název, kód chyby a RIP (plus CR2 pro `#PF`) před zastavením; chyby v uživatelském režimu zabijí viný proces (`status 139`) a vrátí řízení shellu.
- **Procesy ring 3** — tabulky stránek na proces s mapováním jádra jen pro supervisora, vyhrazená uživatelská oblast na `0x40000000`, přepínání zásobníku přes TSS, preemptivní uživatelské sloty a masky oprávnění na proces (`console`, `vfs`, `ticks`) s pevnými kvótami.
- **Systémová volání** — jak `int 0x80`, tak `syscall`/`sysret` (s `swapgs` a stavem GS na CPU): `write`, `exit`, `ticks`, `read`, `open` (včetně `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **`fork` copy-on-write** — tabulky stránek 4 KiB nad počítaným fondem 16 MiB; zápisy do sdílených stránek vyvolají trap a kopírují; tabulky stránek a stránky se při ukončení uvolní (`churn 30`).
- **Statický ELF64 loader** — `exec` načítá obrazy `ET_EXEC` z hostovaného VFS s `argc`, `argv` a `envp`; `user/init.S` se při sestavení asembluje do skutečného statického `init.elf`.
- **VFS v paměti a uživatelské FD** — VFS shellu Blood zná adresáře (rodiče se validují při vytvoření/zápisu), uplatňuje konfigurovatelnou kvótu bajtů (`vfs quota <bytes>`) a hlásí použité/kapacitní bajty ve `vfs list`; publikuje soubory do hostované tabulky (12 souborů × 8 KiB), kde pracují uživatelské `open`/`read`/`write`/`readdir`/`unlink`, a `vfs read`/`vfs list` shellu vidí soubory vytvořené uživatelem.
- **SMP bring-up** — parsování ACPI MADT, zapnutí x2APIC, start AP přes INIT-SIPI-SIPI s `boot/ap_trampoline.S`, stav na CPU a IPI pro TLB shootdown (vektor `0x81`); spinlocky chrání fond stránek, fond tabulek stránek a hostovanou VFS tabulku. AP běží vlastní LAPIC časovače a udržují nezávislé počítadla ticků na CPU, ale fronta plánovače zůstává na BSP.
- **CI ověřený boot** — workflow `Kernel` sestaví jádro a ISO, bootuje ho v QEMU s `-smp 2` a ověřuje skriptovanou relaci (ring 3 dema, fork/exec/ELF, COW, FD rozhraní, round-trip VFS, churn, SMP online/IPI, cesta panic).

### Stav v kostce

| | |
|---|---|
| Verze | `0.1.0` (experimentální; zatím žádné označené vydání) |
| CLI uživatelského prostoru | Čistý Blood 0.0.30, nula závislostí, 48 VM testů |
| Obraz jádra | Bootovatelný `kernel.elf` x86-64 / ISO GRUB; jádro Blood + minimální boot hranice |
| CI jádra | Check, lint, build, ISO, skriptovaný QEMU boot (`-smp 2`) |
| Licence | MIT (pouze originální kód — viz [Licence](#licence)) |

## Rychlý start

### Předpoklady

- **Blood 0.0.30** (připnuto v `package.blood` a `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) pro nativní linkování a assembler jádra
- **Pro obraz jádra:** QEMU (`qemu-system-x86_64`) a pro ISO `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Instalace Blood 0.0.30:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### Sestavení a spuštění CLI uživatelského prostoru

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

`bloodos info` hlásí fázi sestavení a výslovně uvádí, že CLI uživatelského prostoru není jádrem:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Sestavení a boot jádra

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Očekávaný úvodní sériový výstup:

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

`scripts/run-qemu.sh` spouští skriptovanou relaci a selže, pokud se neobjeví všechny očekávané značky (ring 3 hello/chyba/oprávnění, fork, exec, ELF loader, `syscall`/`sysret`, waitpid, FD operace, COW fork, obousměrný VFS, churn, SMP online/IPI, panic jádra).

## Shell jádra

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="Shell jádra bloodOS v QEMU: výstup help a výzva bloodOS> na COM1" width="100%">
</p>

<p align="center">
  <sub>Sériová konzole QEMU — výstup <code>help</code> a výzva <code>bloodOS&gt;</code> na COM1.</sub>
</p>

Shell jádra čte řádky z COM1. Spusťte `help` pro úplný seznam příkazů.

| Příkaz | Popis |
|---|---|
| `help` | Vytiskne seznam příkazů shellu. |
| `status` | Stav bootu jádra, časovač, plánovač, CPU, uživatelský režim a shrnutí VFS. |
| `ticks` | Vytiskne počítadlo ticků časovače PIT. |
| `ps` | Vytiskne tabulku vláken: index, PID, druh, stav, ticky, počítadlo práce, exit kód, oprávnění, název. |
| `spawn` / `kill N` | Spustí pracovní vlákno jádra / zabije vlákno s indexem `N`. |
| `cpus` | Stav online na CPU, ticky časovače BSP, smyčky nečinnosti AP a počítadla IPI pro TLB shootdown. |
| `ls` | Vypíše VFS v paměti. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Vytváření adresářů, zápis/čtení souborů, výpis VFS v paměti a omezení uložených bajtů. |
| `run N` | Spustí uživatelský program `N` ve vlastním adresním prostoru (viz níže). |
| `churn N` | Vytvoří a sklidí `N` procesů k ověření uvolňování tabulek stránek. |
| `echo X` | Vytiskne `X`. |
| `panic` | Vyvolá `#UD` a cestu panic jádra (používá boot test). |
| `halt` | Zastaví jádro přes zařízení debug-exit v QEMU. |

### Demo programy `run N`

| N | Demo | Co ověřuje |
|---|---|---|
| 0 | `hello` | Vstup ring 3, volání `write`, `exit`. |
| 1 | `fault` | Neplatný opcode v ring 3 → `USERFAULT`, proces zabit, shell přežije. |
| 2 | `spin` | Dva preemptivní procesy ring 3 kumulují ticky časovače. |
| 3 | `file` | `open`/`read` na vestavěných a ve VFS publikovaných souborech. |
| 4 | `nocap` | Maska oprávnění odmítne `open`. |
| 5 | `peek` | Uživatelské čtení paměti jádra jen pro supervisora selže (`CR2=0x100000`). |
| 6 | `read0` | Neblokující čtení konzole vrátí 0 bajtů. |
| 7 | `fork` | Fork s oddělenými větvemi rodiče a potomka. |
| 8 | `exec` | `exec` nahradí obraz procesu vestavěným blobem. |
| 9 | `syscall`/`sysret` | Cesta instrukce `syscall` se stavem GS na CPU. |
| 10 | `waitfork` | Rodič blokuje ve `wait` a sklidí exit stav potomka. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` na hostovaném VFS. |
| 12 | `loader` | Statický ELF64 `init.elf` načtený s `argv`/`envp`. |
| 13 | `cow` | Copy-on-write `fork`: potomek vidí `C`, rodič stále `A`. |

## Reference CLI

`bloodos <příkaz> [args...]` běží jako běžný proces na hostiteli.

| Příkaz | Popis |
|---|---|
| `bloodos version` | Vytiskne `bloodOS <version> (<stage>)`. |
| `bloodos info` | Shrnutí procesu: verze, fáze, toolchain, cwd, počty argv/env, Unix čas, `kernel none`. |
| `bloodos env [name]` | Vypíše prostředí jako řádky `NAME=value`, nebo jednu proměnnou (selže s `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Spojí segmenty cesty bez zdvojených oddělovačů. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Rozklad cesty. |
| `bloodos path normalize <value>` | Sbalí `.`, `..` a opakované oddělovače; zastaví se v kořeni. |
| `bloodos stat <path>` | Vytiskne `size <n> bytes (<human>)` nebo `missing: <path>`. |
| `bloodos ls [path]` | Vypíše adresář, adresáře označí `/`. |
| `bloodos cat <path>` | Vytiskne soubor. |
| `bloodos wc <path>` | Vytiskne `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Fakta hostitele: OS, cwd, home, shell, tmpdir, počet env, položky PATH, Unix čas, `kernel none`. |
| `bloodos vfs demo` | Demo VFS v paměti: zápis, čtení, výpis, odstranění. |
| `bloodos proc demo` | Demo tabulky procesů: vytvoření, stav, ukončení, sklizeň. |
| `bloodos alloc-sim` | Demo first-fit alokátoru: rozdělení, uvolnění, opětovné použití, sloučení. |
| `bloodos sched-sim [quantum] [work...]` | Simulace round-robin plánovače (výchozí quantum 2, zátěže `7 4 5`). |
| `bloodos syscall-sim` | Simulace dispatch systémových volání s čísly Linux x86-64 a tvary errno. |
| `bloodos ring-sim` | Demo kruhového bufferu s pevnou kapacitou: naplnění, přepsání, nahlédnutí, vyprázdnění. |
| `bloodos shell [script]` | Spustí řádky skriptu s pipeline `\|`; bez skriptu čte stdin. |
| `bloodos grep <needle>` | Filtruje řádky pipe vstupu obsahující `<needle>`. |
| `bloodos count` | Počítá řádky pipe vstupu. |
| `bloodos help` | Vytiskne použití, volby a příklady. |

**Globální volby**

| Volba | Význam |
|---|---|
| `-h`, `--help` | Zobrazit nápovědu. |
| `-V`, `--version` | Zobrazit verzi. |
| `-o`, `--output <file>` | Zapsat výstup příkazu do souboru místo stdout. |
| `-c`, `--command <script>` | Spustit řádky shell skriptu s pipeline, např. `bloodos -c 'env \| grep PATH \| count'`. |

> **Poznámka:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` a `proc demo` jsou prototypy/simulace uživatelského prostoru nad běžnou pamětí. Skutečný plánovač, alokátor a VFS jsou uvnitř bootovatelného obrazu jádra.

## Struktura repozitáře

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

## Testy a CI

**Uživatelský prostor**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Linux workflow (`.github/workflows/linux.yml`) spustí vše výše, sestaví nativní binárku `bloodos` a spustí integrační sadu na `ubuntu-latest`.

**Jádro**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

Workflow jádra (`.github/workflows/kernel.yml`) zkontroluje a prolintuje balíček jádra, sestaví `kernel.elf` a `bloodos.iso` a poté bootuje ISO v QEMU s `-smp 2`. Boot skript ověřuje výstup ring 3, odmítnutí oprávnění, obnovu po uživatelských chybách, fork/exec, `syscall`/`sysret`, `wait`, FD rozhraní, načtení ELF64 s `argv`/`envp`, COW izolaci, obousměrnou viditelnost VFS, uvolňování tabulek stránek (`churn 30`), oba CPU online s AP TLB-shootdown IPI a závěrečnou cestu panic `#UD`.

## Plán vývoje

| Fáze | Cíl | Stav |
|---|---|---|
| 0 | Nástroje uživatelského prostoru a knihovní vrstva | Základní verze `0.1.0`; čistý Blood CLI a jádrové moduly |
| 1 | Jádro uživatelského prostoru a prototypy blízké jádru | VFS, tabulka procesů, fakta hostitele, shell pipelines, simulace alokátoru/kruhu/plánovače/systémových volání |
| Bring-up jádra | Bootovatelné jádro x86-64 s procesy, pamětí a základy SMP | **Na `main` (nevydáno):** ring 3, systémová volání, COW fork, statický ELF64, hostovaný VFS, uvolňování stránek, start AP a TLB shootdown IPI |
| Kompatibilita s ABI Linux | Spouštět neupravené statické binárky Linux | Nezahájeno; přetrvávají mezery v rozhraní systémových volání a loaderu |

Úplné fáze, kritéria dokončení a blokátory jsou v [docs/ROADMAP.md](../../docs/ROADMAP.md). Aktuální priority jsou fronty běhu na CPU napájené LAPIC časovači, bohatší VFS/úložiště, podpora dynamického ELF a silnější kvóty/účtování.

## Omezení

**Mezery toolchainu (Blood 0.0.30)**

- Žádný freestanding/bare-metal cíl; Blood cílí na hostitelské platformy a linkuje runtime.
- Žádný inline assembler ani privilegované intrinsics pro tabulky deskriptorů, trapy, tabulky stránek nebo vstup `syscall`.
- Žádný volatilní/unsafe model surové paměti pro MMIO, tabulky stránek nebo struktury deskriptorů.
- Žádný runtime režim bez alokací; datové struktury jádra proto používají fondy pevné velikosti.
- Žádné surové ABI systémových volání ani vlastní kontrola vstupu/layoutu linkeru.

Tyto mezery jsou důvodem, proč jádro používá minimální hardwarovou hranici v assembleru/C (`boot/`) s explicitním seznamem FFI symbolů v `kernel/package.blood`; Blood zůstává vrstvou politiky jádra.

**Současné limity jádra**

- **SMP:** AP jsou online, dostávají vlastní ticky LAPIC časovače a obsluhují IPI pro TLB shootdown, ale fronta běhu a plánovač zůstávají jen na BSP; na AP neběží žádná uživatelská práce a fronty na CPU nejsou dosud implementovány.
- **ELF:** pouze statický `ET_EXEC` x86-64 — bez `PT_INTERP`, dynamického linkování, relokací a ASLR; `argv`/`envp` jsou omezeny na 4 položky × 32 bajtů.
- **Úložiště a VFS:** pouze volatilní paměť — bez blokového ovladače a perzistentního souborového systému. VFS shellu má 8 položek s cestami znalými adresářů, kvótou bajtů a účtováním; hostovaná tabulka uživatelských souborů je plochá (bez adresářů) a pevná na 12 × 8 KiB.
- **Paměť a kvóty:** pevné fondy (sloty, regiony, FD, stránky tabulek) se základními maskami oprávnění a kvótou bajtů VFS shellu; bez účtování bajtů na proces, demand pagingu a signálů.
- **Chyby:** uživatelské chyby zabijí proces; chyby jádra vyvolají panic a zastaví systém.
- **Heap jádra:** heap Blood není v jádře použitelný; struktury jádra používají statické fondy.
- **ABI Linux:** neimplementováno. Jádro používá vlastní čísla systémových volání 1–12; `syscallsim` jen simuluje dispatch tabulku s číslováním Linux.

Úplný registr mezer je v [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) a [docs/BUGS.md](../../docs/BUGS.md).

## Přispívání

Issues a pull requesty jsou vítány. Před otevřením PR:

1. Spusťte brány uživatelského prostoru (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Pro změny jádra spusťte check/lint jádra a boot test v QEMU, nebo potvrďte, že workflow `Kernel` projde.
3. Udržujte tvrzení vázaná na kód a testy; pokud Blood 0.0.30 něco neumí vyjádřit, zdokumentujte to v [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), místo abyste to obcházeli kopírovaným nebo vypůjčeným kódem.
4. Nepřidávejte kód zkopírovaný z jádra Linux nebo jiných projektů; Linux je studován pouze jako referrence jen pro čtení pro tvar rozhraní.

## Licence

MIT pro originální kód v tomto repozitáři — viz [LICENSE](../../LICENSE). Jádro Linux je studováno jako reference jen pro čtení o tom, jak je utvářena vrstva systémových volání; žádný zdrojový kód jádra zde není kopírován, portován ani redistribuován a licence jádra Linux se na tento kód nevztahuje.
