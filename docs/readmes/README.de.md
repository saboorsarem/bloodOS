<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — ein phasenweises x86-64-Betriebssystemprojekt in Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Lizenz: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  **Ein phasenweises Betriebssystemprojekt, geschrieben in Blood.**<br>
  Eine reine Blood-CLI und Bibliotheksschicht im Userspace sowie ein bootfähiges x86-64-Kernel-Image mit Ring-3-Prozessen, COW-Fork, einem statischen ELF64-Loader, einem In-Memory-VFS und SMP-Bring-up.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="bloodOS-Titelbild — bootfähiger x86-64-Kernel, Ring 3, COW-Fork, statisches ELF64, SMP-Bring-up" width="100%">
</p>

## Sprache

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <strong>Deutsch</strong> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Folge mir auf X"></a>
</p>

> **Projektstatus: experimentell (`0.1.0`, noch kein getaggtes Release).** `main` enthält das aktive Kernel-Bring-up und den Userspace-Kern der Phase 1. Der Kernel bootet in QEMU und besteht einen skriptgesteuerten Boot-Test in der CI, ist aber **noch kein nutzbares Betriebssystem**: Der Scheduler betreibt eine einzige Run-Queue auf dem BSP, der Speicher ist flüchtig, der ELF-Loader verarbeitet nur statische `ET_EXEC`-Images, und Kernel-Fehler führen zum Panic. Siehe [Einschränkungen](#einschränkungen) und [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Inhalt

- [Überblick](#überblick)
- [Aktuelle Fähigkeiten](#aktuelle-fähigkeiten)
- [Schnellstart](#schnellstart)
- [Kernel-Shell](#kernel-shell)
- [CLI-Referenz](#cli-referenz)
- [Repository-Struktur](#repository-struktur)
- [Tests und CI](#tests-und-ci)
- [Roadmap](#roadmap)
- [Einschränkungen](#einschränkungen)
- [Mitwirken](#mitwirken)
- [Lizenz](#lizenz)

## Überblick

bloodOS ist der Versuch, ein Betriebssystem in [Blood](https://github.com/anomalyco/blood) 0.0.30 zu bauen und dabei offen zu legen, was die Toolchain ausdrücken kann und was nicht. Das Repository ist in Phasen gegliedert, jede mit einem prüfbaren Abschlusskriterium:

1. **Userspace-Basis (`src/`)** — eine funktionierende `bloodos`-CLI, Bibliotheksmodule und 48 VM-Tests. Dieser Code ist reines Blood, hat keine externen Abhängigkeiten und nutzt kein FFI.
2. **Userspace-Kern und Prototypen (`src/`)** — ein In-Memory-VFS, eine Prozesstabelle, eine Host-Fakten-Schicht, eine Shell-/Pipeline-Engine sowie testbare Prototypen kernelartiger Datenstrukturen (First-Fit-Allocator, Ringpuffer, Round-Robin-Scheduler, Syscall-Dispatch-Tabelle).
3. **Bring-up eines bootfähigen Kernels (`boot/`, `kernel/`, `user/`)** — ein echtes x86-64-Kernel-Image, das unter QEMU über ein GRUB-Multiboot-ISO bootet. Die Kernel-Policy — serielle Shell, Befehls-Dispatch, In-Memory-VFS und Thread-Entscheidungen — ist Blood. Die Hardware-Grenze (Boot-Stub, Deskriptortabellen, Exception-/Timer-Stubs, Kontextwechsel und Runtime-Shim) besteht bewusst aus wenig Assembler/C, weil Blood 0.0.30 kein freestanding Target, kein Inline-Assembly und keinen volatilen Rohspeicherzugriff kennt.

Das Projekt trennt zwei Dinge: Die **Userspace-CLI `bloodos`** ist ein normaler Host-Prozess und meldet `kernel none`; das **Kernel-Image** ist ein separates Artefakt, das aus `kernel/` und `boot/` gebaut wird.

## Aktuelle Fähigkeiten

### Userspace (CLI `bloodos`)

- **Reines Blood, null Abhängigkeiten** — `blood pkg lock` meldet null verifizierte Abhängigkeiten; kein C, Rust, TypeScript, Node oder FFI in `src/`.
- **14 Bibliotheksmodule** für Pfade, Argumentparsing, Umgebungszugriff, Dateioperationen, Prozessinfo, Versionsmetadaten, In-Memory-VFS, Prozesstabellen, Host-Fakten, Shell-Pipelines, Allocator, Ringpuffer, Scheduler und Syscall-Dispatch-Simulationen.
- **48 VM-Tests** gegen Bloods deterministische In-Memory-Schichten sowie eine Shell-Integrationssuite.
- **Skript-Pipelines** über `bloodos -c 'env | grep PATH | count'` oder `bloodos shell`.

### Bootfähiger x86-64-Kernel

- **Boot und Shell** — GRUB-Multiboot-ISO → 32→64-Bit-Long-Mode-Trampolin → Blood-Kernel-Einstieg; COM1-Seriell-Shell mit Befehls-Dispatch im Kernel.
- **Timer und präemptiver Scheduler** — PIT mit 100 Hz auf IDT-Vektor 32; Round-Robin-Planung alle 5 Ticks über Kernel-Threads und Ring-3-Prozesse.
- **Exceptions und Fehlerisolation** — IDT-Vektoren 0–31 geben Vektor, Name, Fehlercode und RIP (plus CR2 bei `#PF`) aus, bevor sie anhalten; Usermode-Fehler beenden den schuldigen Prozess (`status 139`) und geben die Kontrolle an die Shell zurück.
- **Ring-3-Prozesse** — Seitentabellen pro Prozess mit ausschließlich für den Supervisor sichtbaren Kernel-Mappings, eine dedizierte User-Region bei `0x40000000`, TSS-Stackwechsel, präemptible User-Slots und Capability-Masken pro Prozess (`console`, `vfs`, `ticks`) mit festen Quoten.
- **Syscalls** — sowohl `int 0x80` als auch `syscall`/`sysret` (mit `swapgs` und GS-Zustand pro CPU): `write`, `exit`, `ticks`, `read`, `open` (inklusive `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **Copy-on-Write-`fork`** — 4-KiB-Seitentabellen über einen referenzgezählten 16-MiB-Seitenpool; Schreibzugriffe auf geteilte Seiten lösen einen Trap aus und kopieren; Seitentabellen und Seiten werden beim Exit zurückgewonnen (`churn 30`).
- **Statischer ELF64-Loader** — `exec` lädt `ET_EXEC`-Images aus dem gehosteten VFS mit `argc`, `argv` und `envp`; `user/init.S` wird zur Build-Zeit in ein echtes statisches `init.elf` assembliert.
- **In-Memory-VFS und User-FDs** — das VFS der Blood-Shell ist verzeichnisbewusst (Eltern werden beim Anlegen/Schreiben validiert), erzwingt eine konfigurierbare Byte-Quote (`vfs quota <bytes>`) und meldet belegte/Kapazitäts-Bytes in `vfs list`; es veröffentlicht Dateien in einer gehosteten Tabelle (12 Dateien × 8 KiB), auf der User-`open`/`read`/`write`/`readdir`/`unlink` arbeiten, und `vfs read`/`vfs list` der Shell sehen die vom User erstellten Dateien.
- **SMP-Bring-up** — ACPI-MADT-Parsing, x2APIC-Aktivierung, INIT-SIPI-SIPI-AP-Start über `boot/ap_trampoline.S`, Zustand pro CPU und TLB-Shootdown-IPIs (Vektor `0x81`); Spinlocks schützen den Seitenpool, den Seitentabellenpool und die gehostete VFS-Tabelle. APs betreiben eigene LAPIC-Timer und unabhängige Tick-Zähler pro CPU, die Scheduler-Run-Queue bleibt jedoch auf dem BSP.
- **CI-verifizierter Boot** — der Workflow `Kernel` baut Kernel und ISO, bootet ihn in QEMU mit `-smp 2` und prüft die skriptgesteuerte Sitzung (Ring-3-Demos, Fork/Exec/ELF, COW, FD-Oberfläche, VFS-Roundtrip, Churn, SMP online/IPIs, Panic-Pfad).

### Status auf einen Blick

| | |
|---|---|
| Version | `0.1.0` (experimentell; noch kein getaggtes Release) |
| Userspace-CLI | Reines Blood 0.0.30, null Abhängigkeiten, 48 VM-Tests |
| Kernel-Image | Bootfähiges x86-64-`kernel.elf` / GRUB-ISO; Blood-Kernel + minimale Boot-Grenze |
| Kernel-CI | Check, Lint, Build, ISO, skriptgesteuerter QEMU-Boot (`-smp 2`) |
| Lizenz | MIT (nur Originalcode — siehe [Lizenz](#lizenz)) |

## Schnellstart

### Voraussetzungen

- **Blood 0.0.30** (fixiert in `package.blood` und `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) für natives Linken und Kernel-Assemblierung
- **Für das Kernel-Image:** QEMU (`qemu-system-x86_64`) und für das ISO `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Blood 0.0.30 installieren:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### Userspace-CLI bauen und ausführen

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

`bloodos info` meldet die Build-Phase und stellt ausdrücklich klar, dass die Userspace-CLI kein Kernel ist:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Kernel bauen und booten

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Erwartete erste serielle Ausgabe:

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

`scripts/run-qemu.sh` führt eine skriptgesteuerte Sitzung aus und schlägt fehl, wenn nicht alle erwarteten Marker erscheinen (Ring-3-Hello/Fehler/Capability-Prüfungen, Fork, Exec, ELF-Loader, `syscall`/`sysret`, waitpid, FD-Operationen, COW-Fork, bidirektionales VFS, Churn, SMP online/IPIs, Kernel-Panic).

## Kernel-Shell

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="bloodOS-Kernel-Shell in QEMU: help-Ausgabe und die bloodOS>-Eingabeaufforderung auf COM1" width="100%">
</p>

<p align="center">
  <sub>QEMU-Serienkonsole — <code>help</code>-Ausgabe und die <code>bloodOS&gt;</code>-Eingabeaufforderung auf COM1.</sub>
</p>

Die Kernel-Shell liest Zeilen von COM1. `help` zeigt die vollständige Befehlsliste.

| Befehl | Beschreibung |
|---|---|
| `help` | Gibt die Befehlsliste der Shell aus. |
| `status` | Kernel-Bootzustand, Timer, Scheduler, CPU, Usermode und VFS-Zusammenfassung. |
| `ticks` | Gibt den PIT-Timer-Tickzähler aus. |
| `ps` | Gibt die Thread-Tabelle aus: Index, PID, Art, Zustand, Ticks, Arbeitszähler, Exit-Code, Capabilities, Name. |
| `spawn` / `kill N` | Startet einen Kernel-Worker-Thread / beendet Thread-Index `N`. |
| `cpus` | Online-Zustand pro CPU, BSP-Timer-Ticks, AP-Idle-Schleifen und TLB-Shootdown-IPI-Zähler. |
| `ls` | Listet das In-Memory-VFS. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Verzeichnisse anlegen, Dateien schreiben/lesen, In-Memory-VFS auflisten und gespeicherte Bytes begrenzen. |
| `run N` | Startet User-Programm `N` in eigenem Adressraum (siehe unten). |
| `churn N` | Startet und erntet `N` Prozesse, um die Seitentabellen-Rückgewinnung zu belasten. |
| `echo X` | Gibt `X` aus. |
| `panic` | Löst `#UD` und den Kernel-Panic-Pfad aus (vom Boot-Test genutzt). |
| `halt` | Stoppt den Kernel über das QEMU-Debug-Exit-Gerät. |

### `run N`-Demoprogramme

| N | Demo | Was es testet |
|---|---|---|
| 0 | `hello` | Ring-3-Einstieg, `write`-Syscall, `exit`. |
| 1 | `fault` | Ungültiger Opcode in Ring 3 → `USERFAULT`, Prozess beendet, Shell überlebt. |
| 2 | `spin` | Zwei präemptible Ring-3-Prozesse sammeln Timer-Ticks. |
| 3 | `file` | `open`/`read` auf eingebauten und im VFS veröffentlichten Dateien. |
| 4 | `nocap` | Capability-Maske verweigert `open`. |
| 5 | `peek` | User-Lesezugriff auf Supervisor-only-Kernelspeicher schlägt fehl (`CR2=0x100000`). |
| 6 | `read0` | Nicht blockierendes Konsolen-Lesen liefert 0 Bytes. |
| 7 | `fork` | Fork mit getrennten Eltern-/Kind-Zweigen. |
| 8 | `exec` | `exec` ersetzt das Prozess-Image durch einen eingebauten Blob. |
| 9 | `syscall`/`sysret` | `syscall`-Befehlspfad mit GS-Zustand pro CPU. |
| 10 | `waitfork` | Elternprozess blockiert in `wait` und erntet den Exit-Status des Kindes. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` auf dem gehosteten VFS. |
| 12 | `loader` | Statisches ELF64-`init.elf`, geladen mit `argv`/`envp`. |
| 13 | `cow` | Copy-on-Write-`fork`: Kind sieht `C`, Elternprozess weiterhin `A`. |

## CLI-Referenz

`bloodos <Befehl> [args...]` läuft als normaler Prozess auf dem Host.

| Befehl | Beschreibung |
|---|---|
| `bloodos version` | Gibt `bloodOS <version> (<stage>)` aus. |
| `bloodos info` | Prozessübersicht: Version, Phase, Toolchain, cwd, argv/env-Anzahl, Unix-Zeit, `kernel none`. |
| `bloodos env [name]` | Listet die Umgebung als `NAME=value`-Zeilen oder gibt eine Variable aus (schlägt fehl mit `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Fügt Pfadsegmente ohne doppelte Trennzeichen zusammen. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Pfadzerlegung. |
| `bloodos path normalize <value>` | Kollabiert `.`, `..` und doppelte Trennzeichen; stoppt an der Wurzel. |
| `bloodos stat <path>` | Gibt `size <n> bytes (<human>)` oder `missing: <path>` aus. |
| `bloodos ls [path]` | Listet ein Verzeichnis und markiert Verzeichnisse mit `/`. |
| `bloodos cat <path>` | Gibt eine Datei aus. |
| `bloodos wc <path>` | Gibt `<lines> <words> <bytes> <name>` aus. |
| `bloodos sysinfo` | Host-Fakten: OS, cwd, Home, Shell, tmpdir, Env-Anzahl, PATH-Einträge, Unix-Zeit, `kernel none`. |
| `bloodos vfs demo` | In-Memory-VFS-Demo: schreiben, lesen, auflisten, entfernen. |
| `bloodos proc demo` | Prozesstabellen-Demo: starten, Zustand, Exit, ernten. |
| `bloodos alloc-sim` | First-Fit-Allocator-Demo: teilen, freigeben, wiederverwenden, zusammenführen. |
| `bloodos sched-sim [quantum] [work...]` | Round-Robin-Scheduler-Simulation (Standard-Quantum 2, Lasten `7 4 5`). |
| `bloodos syscall-sim` | Syscall-Dispatch-Simulation mit Linux-x86-64-Nummern und Errno-Formen. |
| `bloodos ring-sim` | Ringpuffer-Demo fester Kapazität: füllen, überschreiben, spähen, leeren. |
| `bloodos shell [script]` | Führt Skriptzeilen mit `\|`-Pipelines aus; liest stdin, wenn kein Skript angegeben ist. |
| `bloodos grep <needle>` | Filtert gepipte Eingabezeilen, die `<needle>` enthalten. |
| `bloodos count` | Zählt gepipte Eingabezeilen. |
| `bloodos help` | Gibt Nutzung, Optionen und Beispiele aus. |

**Globale Optionen**

| Option | Bedeutung |
|---|---|
| `-h`, `--help` | Hilfe anzeigen. |
| `-V`, `--version` | Version anzeigen. |
| `-o`, `--output <file>` | Befehlsausgabe in eine Datei statt nach stdout schreiben. |
| `-c`, `--command <script>` | Shell-Skriptzeilen mit Pipelines ausführen, z. B. `bloodos -c 'env \| grep PATH \| count'`. |

> **Hinweis:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` und `proc demo` sind Userspace-Prototypen/-Simulationen über gewöhnlichem Speicher. Der echte Scheduler, Allocator und VFS sind die im bootfähigen Kernel-Image.

## Repository-Struktur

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

## Tests und CI

**Userspace**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Der Linux-Workflow (`.github/workflows/linux.yml`) führt alles oben aus, baut das native `bloodos`-Binary und startet die Integrationssuite auf `ubuntu-latest`.

**Kernel**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

Der Kernel-Workflow (`.github/workflows/kernel.yml`) prüft und lintet das Kernel-Paket, baut `kernel.elf` und `bloodos.iso` und bootet das ISO dann in QEMU mit `-smp 2`. Das Boot-Skript prüft Ring-3-Ausgabe, Capability-Verweigerung, User-Fehlerwiederherstellung, Fork/Exec, `syscall`/`sysret`, `wait`, die FD-Oberfläche, ELF64-Laden mit `argv`/`envp`, COW-Isolation, bidirektionale VFS-Sichtbarkeit, Seitentabellen-Rückgewinnung (`churn 30`), beide CPUs online mit AP-TLB-Shootdown-IPIs und den abschließenden `#UD`-Panic-Pfad.

## Roadmap

| Phase | Ziel | Stand |
|---|---|---|
| 0 | Userspace-Werkzeuge und Bibliotheksschicht | Basisversion `0.1.0`; reine Blood-CLI und Kernmodule |
| 1 | Userspace-Kern und kernelnahe Prototypen | VFS, Prozesstabelle, Host-Fakten, Shell-Pipelines, Allocator-/Ring-/Scheduler-/Syscall-Simulationen |
| Kernel-Bring-up | Bootfähiger x86-64-Kernel mit Prozessen, Speicher und SMP-Grundlagen | **Auf `main` (unveröffentlicht):** Ring 3, Syscalls, COW-Fork, statisches ELF64, gehostetes VFS, Seiten-Rückgewinnung, AP-Start und TLB-Shootdown-IPIs |
| Linux-ABI-Kompatibilität | Unveränderte statische Linux-Binaries ausführen | Nicht begonnen; Lücken bei Syscall-Oberfläche und Loader bestehen weiter |

Vollständige Phasen, Abschlusskriterien und Blocker stehen in [docs/ROADMAP.md](../../docs/ROADMAP.md). Aktuelle Prioritäten sind Per-CPU-Run-Queues mit LAPIC-Timern, reicheres VFS/Storage, dynamisches ELF und strengere Quoten/Buchführung.

## Einschränkungen

**Toolchain-Lücken (Blood 0.0.30)**

- Kein freestanding/Bare-Metal-Target; Blood zielt auf Host-Plattformen und linkt eine Runtime.
- Kein Inline-Assembly oder privilegierte Intrinsics für Deskriptortabellen, Traps, Seitentabellen oder `syscall`-Einstieg.
- Kein volatiles/unsicheres Rohspeichermodell für MMIO, Seitentabellen oder Deskriptorstrukturen.
- Kein allokationsfreier Runtime-Modus; Kernel-Datenstrukturen nutzen daher Pools fester Größe.
- Keine rohe Syscall-ABI und keine eigene Kontrolle über Einstieg/Linker-Layout.

Diese Lücken sind der Grund, warum der Kernel eine minimale Assembler-/C-Hardware-Grenze (`boot/`) mit expliziter FFI-Symbol Liste in `kernel/package.blood` verwendet; Blood bleibt die Kernel-Policy-Schicht.

**Heutige Kernel-Grenzen**

- **SMP:** APs sind online, erhalten eigene LAPIC-Timer-Ticks und bedienen TLB-Shootdown-IPIs, aber Run-Queue und Scheduler liegen weiterhin nur auf dem BSP; auf APs läuft keine User-Arbeit, und Per-CPU-Run-Queues sind noch nicht implementiert.
- **ELF:** nur statisches `ET_EXEC` für x86-64 — kein `PT_INTERP`, dynamisches Linken, Relokationen oder ASLR; `argv`/`envp` sind auf 4 Einträge × 32 Bytes begrenzt.
- **Storage und VFS:** nur flüchtiger Speicher — kein Blocktreiber oder persistentes Dateisystem. Das Shell-VFS hält 8 Einträge mit verzeichnisbewussten Pfaden, Byte-Quote und Byte-Buchführung; die gehostete User-Dateitabelle ist flach (keine Verzeichnisse) und auf 12 × 8 KiB festgelegt.
- **Speicher und Quoten:** feste Pools (Slots, Regionen, FDs, Seitentabellen-Seiten) mit einfachen Capability-Masken und einer Byte-Quote im Shell-VFS; keine Byte-Buchführung pro Prozess, kein Demand Paging, keine Signale.
- **Fehler:** User-Fehler beenden den Prozess; Kernel-Fehler führen zu Panic und Halt.
- **Kernel-Heap:** Bloods Heap ist im Kernel nicht nutzbar; Kernel-Strukturen nutzen statische Pools.
- **Linux-ABI:** nicht implementiert. Der Kernel nutzt eigene Syscall-Nummern 1–12; `syscallsim` simuliert nur eine Dispatch-Tabelle mit Linux-Nummern.

Die vollständige Lückenliste steht in [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) und [docs/BUGS.md](../../docs/BUGS.md).

## Mitwirken

Issues und Pull Requests sind willkommen. Vor dem Öffnen eines PRs:

1. Die Userspace-Gates ausführen (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Bei Kernel-Änderungen Check/Lint des Kernels und den QEMU-Boot-Test ausführen oder bestätigen, dass der Workflow `Kernel` besteht.
3. Aussagen an Code und Tests binden; wenn Blood 0.0.30 etwas nicht ausdrücken kann, in [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) dokumentieren, statt es mit kopiertem oder geliehenem Code zu umgehen.
4. Keinen Code aus dem Linux-Kernel oder anderen Projekten kopieren; Linux wird nur als reine Lese-Referenz für die Form von Schnittstellen studiert.

## Lizenz

MIT für den Originalcode in diesem Repository — siehe [LICENSE](../../LICENSE). Der Linux-Kernel wird als reine Lese-Referenz studiert, um die Gestalt einer Syscall-Schicht zu verstehen; kein Kernel-Quellcode wird hier kopiert, portiert oder weiterverbreitet, und die Lizenz des Linux-Kernels erstreckt sich nicht auf diesen Code.
