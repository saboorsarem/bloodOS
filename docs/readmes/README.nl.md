<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — een gefaseerd x86-64-besturingssysteemproject in Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Licentie: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **Een gefaseerd besturingssysteemproject geschreven in Blood.**<br>
  Een pure-Blood CLI en bibliotheeklaag in userspace, plus een opstartbare x86-64-kernelimage met ring 3-processen, COW-fork, een statische ELF64-loader, een in-memory VFS en SMP-bring-up.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="bloodOS-omslag — opstartbare x86-64-kernel, ring 3, COW-fork, statische ELF64, SMP-bring-up" width="100%">
</p>

## Taal

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <strong>Nederlands</strong> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Volg mij op X"></a>
</p>

> **Projectstatus: experimenteel (`0.1.0`, nog geen getagde release).** `main` bevat het actieve kernel-bring-up en de userspace-kern van fase 1. De kernel boot in QEMU en slaagt voor een gescripte CI-boottest, maar is **nog geen bruikbaar besturingssysteem**: de scheduler draait één run-queue op de BSP, opslag is vluchtig, de ELF-loader verwerkt alleen statische `ET_EXEC`-images en kernelfouten leiden tot panic. Zie [Beperkingen](#beperkingen) en [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Inhoud

- [Overzicht](#overzicht)
- [Huidige mogelijkheden](#huidige-mogelijkheden)
- [Snelstart](#snelstart)
- [Kernel-shell](#kernel-shell)
- [CLI-referentie](#cli-referentie)
- [Repository-indeling](#repository-indeling)
- [Tests en CI](#tests-en-ci)
- [Roadmap](#roadmap)
- [Beperkingen](#beperkingen)
- [Bijdragen](#bijdragen)
- [Licentie](#licentie)

## Overzicht

bloodOS is een poging een besturingssysteem te bouwen in [Blood](https://github.com/anomalyco/blood) 0.0.29 en daarbij expliciet te zijn over wat de toolchain wel en niet kan uitdrukken. De repository is in fasen georganiseerd, elk met een controleerbaar afsluitcriterium:

1. **Userspace-basis (`src/`)** — een werkende `bloodos` CLI, bibliotheekmodules en 48 VM-tests. Deze code is pure Blood, heeft geen externe afhankelijkheden en gebruikt geen FFI.
2. **Userspace-kern en prototypes (`src/`)** — een in-memory VFS, procestabel, host-feitenlaag, shell/pipeline-engine, plus testbare prototypes van kernelvormige datastructuren (first-fit allocator, ringbuffer, round-robin scheduler, syscall-dispatchtabel).
3. **Bring-up van een opstartbare kernel (`boot/`, `kernel/`, `user/`)** — een echte x86-64-kernelimage die in QEMU boot via een GRUB-multiboot-ISO. Het kernelbeleid — seriële shell, commandodispatch, in-memory VFS en threadbeslissingen — is Blood. De hardwaregrens (bootstub, descriptortabellen, exception-/timerstubs, contextwissel en runtime-shim) is bewust een minimum aan assembly/C omdat Blood 0.0.29 geen freestanding target, inline-assembly of vluchtige ruwe geheugentoegang heeft.

Het project scheidt twee dingen: de **userspace-CLI `bloodos`** is een gewoon hostproces en meldt `kernel none`; de **kernelimage** is een apart artefact dat uit `kernel/` en `boot/` wordt gebouwd.

## Huidige mogelijkheden

### Userspace (CLI `bloodos`)

- **Pure Blood, nul afhankelijkheden** — `blood pkg lock` meldt nul geverifieerde afhankelijkheden; geen C, Rust, TypeScript, Node of FFI in `src/`.
- **14 bibliotheekmodules** voor paden, argumentparsing, omgevingsaccess, bestandsbewerkingen, procesinformatie, versiemetadata, in-memory VFS, procestabellen, hostfeiten, shell-pipelines, allocator, ringbuffer, scheduler en syscall-dispatchsimulaties.
- **48 VM-tests** tegen Bloods deterministische in-memory-lagen, plus een shell-integratiesuite.
- **Gescripte pipelines** via `bloodos -c 'env | grep PATH | count'` of `bloodos shell`.

### Opstartbare x86-64-kernel

- **Boot en shell** — GRUB-multiboot-ISO → 32→64-bit long-mode-trampoline → Blood-kernelentry; COM1 seriële shell met commandodispatch in de kernel.
- **Timer en preemptieve scheduler** — PIT op 100 Hz op IDT-vector 32; round-robin planning elke 5 ticks tussen kerneltreads en ring 3-processen.
- **Exceptions en foutisolatie** — IDT-vectoren 0–31 printen vector, naam, foutcode en RIP (plus CR2 bij `#PF`) voordat ze stoppen; userspace-fouten doden het schuldige proces (`status 139`) en geven de besturing terug aan de shell.
- **Ring 3-processen** — per-proces pagetabellen met kernelmappings alleen voor supervisor, een toegewezen userspace-gebied op `0x40000000`, TSS-stackwissel, preemptieve userslots en capability-maskers per proces (`console`, `vfs`, `ticks`) met vaste quota.
- **Syscalls** — zowel `int 0x80` als `syscall`/`sysret` (met `swapgs` en GS-status per CPU): `write`, `exit`, `ticks`, `read`, `open` (inclusief `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **Copy-on-write-`fork`** — 4 KiB-pagetabellen boven een refcounted pool van 16 MiB; schrijven naar gedeelde pagina's veroorzaakt een trap en kopieert; pagetabellen en pagina's worden bij exit teruggewonnen (`churn 30`).
- **Statische ELF64-loader** — `exec` laadt `ET_EXEC`-images uit de gehoste VFS met `argc`, `argv` en `envp`; `user/init.S` wordt tijdens de build geassembleerd tot een echte statische `init.elf`.
- **In-memory VFS en user-FD's** — de VFS van de Blood-shell kent mappen (ouders worden gevalideerd bij aanmaken/schrijven), handhaaft een configureerbaar bytequotum (`vfs quota <bytes>`) en meldt gebruikte/capaciteitsbytes in `vfs list`; hij publiceert bestanden in een gehoste tabel (12 bestanden × 8 KiB) waarop user-`open`/`read`/`write`/`readdir`/`unlink` werken, en `vfs read`/`vfs list` van de shell zien door de gebruiker gemaakte bestanden.
- **SMP-bring-up** — ACPI MADT-parsing, x2APIC-inschakeling, INIT-SIPI-SIPI AP-start via `boot/ap_trampoline.S`, status per CPU en TLB-shootdown-IPI's (vector `0x81`); spinlocks beschermen de paginapool, pagetabelpool en gehoste VFS-tabel. AP's draaien eigen LAPIC-timers en houden onafhankelijke ticktellers per CPU bij, maar de scheduler-runqueue blijft op de BSP.
- **CI-geverifieerde boot** — de `Kernel`-workflow bouwt kernel en ISO, boot die in QEMU met `-smp 2` en controleert de gescripte sessie (ring 3-demo's, fork/exec/ELF, COW, FD-oppervlak, VFS-roundtrip, churn, SMP online/IPI's, panic-pad).

### Status in één oogopslag

| | |
|---|---|
| Versie | `0.1.0` (experimenteel; nog geen getagde release) |
| Userspace-CLI | Pure Blood 0.0.29, nul afhankelijkheden, 48 VM-tests |
| Kernelimage | Opstartbare x86-64 `kernel.elf` / GRUB-ISO; Blood-kernel + minimale bootgrens |
| Kernel-CI | Check, lint, build, ISO, gescripte QEMU-boot (`-smp 2`) |
| Licentie | MIT (alleen originele code — zie [Licentie](#licentie)) |

## Snelstart

### Vereisten

- **Blood 0.0.29** (vastgezet in `package.blood` en `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) voor native linking en kernel-assembly
- **Voor de kernelimage:** QEMU (`qemu-system-x86_64`) en voor de ISO `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Blood 0.0.29 installeren:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### De userspace-CLI bouwen en uitvoeren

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

`bloodos info` meldt de buildfase en stelt expliciet dat de userspace-CLI geen kernel is:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### De kernel bouwen en booten

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Verwachte eerste seriële uitvoer:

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

`scripts/run-qemu.sh` voert een gescripte sessie uit en faalt als niet alle verwachte markeringen verschijnen (ring 3 hello/fout/capability-controles, fork, exec, ELF-loader, `syscall`/`sysret`, waitpid, FD-bewerkingen, COW-fork, bidirectionele VFS, churn, SMP online/IPI's, kernel-panic).

## Kernel-shell

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="bloodOS-kernelshell in QEMU: help-uitvoer en de bloodOS>-prompt op COM1" width="100%">
</p>

<p align="center">
  <sub>QEMU seriële console — <code>help</code>-uitvoer en de <code>bloodOS&gt;</code>-prompt op COM1.</sub>
</p>

De kernel-shell leest regels van COM1. Voer `help` uit voor de volledige commandolijst.

| Commando | Beschrijving |
|---|---|
| `help` | Print de shell-commandolijst. |
| `status` | Kernel-bootstatus, timer, scheduler, CPU, usermode en VFS-samenvatting. |
| `ticks` | Print de PIT-timertickteller. |
| `ps` | Print de threadtabel: index, PID, soort, status, ticks, werk-teller, exitcode, capabilities, naam. |
| `spawn` / `kill N` | Start een kernel-werkerthread / beëindigt thread met index `N`. |
| `cpus` | Online-status per CPU, BSP-timerticks, AP-idle-lussen en TLB-shootdown-IPI-tellers. |
| `ls` | Toont de in-memory VFS. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Mappen maken, bestanden schrijven/lezen, in-memory VFS tonen en opgeslagen bytes begrenzen. |
| `run N` | Start userprogramma `N` in een eigen adresruimte (zie hieronder). |
| `churn N` | Maakt en ruimt `N` processen op om pagetabel-terugwinning te testen. |
| `echo X` | Print `X`. |
| `panic` | Triggert `#UD` en het kernel-panic-pad (gebruikt door de boottest). |
| `halt` | Stopt de kernel via het QEMU debug-exit-apparaat. |

### `run N`-demoprogramma's

| N | Demo | Wat het test |
|---|---|---|
| 0 | `hello` | Ring 3-entry, `write`-syscall, `exit`. |
| 1 | `fault` | Ongeldige opcode in ring 3 → `USERFAULT`, proces gedood, shell overleeft. |
| 2 | `spin` | Twee preemptieve ring 3-processen tellen timerticks op. |
| 3 | `file` | `open`/`read` op ingebouwde en in VFS gepubliceerde bestanden. |
| 4 | `nocap` | Capability-masker weigert `open`. |
| 5 | `peek` | User-leesactie op supervisor-only kernelgeheugen faalt (`CR2=0x100000`). |
| 6 | `read0` | Niet-blokkerende console-lezing geeft 0 bytes terug. |
| 7 | `fork` | Fork met gescheiden ouder/kind-takken. |
| 8 | `exec` | `exec` vervangt het procesimage door een ingebouwde blob. |
| 9 | `syscall`/`sysret` | `syscall`-instructiepad met GS-status per CPU. |
| 10 | `waitfork` | Ouder blokkeert in `wait` en ruimt de exitstatus van het kind op. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` op de gehoste VFS. |
| 12 | `loader` | Statische ELF64 `init.elf` geladen met `argv`/`envp`. |
| 13 | `cow` | Copy-on-write-`fork`: kind ziet `C`, ouder ziet nog steeds `A`. |

## CLI-referentie

`bloodos <commando> [args...]` draait als een gewoon proces op de host.

| Commando | Beschrijving |
|---|---|
| `bloodos version` | Print `bloodOS <version> (<stage>)`. |
| `bloodos info` | Procesoverzicht: versie, fase, toolchain, cwd, argv/env-aantallen, Unix-tijd, `kernel none`. |
| `bloodos env [name]` | Toont de omgeving als `NAME=value`-regels, of print één variabele (faalt met `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Voegt padsegmenten samen zonder dubbele scheidingstekens. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Paddecompositie. |
| `bloodos path normalize <value>` | Vouwt `.`, `..` en herhaalde scheidingstekens samen; stopt bij de root. |
| `bloodos stat <path>` | Print `size <n> bytes (<human>)` of `missing: <path>`. |
| `bloodos ls [path]` | Toont een map en markeert mappen met `/`. |
| `bloodos cat <path>` | Print een bestand. |
| `bloodos wc <path>` | Print `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Hostfeiten: OS, cwd, home, shell, tmpdir, env-aantal, PATH-items, Unix-tijd, `kernel none`. |
| `bloodos vfs demo` | In-memory VFS-demo: schrijven, lezen, tonen, verwijderen. |
| `bloodos proc demo` | Procestabel-demo: spawn, status, exit, opruimen. |
| `bloodos alloc-sim` | First-fit-allocatordemo: splitsen, vrijgeven, hergebruiken, samenvoegen. |
| `bloodos sched-sim [quantum] [work...]` | Round-robin-schedulersimulatie (standaard quantum 2, werklasten `7 4 5`). |
| `bloodos syscall-sim` | Syscall-dispatchsimulatie met Linux x86-64-nummers en errno-vormen. |
| `bloodos ring-sim` | Ringbuffer-demo met vaste capaciteit: vullen, overschrijven, gluren, legen. |
| `bloodos shell [script]` | Voert scriptregels met `\|`-pipelines uit; leest stdin als geen script is gegeven. |
| `bloodos grep <needle>` | Filtert gepipete invoerregels die `<needle>` bevatten. |
| `bloodos count` | Telt gepipete invoerregels. |
| `bloodos help` | Print gebruik, opties en voorbeelden. |

**Globale opties**

| Optie | Betekenis |
|---|---|
| `-h`, `--help` | Hulp tonen. |
| `-V`, `--version` | Versie tonen. |
| `-o`, `--output <file>` | Commando-uitvoer naar een bestand schrijven in plaats van stdout. |
| `-c`, `--command <script>` | Shell-scriptregels met pipelines uitvoeren, bijv. `bloodos -c 'env \| grep PATH \| count'`. |

> **Opmerking:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` en `proc demo` zijn userspace-prototypes/simulaties op gewoon geheugen. De echte scheduler, allocator en VFS zitten in de opstartbare kernelimage.

## Repository-indeling

```text
assets/                  Theme-aware logo lockups, icon set (SVG/PNG/favicon), PNG exports and 1280×640 cover
boot/
  boot.S                 Multiboot header, 32→64-bit trampoline, exception/timer/syscall stubs, context switch
  ap_trampoline.S        Application-processor startup trampoline (real → 32-bit → 64-bit)
  shim.c                 Freestanding hardware boundary: serial, IDT/PIC/PIT, paging, syscalls, SMP, panic
  linker.ld              Kernel link layout (1 MiB)
kernel/
  package.blood          Blood kernel package (bloodos.kernel, Blood 0.0.29, explicit FFI boundary symbols)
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
GAP_ANALYSIS.md          Capability gaps in Blood 0.0.29 and what remains blocked
CHANGELOG.md             Change history
```

## Tests en CI

**Userspace**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

De Linux-workflow (`.github/workflows/linux.yml`) voert alles hierboven uit, bouwt het native `bloodos`-binary en draait de integratiesuite op `ubuntu-latest`.

**Kernel**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

De kernel-workflow (`.github/workflows/kernel.yml`) controleert en lint het kernelpakket, bouwt `kernel.elf` en `bloodos.iso` en boot de ISO daarna in QEMU met `-smp 2`. Het bootscript controleert ring 3-uitvoer, capability-weigering, user-foutherstel, fork/exec, `syscall`/`sysret`, `wait`, het FD-oppervlak, ELF64-laden met `argv`/`envp`, COW-isolatie, bidirectionele VFS-zichtbaarheid, pagetabel-terugwinning (`churn 30`), beide CPU's online met AP-TLB-shootdown-IPI's en het uiteindelijke `#UD`-panic-pad.

## Roadmap

| Fase | Doel | Status |
|---|---|---|
| 0 | Userspace-hulpmiddelen en bibliotheeklaag | Basisversie `0.1.0`; pure-Blood CLI en kernmodules |
| 1 | Userspace-kern en kernelnabije prototypes | VFS, procestabel, hostfeiten, shell-pipelines, allocator-/ring-/scheduler-/syscall-simulaties |
| Kernel-bring-up | Opstartbare x86-64-kernel met processen, geheugen en SMP-basis | **Op `main` (niet uitgebracht):** ring 3, syscalls, COW-fork, statische ELF64, gehoste VFS, paginaterugwinning, AP-start en TLB-shootdown-IPI's |
| Linux-ABI-compatibiliteit | Ongewijzigde statische Linux-binaries draaien | Niet begonnen; gaten in syscall-oppervlak en loader blijven bestaan |

Volledige fasen, afsluitcriteria en blokkades staan in [docs/ROADMAP.md](../../docs/ROADMAP.md). De huidige prioriteiten zijn per-CPU run-queues gevoed door LAPIC-timers, rijkere VFS/opslag, dynamische ELF-ondersteuning en strengere quota/boekhouding.

## Beperkingen

**Toolchain-gaten (Blood 0.0.29)**

- Geen freestanding/bare-metal target; Blood richt zich op hostplatforms en linkt een runtime.
- Geen inline-assembly of geprivilegieerde intrinsics voor descriptortabellen, traps, pagetabellen of `syscall`-entry.
- Geen vluchtig/unsafe ruw-geheugenmodel voor MMIO, pagetabellen of descriptorstructuren.
- Geen runtime-modus zonder allocaties; kerneldatastructuren gebruiken daarom pools van vaste grootte.
- Geen ruwe syscall-ABI of eigen controle over entry/linker-layout.

Deze gaten zijn de reden dat de kernel een minimale assembly/C-hardwaregrens (`boot/`) gebruikt met een expliciete FFI-symbolenlijst in `kernel/package.blood`; Blood blijft de kernelbeleidslaag.

**Huidige kernelgrenzen**

- **SMP:** AP's zijn online, ontvangen eigen LAPIC-timerticks en bedienen TLB-shootdown-IPI's, maar de run-queue en scheduler blijven alleen op de BSP; er draait geen userwerk op AP's en per-CPU run-queues zijn nog niet geïmplementeerd.
- **ELF:** alleen statische `ET_EXEC` x86-64 — geen `PT_INTERP`, dynamische linking, relocaties of ASLR; `argv`/`envp` zijn beperkt tot 4 items × 32 bytes.
- **Opslag en VFS:** alleen vluchtig geheugen — geen blockdriver of persistent bestandssysteem. De shell-VFS houdt 8 items bij met mapbewuste paden, bytequotum en byteboekhouding; de gehoste userbestandstabel is vlak (geen mappen) en vast op 12 × 8 KiB.
- **Geheugen en quota:** vaste pools (slots, regio's, FD's, pagetabelpagina's) met eenvoudige capability-maskers en een bytequotum voor de shell-VFS; geen byteboekhouding per proces, demand paging of signalen.
- **Fouten:** userfouten doden het proces; kernelfouten leiden tot panic en stop.
- **Kernelheap:** de Blood-heap is niet bruikbaar in de kernel; kernelstructuren gebruiken statische pools.
- **Linux-ABI:** niet geïmplementeerd. De kernel gebruikt eigen syscallnummers 1–12; `syscallsim` simuleert alleen een dispatchtabel met Linux-nummering.

Het volledige gatendossier staat in [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) en [docs/BUGS.md](../../docs/BUGS.md).

## Bijdragen

Issues en pull requests zijn welkom. Voordat je een PR opent:

1. Draai de userspace-gates (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Draai voor kernelwijzigingen de kernel-check/lint en de QEMU-boottest, of bevestig dat de `Kernel`-workflow slaagt.
3. Houd beweringen gekoppeld aan code en tests; als Blood 0.0.29 iets niet kan uitdrukken, documenteer het in [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) in plaats van het te omzeilen met gekopieerde of geleende code.
4. Voeg geen code toe die uit de Linux-kernel of andere projecten is gekopieerd; Linux wordt alleen bestudeerd als read-only referentie voor de vorm van interfaces.

## Licentie

MIT voor de originele code in deze repository — zie [LICENSE](../../LICENSE). De Linux-kernel wordt bestudeerd als read-only referentie voor hoe een syscall-laag is vormgegeven; er wordt hier geen kernelbroncode gekopieerd, geport of herdistribueerd, en de licentie van de Linux-kernel strekt zich niet uit tot deze code.
