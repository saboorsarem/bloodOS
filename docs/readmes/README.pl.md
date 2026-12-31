<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — wieloetapowy projekt systemu operacyjnego x86-64 w Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Licencja: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **Wieloetapowy projekt systemu operacyjnego napisany w Blood.**<br>
  CLI i warstwa bibliotek w przestrzeni użytkownika w czystym Blood oraz bootowalny obraz jądra x86-64 z procesami ring 3, COW fork, statycznym loaderem ELF64, VFS w pamięci i bring-up SMP.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="Okładka bloodOS — bootowalne jądro x86-64, ring 3, COW fork, statyczny ELF64, bring-up SMP" width="100%">
</p>

## Język

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <strong>Polski</strong> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Obserwuj mnie na X"></a>
</p>

> **Status projektu: eksperymentalny (`0.1.0`, brak oznaczonego wydania).** `main` zawiera aktywny bring-up jądra oraz rdzeń przestrzeni użytkownika fazy 1. Jądro startuje w QEMU i przechodzi skryptowy test rozruchu w CI, ale **nie jest jeszcze użytecznym systemem operacyjnym**: scheduler prowadzi jedną kolejkę na BSP, pamięć jest ulotna, loader ELF obsługuje tylko statyczne obrazy `ET_EXEC`, a błędy jądra kończą się panic. Zobacz [Ograniczenia](#ograniczenia) i [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Spis treści

- [Przegląd](#przegląd)
- [Bieżące możliwości](#bieżące-możliwości)
- [Szybki start](#szybki-start)
- [Powłoka jądra](#powłoka-jądra)
- [Dokumentacja CLI](#dokumentacja-cli)
- [Struktura repozytorium](#struktura-repozytorium)
- [Testy i CI](#testy-i-ci)
- [Plan rozwoju](#plan-rozwoju)
- [Ograniczenia](#ograniczenia)
- [Współpraca](#współpraca)
- [Licencja](#licencja)

## Przegląd

bloodOS to próba zbudowania systemu operacyjnego w [Blood](https://github.com/anomalyco/blood) 0.0.29 przy jawnym wskazaniu, co łańcuch narzędzi może, a czego nie może wyrazić. Repozytorium jest podzielone na etapy, każdy z weryfikowalnym kryterium zakończenia:

1. **Baza przestrzeni użytkownika (`src/`)** — działające CLI `bloodos`, moduły biblioteczne i 48 testów VM. Ten kod to czysty Blood, bez zewnętrznych zależności i bez FFI.
2. **Rdzeń przestrzeni użytkownika i prototypy (`src/`)** — VFS w pamięci, tabela procesów, warstwa faktów hosta, silnik powłoki/potoków oraz testowalne prototypy struktur danych w stylu jądra (alokator first-fit, bufor pierścieniowy, scheduler round-robin, tabela dyspozycji wywołań systemowych).
3. **Bring-up bootowalnego jądra (`boot/`, `kernel/`, `user/`)** — prawdziwy obraz jądra x86-64 startujący w QEMU przez ISO multiboot GRUB. Polityka jądra — powłoka szeregowa, dyspozycja poleceń, VFS w pamięci i decyzje o wątkach — to Blood. Granica sprzętowa (stub rozruchu, tablice deskryptorów, stuby wyjątków/timera, przełączanie kontekstu i shim runtime) jest celowo minimalnym zestawem asemblera/C, ponieważ Blood 0.0.29 nie ma celu freestanding, asemblera inline ani ulotnego dostępu do surowej pamięci.

Projekt rozdziela dwie rzeczy: **CLI `bloodos` w przestrzeni użytkownika** jest zwykłym procesem hosta i zgłasza `kernel none`; **obraz jądra** to osobny artefakt budowany z `kernel/` i `boot/`.

## Bieżące możliwości

### Przestrzeń użytkownika (CLI `bloodos`)

- **Czysty Blood, zero zależności** — `blood pkg lock` zgłasza zero zweryfikowanych zależności; brak C, Rusta, TypeScriptu, Node ani FFI w `src/`.
- **14 modułów bibliotecznych** obejmujących ścieżki, parsowanie argumentów, dostęp do środowiska, operacje na plikach, informacje o procesach, metadane wersji, VFS w pamięci, tabele procesów, fakty hosta, potoki powłoki, alokator, bufor pierścieniowy, scheduler i symulacje dyspozycji wywołań systemowych.
- **48 testów VM** na deterministycznych warstwach pamięci Blood oraz zestaw integracyjny powłoki.
- **Skryptowe potoki** przez `bloodos -c 'env | grep PATH | count'` lub `bloodos shell`.

### Bootowalne jądro x86-64

- **Rozruch i powłoka** — ISO multiboot GRUB → trampolina trybu długiego 32→64 bity → wejście jądra Blood; szeregowa powłoka COM1 z dyspozycją poleceń w jądrze.
- **Timer i scheduler wywłaszczający** — PIT 100 Hz na wektorze IDT 32; planowanie round-robin co 5 ticków między wątkami jądra i procesami ring 3.
- **Wyjątki i izolacja błędów** — wektory IDT 0–31 wypisują wektor, nazwę, kod błędu i RIP (plus CR2 dla `#PF`) przed zatrzymaniem; błędy w trybie użytkownika zabijają winny proces (`status 139`) i zwracają kontrolę powłoce.
- **Procesy ring 3** — tablice stron na proces z mapowaniami jądra tylko dla supervisora, dedykowany region użytkownika pod `0x40000000`, przełączanie stosu przez TSS, wywłaszczalne sloty użytkownika i maski uprawnień na proces (`console`, `vfs`, `ticks`) ze stałymi limitami.
- **Wywołania systemowe** — zarówno `int 0x80`, jak i `syscall`/`sysret` (z `swapgs` i stanem GS na CPU): `write`, `exit`, `ticks`, `read`, `open` (w tym `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **`fork` copy-on-write** — tablice stron 4 KiB na puli 16 MiB z licznikiem referencji; zapisy do współdzielonych stron wywołują pułapkę i kopiują; tablice stron i strony są odzyskiwane przy wyjściu (`churn 30`).
- **Statyczny loader ELF64** — `exec` ładuje obrazy `ET_EXEC` z hostowanego VFS z `argc`, `argv` i `envp`; `user/init.S` jest asemblowany do prawdziwego statycznego `init.elf` w czasie budowy.
- **VFS w pamięci i FD użytkownika** — VFS powłoki Blood rozumie katalogi (rodzice są walidowani przy tworzeniu/zapisie), egzekwuje konfigurowalny limit bajtów (`vfs quota <bytes>`) i raportuje użyte/pojemnościowe bajty w `vfs list`; publikuje pliki w hostowanej tabeli (12 plików × 8 KiB), na której działają `open`/`read`/`write`/`readdir`/`unlink` użytkownika, a `vfs read`/`vfs list` powłoki widzą pliki utworzone przez użytkownika.
- **Bring-up SMP** — parsowanie ACPI MADT, włączanie x2APIC, start AP przez INIT-SIPI-SIPI z `boot/ap_trampoline.S`, stan na CPU i IPI unieważniania TLB (wektor `0x81`); spinlocki chronią pulę stron, pulę tablic stron i hostowaną tabelę VFS. AP uruchamiają własne timery LAPIC i utrzymują niezależne liczniki ticków na CPU, ale kolejka schedulera pozostaje na BSP.
- **Rozruch weryfikowany w CI** — workflow `Kernel` buduje jądro i ISO, startuje je w QEMU z `-smp 2` i sprawdza skryptową sesję (demo ring 3, fork/exec/ELF, COW, powierzchnia FD, round-trip VFS, churn, SMP online/IPI, ścieżka panic).

### Stan w skrócie

| | |
|---|---|
| Wersja | `0.1.0` (eksperymentalna; brak oznaczonego wydania) |
| CLI przestrzeni użytkownika | Czysty Blood 0.0.29, zero zależności, 48 testów VM |
| Obraz jądra | Bootowalny `kernel.elf` x86-64 / ISO GRUB; jądro Blood + minimalna granica rozruchu |
| CI jądra | Check, lint, build, ISO, skryptowy rozruch QEMU (`-smp 2`) |
| Licencja | MIT (tylko oryginalny kod — zobacz [Licencja](#licencja)) |

## Szybki start

### Wymagania wstępne

- **Blood 0.0.29** (przypięty w `package.blood` i `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) do natywnego linkowania i asemblacji jądra
- **Dla obrazu jądra:** QEMU (`qemu-system-x86_64`) oraz do ISO `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Instalacja Blood 0.0.29:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### Budowa i uruchomienie CLI przestrzeni użytkownika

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

`bloodos info` raportuje etap budowy i wprost stwierdza, że CLI przestrzeni użytkownika nie jest jądrem:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Budowa i rozruch jądra

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Oczekiwany początkowy wyjście szeregowe:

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

`scripts/run-qemu.sh` uruchamia skryptową sesję i kończy się niepowodzeniem, jeśli nie pojawią się wszystkie oczekiwane znaczniki (testy hello/błąd/uprawnienia w ring 3, fork, exec, loader ELF, `syscall`/`sysret`, waitpid, operacje FD, fork COW, dwukierunkowy VFS, churn, SMP online/IPI, panic jądra).

## Powłoka jądra

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="Powłoka jądra bloodOS w QEMU: wynik help i znak zachęty bloodOS> na COM1" width="100%">
</p>

<p align="center">
  <sub>Konsola szeregowa QEMU — wynik <code>help</code> i znak zachęty <code>bloodOS&gt;</code> na COM1.</sub>
</p>

Powłoka jądra czyta wiersze z COM1. Uruchom `help`, aby zobaczyć pełną listę poleceń.

| Polecenie | Opis |
|---|---|
| `help` | Wypisuje listę poleceń powłoki. |
| `status` | Stan rozruchu jądra, timer, scheduler, CPU, tryb użytkownika i podsumowanie VFS. |
| `ticks` | Wypisuje licznik ticków timera PIT. |
| `ps` | Wypisuje tabelę wątków: indeks, PID, rodzaj, stan, ticki, licznik pracy, kod wyjścia, uprawnienia, nazwę. |
| `spawn` / `kill N` | Uruchamia wątek roboczy jądra / zabija wątek o indeksie `N`. |
| `cpus` | Stan online na CPU, ticki timera BSP, pętle bezczynności AP i liczniki IPI unieważniania TLB. |
| `ls` | Wyświetla VFS w pamięci. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Tworzenie katalogów, zapis/odczyt plików, lista VFS w pamięci i limit przechowywanych bajtów. |
| `run N` | Uruchamia program użytkownika `N` we własnej przestrzeni adresowej (zobacz niżej). |
| `churn N` | Tworzy i odbiera `N` procesów, aby sprawdzić odzyskiwanie tablic stron. |
| `echo X` | Wypisuje `X`. |
| `panic` | Wywołuje `#UD` i ścieżkę panic jądra (używaną przez test rozruchu). |
| `halt` | Zatrzymuje jądro przez urządzenie debug-exit QEMU. |

### Programy demonstracyjne `run N`

| N | Demo | Co sprawdza |
|---|---|---|
| 0 | `hello` | Wejście ring 3, wywołanie `write`, `exit`. |
| 1 | `fault` | Nieprawidłowy opcode w ring 3 → `USERFAULT`, proces zabity, powłoka przeżywa. |
| 2 | `spin` | Dwa wywłaszczalne procesy ring 3 naliczają ticki timera. |
| 3 | `file` | `open`/`read` na plikach wbudowanych i opublikowanych w VFS. |
| 4 | `nocap` | Maska uprawnień odmawia `open`. |
| 5 | `peek` | Odczyt pamięci jądra tylko dla supervisora z poziomu użytkownika kończy się błędem (`CR2=0x100000`). |
| 6 | `read0` | Nieblokujący odczyt konsoli zwraca 0 bajtów. |
| 7 | `fork` | Fork z rozdzielonymi gałęziami rodzica i dziecka. |
| 8 | `exec` | `exec` zastępuje obraz procesu wbudowanym blobem. |
| 9 | `syscall`/`sysret` | Ścieżka instrukcji `syscall` ze stanem GS na CPU. |
| 10 | `waitfork` | Rodzic blokuje się w `wait` i odbiera kod wyjścia dziecka. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` na hostowanym VFS. |
| 12 | `loader` | Statyczny ELF64 `init.elf` ładowany z `argv`/`envp`. |
| 13 | `cow` | `fork` copy-on-write: dziecko widzi `C`, rodzic nadal `A`. |

## Dokumentacja CLI

`bloodos <polecenie> [args...]` działa jako zwykły proces na hoście.

| Polecenie | Opis |
|---|---|
| `bloodos version` | Wypisuje `bloodOS <version> (<stage>)`. |
| `bloodos info` | Podsumowanie procesu: wersja, etap, łańcuch narzędzi, cwd, liczby argv/env, czas Unix, `kernel none`. |
| `bloodos env [name]` | Wyświetla środowisko jako wiersze `NAME=value` lub jedną zmienną (błąd: `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Łączy segmenty ścieżki bez podwójnych separatorów. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Rozkład ścieżki. |
| `bloodos path normalize <value>` | Zwija `.`, `..` i powtórzone separatory; zatrzymuje się na korzeniu. |
| `bloodos stat <path>` | Wypisuje `size <n> bytes (<human>)` lub `missing: <path>`. |
| `bloodos ls [path]` | Wyświetla katalog, oznaczając katalogi `/`. |
| `bloodos cat <path>` | Wypisuje plik. |
| `bloodos wc <path>` | Wypisuje `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Fakty hosta: OS, cwd, home, shell, tmpdir, liczba env, wpisy PATH, czas Unix, `kernel none`. |
| `bloodos vfs demo` | Demo VFS w pamięci: zapis, odczyt, lista, usuwanie. |
| `bloodos proc demo` | Demo tabeli procesów: utworzenie, stan, wyjście, odebranie. |
| `bloodos alloc-sim` | Demo alokatora first-fit: podział, zwolnienie, ponowne użycie, scalanie. |
| `bloodos sched-sim [quantum] [work...]` | Symulacja schedulera round-robin (domyślny quantum 2, obciążenia `7 4 5`). |
| `bloodos syscall-sim` | Symulacja dyspozycji wywołań systemowych z numerami Linux x86-64 i kształtami errno. |
| `bloodos ring-sim` | Demo bufora pierścieniowego o stałej pojemności: wypełnienie, nadpisanie, podgląd, opróżnienie. |
| `bloodos shell [script]` | Wykonuje wiersze skryptu z potokami `\|`; bez skryptu czyta stdin. |
| `bloodos grep <needle>` | Filtruje wiersze wejścia potoku zawierające `<needle>`. |
| `bloodos count` | Liczy wiersze wejścia potoku. |
| `bloodos help` | Wypisuje użycie, opcje i przykłady. |

**Opcje globalne**

| Opcja | Znaczenie |
|---|---|
| `-h`, `--help` | Pokaż pomoc. |
| `-V`, `--version` | Pokaż wersję. |
| `-o`, `--output <file>` | Zapisz wyjście polecenia do pliku zamiast stdout. |
| `-c`, `--command <script>` | Wykonaj wiersze skryptu powłoki z potokami, np. `bloodos -c 'env \| grep PATH \| count'`. |

> **Uwaga:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` i `proc demo` to prototypy/symulacje przestrzeni użytkownika na zwykłej pamięci. Prawdziwy scheduler, alokator i VFS znajdują się w bootowalnym obrazie jądra.

## Struktura repozytorium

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

## Testy i CI

**Przestrzeń użytkownika**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Workflow Linux (`.github/workflows/linux.yml`) wykonuje wszystkie powyższe kroki, buduje natywny plik `bloodos` i uruchamia zestaw integracyjny na `ubuntu-latest`.

**Jądro**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

Workflow jądra (`.github/workflows/kernel.yml`) sprawdza i lintuje pakiet jądra, buduje `kernel.elf` i `bloodos.iso`, a następnie startuje ISO w QEMU z `-smp 2`. Skrypt rozruchu weryfikuje wyjście ring 3, odmowę uprawnień, odzyskiwanie po błędach użytkownika, fork/exec, `syscall`/`sysret`, `wait`, powierzchnię FD, ładowanie ELF64 z `argv`/`envp`, izolację COW, dwukierunkową widoczność VFS, odzyskiwanie tablic stron (`churn 30`), oba CPU online z AP TLB-shootdown IPI oraz końcową ścieżkę panic `#UD`.

## Plan rozwoju

| Faza | Cel | Stan |
|---|---|---|
| 0 | Narzędzia przestrzeni użytkownika i warstwa biblioteczna | Wersja bazowa `0.1.0`; czysty Blood CLI i moduły rdzenia |
| 1 | Rdzeń przestrzeni użytkownika i prototypy bliskie jądru | VFS, tabela procesów, fakty hosta, potoki powłoki, symulacje alokatora/pierścienia/schedulera/wywołań systemowych |
| Bring-up jądra | Bootowalne jądro x86-64 z procesami, pamięcią i podstawami SMP | **Na `main` (nie wydane):** ring 3, wywołania systemowe, COW fork, statyczny ELF64, hostowany VFS, odzyskiwanie stron, start AP i TLB shootdown IPI |
| Zgodność z ABI Linux | Uruchamianie niezmodyfikowanych statycznych binariów Linux | Nierozpoczęte; pozostają luki w powierzchni wywołań systemowych i loaderze |

Pełne fazy, kryteria zakończenia i blokady są w [docs/ROADMAP.md](../../docs/ROADMAP.md). Bieżące priorytety to kolejki wykonania na CPU zasilane timerami LAPIC, bogatszy VFS/Storage, wsparcie dynamicznego ELF i mocniejsze limity/księgowość.

## Ograniczenia

**Luki łańcucha narzędzi (Blood 0.0.29)**

- Brak celu freestanding/bare-metal; Blood celuje w platformy hosta i linkuje runtime.
- Brak asemblera inline ani uprzywilejowanych intrinsics dla tablic deskryptorów, pułapek, tablic stron lub wejścia `syscall`.
- Brak modelu ulotnej/niebezpiecznej surowej pamięci dla MMIO, tablic stron lub struktur deskryptorów.
- Brak trybu runtime bez alokacji; dlatego struktury danych jądra używają pul o stałym rozmiarze.
- Brak surowego ABI wywołań systemowych i kontroli własnego wejścia/układu linkera.

Te luki są powodem, dla którego jądro używa minimalnej granicy sprzętowej w asemblerze/C (`boot/`) z jawną listą symboli FFI w `kernel/package.blood`; Blood pozostaje warstwą polityki jądra.

**Bieżące granice jądra**

- **SMP:** AP są online, otrzymują własne ticki timera LAPIC i obsługują IPI unieważniania TLB, ale kolejka wykonania i scheduler nadal są tylko na BSP; na AP nie działa żadna praca użytkownika, a kolejki na CPU nie są jeszcze zaimplementowane.
- **ELF:** tylko statyczny `ET_EXEC` x86-64 — bez `PT_INTERP`, linkowania dynamicznego, relokacji i ASLR; `argv`/`envp` są ograniczone do 4 wpisów × 32 bajty.
- **Storage i VFS:** tylko pamięć ulotna — brak sterownika blokowego i trwałego systemu plików. VFS powłoki ma 8 wpisów ze ścieżkami rozumiejącymi katalogi, limitem bajtów i księgowością; hostowana tabela plików użytkownika jest płaska (bez katalogów) i stała: 12 × 8 KiB.
- **Pamięć i limity:** stałe pule (sloty, regiony, FD, strony tablic) z podstawowymi maskami uprawnień i limitem bajtów VFS powłoki; brak księgowości bajtów na proces, demand paging i sygnałów.
- **Błędy:** błędy użytkownika zabijają proces; błędy jądra powodują panic i zatrzymanie.
- **Sterta jądra:** sterta Blood nie jest użyteczna w jądrze; struktury jądra używają statycznych pul.
- **ABI Linux:** niezaimplementowane. Jądro używa własnych numerów wywołań systemowych 1–12; `syscallsim` tylko symuluje tabelę dyspozycji z numeracją Linux.

Pełny rejestr luk jest w [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) i [docs/BUGS.md](../../docs/BUGS.md).

## Współpraca

Zgłoszenia i pull requesty są mile widziane. Przed otwarciem PR:

1. Uruchom bramki przestrzeni użytkownika (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Dla zmian w jądrze uruchom check/lint jądra i test rozruchu QEMU albo potwierdź, że workflow `Kernel` przechodzi.
3. Utrzymuj twierdzenia powiązane z kodem i testami; jeśli Blood 0.0.29 czegoś nie wyraża, udokumentuj to w [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) zamiast obchodzić skopiowanym lub pożyczonym kodem.
4. Nie dodawaj kodu skopiowanego z jądra Linux ani innych projektów; Linux jest studiowany wyłącznie jako referencja tylko do odczytu dla kształtu interfejsów.

## Licencja

MIT dla oryginalnego kodu w tym repozytorium — zobacz [LICENSE](../../LICENSE). Jądro Linux jest studiowane jako referencja tylko do odczytu, jak ukształtowana jest warstwa wywołań systemowych; żaden kod źródłowy jądra nie jest tu kopiowany, portowany ani redystrybuowany, a licencja jądra Linux nie rozciąga się na ten kod.
