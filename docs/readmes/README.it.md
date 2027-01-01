<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — un progetto di sistema operativo x86-64 a fasi scritto in Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Licenza: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  **Un progetto di sistema operativo a fasi scritto in Blood.**<br>
  Una CLI e uno strato di librerie in spazio utente in Blood puro, più un'immagine del kernel x86-64 avviabile con processi in ring 3, fork COW, un loader ELF64 statico, un VFS in memoria e bring-up SMP.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="Copertina di bloodOS — kernel x86-64 avviabile, ring 3, fork COW, ELF64 statico, bring-up SMP" width="100%">
</p>

## Lingua

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <strong>Italiano</strong> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Seguimi su X"></a>
</p>

> **Stato del progetto: sperimentale (`0.1.0`, nessuna release etichettata).** `main` contiene il bring-up attivo del kernel e il nucleo userspace della Fase 1. Il kernel si avvia in QEMU e supera un test di avvio con script in CI, ma **non è ancora un sistema operativo utilizzabile**: lo scheduler esegue una sola coda sul BSP, lo storage è volatile, il loader ELF gestisce solo immagini statiche `ET_EXEC` e i fault del kernel vanno in panic. Vedi [Limitazioni](#limitazioni) e [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Indice

- [Panoramica](#panoramica)
- [Capacità attuali](#capacità-attuali)
- [Avvio rapido](#avvio-rapido)
- [Shell del kernel](#shell-del-kernel)
- [Riferimento CLI](#riferimento-cli)
- [Struttura del repository](#struttura-del-repository)
- [Test e CI](#test-e-ci)
- [Roadmap](#roadmap)
- [Limitazioni](#limitazioni)
- [Contribuire](#contribuire)
- [Licenza](#licenza)

## Panoramica

bloodOS è un tentativo di costruire un sistema operativo in [Blood](https://github.com/anomalyco/blood) 0.0.30 dichiarando esplicitamente cosa la toolchain può e non può esprimere. Il repository è organizzato in fasi, ciascuna con un criterio di uscita verificabile:

1. **Base userspace (`src/`)** — una CLI `bloodos` funzionante, moduli di libreria e 48 test VM. Il codice è Blood puro, senza dipendenze esterne e senza FFI.
2. **Nucleo userspace e prototipi (`src/`)** — un VFS in memoria, una tabella dei processi, uno strato di fatti dell'host, un motore shell/pipeline, più prototipi testabili di strutture dati di forma kernel (allocatore first-fit, ring buffer, scheduler round-robin, tabella di dispatch delle system call).
3. **Bring-up di un kernel avviabile (`boot/`, `kernel/`, `user/`)** — una vera immagine kernel x86-64 che si avvia in QEMU tramite un ISO multiboot GRUB. La politica del kernel — shell seriale, dispatch dei comandi, VFS in memoria e decisioni sui thread — è Blood. Il confine hardware (stub di avvio, tabelle dei descrittori, stub di eccezioni/timer, context switch e shim di runtime) è deliberatamente un minimo di assembly/C perché Blood 0.0.30 non ha target freestanding, assembly inline né accesso volatile alla memoria grezza.

Il progetto tiene separate due cose: la **CLI `bloodos` userspace** è un normale processo host e riporta `kernel none`; l'**immagine del kernel** è un artefatto separato costruito da `kernel/` e `boot/`.

## Capacità attuali

### Userspace (CLI `bloodos`)

- **Blood puro, zero dipendenze** — `blood pkg lock` riporta zero dipendenze verificate; niente C, Rust, TypeScript, Node o FFI in `src/`.
- **14 moduli di libreria** per percorsi, parsing degli argomenti, accesso all'ambiente, operazioni su file, informazioni di processo, metadati di versione, VFS in memoria, tabelle dei processi, fatti dell'host, pipeline shell, allocatore, ring buffer, scheduler e simulazioni di dispatch delle system call.
- **48 test VM** eseguiti sugli strati deterministici in memoria di Blood, più una suite di integrazione shell.
- **Pipeline con script** tramite `bloodos -c 'env | grep PATH | count'` o `bloodos shell`.

### Kernel x86-64 avviabile

- **Avvio e shell** — ISO multiboot GRUB → trampolino 32→64 bit in long mode → ingresso del kernel Blood; shell seriale COM1 con dispatch dei comandi nel kernel.
- **Timer e scheduler preemptive** — PIT a 100 Hz sul vettore IDT 32; scheduling round-robin ogni 5 tick tra thread del kernel e processi in ring 3.
- **Eccezioni e isolamento dei fault** — i vettori IDT 0–31 stampano vettore, nome, codice d'errore e RIP (più CR2 per `#PF`) prima di fermarsi; i fault in modalità utente uccidono il processo colpevole (`status 139`) e restituiscono il controllo alla shell.
- **Processi in ring 3** — tabelle delle pagine per processo con mapping kernel solo supervisore, una regione utente dedicata a `0x40000000`, cambio di stack via TSS, slot utente preemptibili e maschere di capability per processo (`console`, `vfs`, `ticks`) con quote fisse.
- **System call** — sia `int 0x80` sia `syscall`/`sysret` (con `swapgs` e stato GS per CPU): `write`, `exit`, `ticks`, `read`, `open` (incluso `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **`fork` copy-on-write** — tabelle delle pagine da 4 KiB su un pool di 16 MiB con conteggio dei riferimenti; le scritture sulle pagine condivise generano un trap e copiano; tabelle e pagine vengono recuperate all'uscita (`churn 30`).
- **Loader ELF64 statico** — `exec` carica immagini `ET_EXEC` dal VFS ospitato con `argc`, `argv` e `envp`; `user/init.S` viene assemblato in un vero `init.elf` statico in fase di build.
- **VFS in memoria e FD utente** — il VFS della shell Blood è consapevole delle directory (i genitori vengono validati in creazione/scrittura), applica una quota di byte configurabile (`vfs quota <bytes>`) e riporta byte usati/capacità in `vfs list`; pubblica i file in una tabella ospitata (12 file × 8 KiB) su cui operano `open`/`read`/`write`/`readdir`/`unlink` utente, e `vfs read`/`vfs list` della shell vedono i file creati dall'utente.
- **Bring-up SMP** — parsing ACPI MADT, abilitazione x2APIC, avvio degli AP via INIT-SIPI-SIPI con `boot/ap_trampoline.S`, stato per CPU e IPI di TLB shootdown (vettore `0x81`); gli spinlock proteggono il pool di pagine, il pool di tabelle delle pagine e la tabella VFS ospitata. Gli AP eseguono i propri timer LAPIC e mantengono contatori di tick indipendenti per CPU, ma la coda dello scheduler resta sul BSP.
- **Avvio verificato in CI** — il workflow `Kernel` costruisce kernel e ISO, lo avvia in QEMU con `-smp 2` e verifica la sessione con script (demo ring 3, fork/exec/ELF, COW, superficie FD, andata e ritorno VFS, churn, SMP online/IPI, percorso di panic).

### Stato in breve

| | |
|---|---|
| Versione | `0.1.0` (sperimentale; nessuna release etichettata) |
| CLI userspace | Blood puro 0.0.30, zero dipendenze, 48 test VM |
| Immagine kernel | `kernel.elf` x86-64 avviabile / ISO GRUB; kernel Blood + confine di avvio minimo |
| CI kernel | Check, lint, build, ISO, avvio QEMU con script (`-smp 2`) |
| Licenza | MIT (solo codice originale — vedi [Licenza](#licenza)) |

## Avvio rapido

### Prerequisiti

- **Blood 0.0.30** (fissato in `package.blood` e `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) per il linking nativo e l'assembly del kernel
- **Per l'immagine kernel:** QEMU (`qemu-system-x86_64`) e, per l'ISO, `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Installare Blood 0.0.30:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### Compilare ed eseguire la CLI userspace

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

`bloodos info` riporta la fase di build e dichiara esplicitamente che la CLI userspace non è un kernel:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Compilare e avviare il kernel

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Output seriale iniziale atteso:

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

`scripts/run-qemu.sh` esegue una sessione con script e fallisce se non compaiono tutti i marcatori attesi (controlli ring 3 hello/fault/capability, fork, exec, loader ELF, `syscall`/`sysret`, waitpid, operazioni FD, fork COW, VFS bidirezionale, churn, SMP online/IPI, panic del kernel).

## Shell del kernel

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="Shell del kernel bloodOS in QEMU: output di help e prompt bloodOS> su COM1" width="100%">
</p>

<p align="center">
  <sub>Console seriale QEMU — output di <code>help</code> e prompt <code>bloodOS&gt;</code> su COM1.</sub>
</p>

La shell del kernel legge righe da COM1. Eseguire `help` per l'elenco completo dei comandi.

| Comando | Descrizione |
|---|---|
| `help` | Stampa l'elenco dei comandi della shell. |
| `status` | Stato di avvio del kernel, timer, scheduler, CPU, modalità utente e riepilogo VFS. |
| `ticks` | Stampa il contatore di tick del timer PIT. |
| `ps` | Stampa la tabella dei thread: indice, PID, tipo, stato, tick, contatore di lavoro, codice di uscita, capability, nome. |
| `spawn` / `kill N` | Avvia un thread lavoratore del kernel / termina il thread con indice `N`. |
| `cpus` | Stato online per CPU, tick del timer BSP, cicli di idle degli AP e conteggi IPI di TLB shootdown. |
| `ls` | Elenca il VFS in memoria. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Crea directory, scrive/legge file, elenca il VFS in memoria e limita i byte memorizzati. |
| `run N` | Avvia il programma utente `N` nel proprio spazio di indirizzi (vedi sotto). |
| `churn N` | Crea e raccoglie `N` processi per esercitare il recupero delle tabelle delle pagine. |
| `echo X` | Stampa `X`. |
| `panic` | Attiva `#UD` e il percorso di panic del kernel (usato dal test di avvio). |
| `halt` | Ferma il kernel tramite il dispositivo debug-exit di QEMU. |

### Programmi demo `run N`

| N | Demo | Cosa esercita |
|---|---|---|
| 0 | `hello` | Ingresso ring 3, system call `write`, `exit`. |
| 1 | `fault` | Opcode non valido in ring 3 → `USERFAULT`, processo ucciso, la shell sopravvive. |
| 2 | `spin` | Due processi preemptibili in ring 3 accumulano tick del timer. |
| 3 | `file` | `open`/`read` su file integrati e pubblicati nel VFS. |
| 4 | `nocap` | La maschera di capability nega `open`. |
| 5 | `peek` | Lettura utente di memoria kernel solo supervisore → fault (`CR2=0x100000`). |
| 6 | `read0` | Lettura console non bloccante restituisce 0 byte. |
| 7 | `fork` | Fork con rami separati padre/figlio. |
| 8 | `exec` | `exec` sostituisce l'immagine del processo con un blob integrato. |
| 9 | `syscall`/`sysret` | Percorso dell'istruzione `syscall` con stato GS per CPU. |
| 10 | `waitfork` | Il padre si blocca in `wait` e raccoglie lo stato di uscita del figlio. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` sul VFS ospitato. |
| 12 | `loader` | `init.elf` ELF64 statico caricato con `argv`/`envp`. |
| 13 | `cow` | `fork` copy-on-write: il figlio vede `C`, il padre vede ancora `A`. |

## Riferimento CLI

`bloodos <comando> [args...]` viene eseguito come processo normale sull'host.

| Comando | Descrizione |
|---|---|
| `bloodos version` | Stampa `bloodOS <version> (<stage>)`. |
| `bloodos info` | Riepilogo del processo: versione, fase, toolchain, cwd, conteggi argv/env, ora Unix, `kernel none`. |
| `bloodos env [name]` | Elenca l'ambiente come righe `NAME=value`, o stampa una variabile (fallisce con `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Unisce segmenti di percorso senza separatori doppi. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Scomposizione del percorso. |
| `bloodos path normalize <value>` | Riduce `.`, `..` e separatori ripetuti; si ferma alla radice. |
| `bloodos stat <path>` | Stampa `size <n> bytes (<human>)` o `missing: <path>`. |
| `bloodos ls [path]` | Elenca una directory, marcando le directory con `/`. |
| `bloodos cat <path>` | Stampa un file. |
| `bloodos wc <path>` | Stampa `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Fatti dell'host: OS, cwd, home, shell, tmpdir, conteggio env, voci PATH, ora Unix, `kernel none`. |
| `bloodos vfs demo` | Demo del VFS in memoria: scrivi, leggi, elenca, rimuovi. |
| `bloodos proc demo` | Demo della tabella dei processi: spawn, stato, uscita, raccolta. |
| `bloodos alloc-sim` | Demo dell'allocatore first-fit: split, free, riuso, coalescing. |
| `bloodos sched-sim [quantum] [work...]` | Simulazione dello scheduler round-robin (quantum predefinito 2, carichi `7 4 5`). |
| `bloodos syscall-sim` | Simulazione del dispatch delle system call con numeri Linux x86-64 e forme di errno. |
| `bloodos ring-sim` | Demo di ring buffer a capacità fissa: riempi, sovrascrivi, sbircia, svuota. |
| `bloodos shell [script]` | Esegue righe di script con pipeline `\|`; legge stdin se non è dato uno script. |
| `bloodos grep <needle>` | Filtra le righe di input in pipe che contengono `<needle>`. |
| `bloodos count` | Conta le righe di input in pipe. |
| `bloodos help` | Stampa uso, opzioni ed esempi. |

**Opzioni globali**

| Opzione | Significato |
|---|---|
| `-h`, `--help` | Mostra l'aiuto. |
| `-V`, `--version` | Mostra la versione. |
| `-o`, `--output <file>` | Scrive l'output del comando su file invece che su stdout. |
| `-c`, `--command <script>` | Esegue righe di script shell con pipeline, es. `bloodos -c 'env \| grep PATH \| count'`. |

> **Nota:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` e `proc demo` sono prototipi/simulazioni userspace su memoria ordinaria. Lo scheduler, l'allocatore e il VFS reali sono quelli dentro l'immagine kernel avviabile.

## Struttura del repository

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

## Test e CI

**Userspace**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Il workflow Linux (`.github/workflows/linux.yml`) esegue tutto quanto sopra, compila il binario nativo `bloodos` e lancia la suite di integrazione su `ubuntu-latest`.

**Kernel**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

Il workflow del kernel (`.github/workflows/kernel.yml`) controlla e fa il lint del pacchetto kernel, compila `kernel.elf` e `bloodos.iso`, poi avvia l'ISO in QEMU con `-smp 2`. Lo script di avvio verifica l'output ring 3, il rifiuto delle capability, il recupero dai fault utente, fork/exec, `syscall`/`sysret`, `wait`, la superficie FD, il caricamento ELF64 con `argv`/`envp`, l'isolamento COW, la visibilità bidirezionale del VFS, il recupero delle tabelle delle pagine (`churn 30`), entrambe le CPU online con IPI di TLB shootdown degli AP e il percorso finale di panic `#UD`.

## Roadmap

| Fase | Obiettivo | Stato |
|---|---|---|
| 0 | Utility userspace e strato di libreria | Versione base `0.1.0`; CLI Blood puro e moduli core |
| 1 | Nucleo userspace e prototipi adiacenti al kernel | VFS, tabella dei processi, fatti dell'host, pipeline shell, simulazioni allocatore/ring/scheduler/system call |
| Bring-up del kernel | Kernel x86-64 avviabile con processi, memoria e basi SMP | **Su `main` (non rilasciato):** ring 3, system call, fork COW, ELF64 statico, VFS ospitato, recupero pagine, avvio AP e IPI di TLB shootdown |
| Compatibilità ABI Linux | Eseguire binari Linux statici non modificati | Non iniziato; restano lacune nella superficie delle system call e nel loader |

Fasi complete, criteri di uscita e blocchi sono in [docs/ROADMAP.md](../../docs/ROADMAP.md). Le priorità attuali sono code di esecuzione per CPU alimentate da timer LAPIC, VFS/storage più ricchi, supporto ELF dinamico e quote/contabilità più solide.

## Limitazioni

**Lacune della toolchain (Blood 0.0.30)**

- Nessun target freestanding/bare-metal; Blood punta a piattaforme host e collega un runtime.
- Nessun assembly inline o intrinsic privilegiato per tabelle dei descrittori, trap, tabelle delle pagine o ingresso `syscall`.
- Nessun modello di memoria grezza volatile/unsafe per MMIO, tabelle delle pagine o strutture dei descrittori.
- Nessuna modalità runtime senza allocazioni; per questo le strutture dati del kernel usano pool a dimensione fissa.
- Nessuna ABI raw delle system call o controllo personalizzato di ingresso/layout del linker.

Queste lacune sono il motivo per cui il kernel usa un confine hardware minimo in assembly/C (`boot/`) con un elenco esplicito di simboli FFI in `kernel/package.blood`; Blood resta lo strato di politica del kernel.

**Limiti attuali del kernel**

- **SMP:** gli AP sono online, ricevono i propri tick del timer LAPIC e servono IPI di TLB shootdown, ma la coda di esecuzione e lo scheduler restano solo sul BSP; nessun lavoro utente gira sugli AP e le code per CPU non sono ancora implementate.
- **ELF:** solo `ET_EXEC` statico x86-64 — niente `PT_INTERP`, linking dinamico, rilocazioni o ASLR; `argv`/`envp` sono limitati a 4 voci × 32 byte.
- **Storage e VFS:** solo memoria volatile — nessun driver a blocchi o filesystem persistente. Il VFS della shell ha 8 voci con percorsi consapevoli delle directory, quota di byte e contabilità; la tabella ospitata dei file utente è piatta (senza directory) e fissa a 12 × 8 KiB.
- **Memoria e quote:** pool fissi (slot, regioni, FD, pagine di tabelle) con maschere di capability di base e una quota di byte del VFS shell; niente contabilità per processo, demand paging o segnali.
- **Fault:** i fault utente uccidono il processo; i fault del kernel vanno in panic e si fermano.
- **Heap del kernel:** l'heap di Blood non è utilizzabile nel kernel; le strutture del kernel usano pool statici.
- **ABI Linux:** non implementata. Il kernel usa i propri numeri di system call 1–12; `syscallsim` simula solo una tabella di dispatch con numerazione Linux.

Il registro completo delle lacune è in [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) e [docs/BUGS.md](../../docs/BUGS.md).

## Contribuire

Issue e pull request sono benvenute. Prima di aprire una PR:

1. Esegui i gate userspace (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Per modifiche al kernel, esegui check/lint del kernel e il test di avvio QEMU, oppure conferma che il workflow `Kernel` passi.
3. Mantieni le affermazioni legate a codice e test; se Blood 0.0.30 non può esprimere qualcosa, documentalo in [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) invece di aggirarlo con codice copiato o preso in prestito.
4. Non aggiungere codice copiato dal kernel Linux o da altri progetti; Linux è studiato solo come riferimento in sola lettura per la forma delle interfacce.

## Licenza

MIT per il codice originale in questo repository — vedi [LICENSE](../../LICENSE). Il kernel Linux è studiato come riferimento in sola lettura su come è modellato uno strato di system call; nessun sorgente del kernel è copiato, portato o ridistribuito qui, e la licenza del kernel Linux non si estende a questo codice.
