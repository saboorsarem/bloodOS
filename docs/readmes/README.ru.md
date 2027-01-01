<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — поэтапный проект операционной системы x86-64 на Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Лицензия: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  **Поэтапный проект операционной системы, написанный на Blood.**<br>
  Пользовательский CLI и библиотечный слой на чистом Blood, а также загрузочный образ ядра x86-64 с процессами ring 3, COW-fork, статическим загрузчиком ELF64, VFS в памяти и SMP bring-up.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="Обложка bloodOS — загрузочное ядро x86-64, ring 3, COW-fork, статический ELF64, SMP bring-up" width="100%">
</p>

## Язык

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <strong>Русский</strong> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Подписаться на X"></a>
</p>

> **Статус проекта: экспериментальный (`0.1.0`, тегированного релиза пока нет).** В `main` находятся активная работа по bring-up ядра и пользовательское ядро фазы 1. Ядро загружается в QEMU и проходит сценарный тест загрузки в CI, но **пока не является пригодной к использованию ОС**: планировщик ведёт одну очередь выполнения на BSP, хранилище энергозависимо, загрузчик ELF обрабатывает только статические образы `ET_EXEC`, а сбои ядра приводят к panic. См. [Ограничения](#ограничения) и [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Содержание

- [Обзор](#обзор)
- [Текущие возможности](#текущие-возможности)
- [Быстрый старт](#быстрый-старт)
- [Оболочка ядра](#оболочка-ядра)
- [Справка CLI](#справка-cli)
- [Структура репозитория](#структура-репозитория)
- [Тесты и CI](#тесты-и-ci)
- [Дорожная карта](#дорожная-карта)
- [Ограничения](#ограничения)
- [Участие](#участие)
- [Лицензия](#лицензия)

## Обзор

bloodOS — попытка построить операционную систему на [Blood](https://github.com/anomalyco/blood) 0.0.30, честно фиксируя, что инструментарий может и чего не может выразить. Репозиторий разделён на фазы, у каждой есть проверяемый критерий завершения:

1. **Пользовательская база (`src/`)** — рабочий CLI `bloodos`, библиотечные модули и 48 VM-тестов. Этот код — чистый Blood, без внешних зависимостей и без FFI.
2. **Пользовательское ядро и прототипы (`src/`)** — VFS в памяти, таблица процессов, слой фактов хоста, движок shell/конвейеров, а также тестируемые прототипы структур данных в духе ядра (аллокатор first-fit, кольцевой буфер, round-robin планировщик, таблица диспетчеризации системных вызовов).
3. **Bring-up загрузочного ядра (`boot/`, `kernel/`, `user/`)** — реальный образ ядра x86-64, загружающийся в QEMU через multiboot ISO GRUB. Политика ядра — последовательный shell, диспетчеризация команд, VFS в памяти и решения по потокам — написана на Blood. Аппаратная граница (загрузочный stub, таблицы дескрипторов, stub'ы исключений/таймера, переключение контекста и runtime shim) намеренно сведена к минимуму ассемблера/C, поскольку в Blood 0.0.30 нет freestanding-цели, inline-ассемблера и volatile-доступа к сырой памяти.

Проект разделяет две вещи: **пользовательский CLI `bloodos`** — обычный процесс хоста, сообщающий `kernel none`; **образ ядра** — отдельный артефакт, собираемый из `kernel/` и `boot/`.

## Текущие возможности

### Пользовательское пространство (CLI `bloodos`)

- **Чистый Blood, ноль зависимостей** — `blood pkg lock` сообщает о нуле проверенных зависимостей; в `src/` нет C, Rust, TypeScript, Node или FFI.
- **14 библиотечных модулей**: пути, разбор аргументов, доступ к окружению, файловые операции, информация о процессах, метаданные версии, VFS в памяти, таблицы процессов, факты хоста, конвейеры shell, аллокатор, кольцевой буфер, планировщик и симуляции диспетчеризации системных вызовов.
- **48 VM-тестов** на детерминированных слоях памяти Blood плюс интеграционный набор для shell.
- **Сценарные конвейеры** через `bloodos -c 'env | grep PATH | count'` или `bloodos shell`.

### Загрузочное ядро x86-64

- **Загрузка и shell** — multiboot ISO GRUB → трамплин 32→64-битного long mode → точка входа ядра Blood; последовательный shell COM1 с диспетчеризацией команд внутри ядра.
- **Таймер и вытесняющий планировщик** — PIT 100 Гц на векторе IDT 32; round-robin каждые 5 тиков между потоками ядра и процессами ring 3.
- **Исключения и изоляция сбоев** — векторы IDT 0–31 печатают вектор, имя, код ошибки и RIP (плюс CR2 для `#PF`) перед остановкой; сбои пользовательского режима убивают виновный процесс (`status 139`) и возвращают управление shell.
- **Процессы ring 3** — таблицы страниц на процесс с отображениями ядра только для супервизора, выделенная пользовательская область по `0x40000000`, переключение стека через TSS, вытесняемые пользовательские слоты и маски возможностей на процесс (`console`, `vfs`, `ticks`) с фиксированными квотами.
- **Системные вызовы** — и `int 0x80`, и `syscall`/`sysret` (с `swapgs` и состоянием GS на CPU): `write`, `exit`, `ticks`, `read`, `open` (включая `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **Copy-on-write `fork`** — таблицы страниц 4 KiB поверх пула 16 MiB со счётчиками ссылок; запись в общие страницы вызывает ловушку и копирует; таблицы страниц и страницы освобождаются при выходе (`churn 30`).
- **Статический загрузчик ELF64** — `exec` загружает образы `ET_EXEC` из размещённого VFS с `argc`, `argv` и `envp`; `user/init.S` ассемблируется в настоящий статический `init.elf` при сборке.
- **VFS в памяти и пользовательские FD** — VFS shell на Blood учитывает каталоги (родители проверяются при создании/записи), применяет настраиваемую байтовую квоту (`vfs quota <bytes>`) и сообщает использованные/ёмкостные байты в `vfs list`; он публикует файлы в размещённой таблице (12 файлов × 8 KiB), где работают пользовательские `open`/`read`/`write`/`readdir`/`unlink`, а `vfs read`/`vfs list` shell видят созданные пользователем файлы.
- **SMP bring-up** — разбор ACPI MADT, включение x2APIC, запуск AP через INIT-SIPI-SIPI с `boot/ap_trampoline.S`, состояние на CPU и IPI TLB shootdown (вектор `0x81`); спинлоки защищают пул страниц, пул таблиц страниц и размещённую таблицу VFS. AP запускают собственные таймеры LAPIC и ведут независимые счётчики тиков на CPU, но очередь планировщика остаётся на BSP.
- **Проверенная в CI загрузка** — workflow `Kernel` собирает ядро и ISO, загружает его в QEMU с `-smp 2` и проверяет сценарную сессию (демо ring 3, fork/exec/ELF, COW, поверхность FD, круговой рейс VFS, churn, SMP online/IPI, путь panic).

### Статус одним взглядом

| | |
|---|---|
| Версия | `0.1.0` (экспериментальная; тегированного релиза нет) |
| Пользовательский CLI | Чистый Blood 0.0.30, ноль зависимостей, 48 VM-тестов |
| Образ ядра | Загрузочный x86-64 `kernel.elf` / GRUB ISO; ядро Blood + минимальная загрузочная граница |
| CI ядра | Check, lint, сборка, ISO, сценарная загрузка QEMU (`-smp 2`) |
| Лицензия | MIT (только оригинальный код — см. [Лицензия](#лицензия)) |

## Быстрый старт

### Предварительные требования

- **Blood 0.0.30** (закреплён в `package.blood` и `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) для нативной компоновки и ассемблирования ядра
- **Для образа ядра:** QEMU (`qemu-system-x86_64`) и для ISO — `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Установка Blood 0.0.30:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### Сборка и запуск пользовательского CLI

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

`bloodos info` сообщает стадию сборки и явно указывает, что пользовательский CLI не является ядром:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Сборка и загрузка ядра

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Ожидаемый начальный вывод в последовательный порт:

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

`scripts/run-qemu.sh` выполняет сценарную сессию и завершается ошибкой, если не появились все ожидаемые маркеры (проверки ring 3 hello/сбой/возможности, fork, exec, загрузчик ELF, `syscall`/`sysret`, waitpid, операции FD, COW fork, двунаправленный VFS, churn, SMP online/IPI, panic ядра).

## Оболочка ядра

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="Оболочка ядра bloodOS в QEMU: вывод help и приглашение bloodOS> на COM1" width="100%">
</p>

<p align="center">
  <sub>Последовательная консоль QEMU — вывод <code>help</code> и приглашение <code>bloodOS&gt;</code> на COM1.</sub>
</p>

Оболочка ядра читает строки из COM1. Команда `help` выводит полный список.

| Команда | Описание |
|---|---|
| `help` | Печатает список команд оболочки. |
| `status` | Состояние загрузки ядра, таймер, планировщик, CPU, пользовательский режим и сводка VFS. |
| `ticks` | Печатает счётчик тиков таймера PIT. |
| `ps` | Печатает таблицу потоков: индекс, PID, тип, состояние, тики, счётчик работы, код выхода, возможности, имя. |
| `spawn` / `kill N` | Запускает рабочий поток ядра / убивает поток с индексом `N`. |
| `cpus` | Состояние online по CPU, тики таймера BSP, циклы простоя AP и счётчики IPI TLB shootdown. |
| `ls` | Выводит VFS в памяти. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Создание каталогов, запись/чтение файлов, список VFS в памяти и ограничение хранимых байт. |
| `run N` | Запускает пользовательскую программу `N` в собственном адресном пространстве (см. ниже). |
| `churn N` | Создаёт и пожинает `N` процессов для проверки освобождения таблиц страниц. |
| `echo X` | Печатает `X`. |
| `panic` | Вызывает `#UD` и путь panic ядра (используется тестом загрузки). |
| `halt` | Останавливает ядро через устройство debug-exit QEMU. |

### Демо-программы `run N`

| N | Демо | Что проверяет |
|---|---|---|
| 0 | `hello` | Вход в ring 3, системный вызов `write`, `exit`. |
| 1 | `fault` | Недопустимый опкод в ring 3 → `USERFAULT`, процесс убит, shell жив. |
| 2 | `spin` | Два вытесняемых процесса ring 3 накапливают тики таймера. |
| 3 | `file` | `open`/`read` для встроенных файлов и файлов, опубликованных в VFS. |
| 4 | `nocap` | Маска возможностей запрещает `open`. |
| 5 | `peek` | Пользовательское чтение памяти ядра только для супервизора даёт сбой (`CR2=0x100000`). |
| 6 | `read0` | Неблокирующее чтение консоли возвращает 0 байт. |
| 7 | `fork` | Fork с раздельными ветвями родителя и потомка. |
| 8 | `exec` | `exec` заменяет образ процесса встроенным blob. |
| 9 | `syscall`/`sysret` | Путь инструкции `syscall` с состоянием GS на CPU. |
| 10 | `waitfork` | Родитель блокируется в `wait` и пожинает статус выхода потомка. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` на размещённом VFS. |
| 12 | `loader` | Статический ELF64 `init.elf`, загруженный с `argv`/`envp`. |
| 13 | `cow` | Copy-on-write `fork`: потомок видит `C`, родитель по-прежнему `A`. |

## Справка CLI

`bloodos <команда> [args...]` выполняется как обычный процесс на хосте.

| Команда | Описание |
|---|---|
| `bloodos version` | Печатает `bloodOS <version> (<stage>)`. |
| `bloodos info` | Сводка процесса: версия, стадия, инструментарий, cwd, число argv/env, время Unix, `kernel none`. |
| `bloodos env [name]` | Выводит окружение строками `NAME=value` или одну переменную (при ошибке — `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Соединяет сегменты пути без двойных разделителей. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Разбор пути. |
| `bloodos path normalize <value>` | Сворачивает `.`, `..` и повторяющиеся разделители; останавливается на корне. |
| `bloodos stat <path>` | Печатает `size <n> bytes (<human>)` или `missing: <path>`. |
| `bloodos ls [path]` | Выводит каталог, помечая каталоги `/`. |
| `bloodos cat <path>` | Печатает файл. |
| `bloodos wc <path>` | Печатает `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Факты хоста: OS, cwd, home, shell, tmpdir, число env, записи PATH, время Unix, `kernel none`. |
| `bloodos vfs demo` | Демо VFS в памяти: запись, чтение, список, удаление. |
| `bloodos proc demo` | Демо таблицы процессов: создание, состояние, выход, пожинание. |
| `bloodos alloc-sim` | Демо аллокатора first-fit: разделение, освобождение, повторное использование, слияние. |
| `bloodos sched-sim [quantum] [work...]` | Симуляция round-robin планировщика (квант по умолчанию 2, нагрузки `7 4 5`). |
| `bloodos syscall-sim` | Симуляция диспетчеризации системных вызовов с номерами Linux x86-64 и формами errno. |
| `bloodos ring-sim` | Демо кольцевого буфера фиксированной ёмкости: заполнение, перезапись, просмотр, слив. |
| `bloodos shell [script]` | Выполняет строки скрипта с конвейерами `\|`; без скрипта читает stdin. |
| `bloodos grep <needle>` | Фильтрует строки конвейерного ввода, содержащие `<needle>`. |
| `bloodos count` | Считает строки конвейерного ввода. |
| `bloodos help` | Печатает использование, опции и примеры. |

**Глобальные опции**

| Опция | Значение |
|---|---|
| `-h`, `--help` | Показать справку. |
| `-V`, `--version` | Показать версию. |
| `-o`, `--output <file>` | Записать вывод команды в файл вместо stdout. |
| `-c`, `--command <script>` | Выполнить строки shell-скрипта с конвейерами, например `bloodos -c 'env \| grep PATH \| count'`. |

> **Примечание:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` и `proc demo` — пользовательские прототипы/симуляции поверх обычной памяти. Настоящие планировщик, аллокатор и VFS находятся внутри загрузочного образа ядра.

## Структура репозитория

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

## Тесты и CI

**Пользовательское пространство**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Workflow Linux (`.github/workflows/linux.yml`) выполняет всё перечисленное, собирает нативный бинарник `bloodos` и запускает интеграционный набор на `ubuntu-latest`.

**Ядро**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

Workflow ядра (`.github/workflows/kernel.yml`) проверяет и линтит пакет ядра, собирает `kernel.elf` и `bloodos.iso`, затем загружает ISO в QEMU с `-smp 2`. Скрипт загрузки проверяет вывод ring 3, отказ возможностей, восстановление после пользовательских сбоев, fork/exec, `syscall`/`sysret`, `wait`, поверхность FD, загрузку ELF64 с `argv`/`envp`, изоляцию COW, двунаправленную видимость VFS, освобождение таблиц страниц (`churn 30`), оба CPU online с AP TLB-shootdown IPI и финальный путь panic `#UD`.

## Дорожная карта

| Фаза | Цель | Состояние |
|---|---|---|
| 0 | Пользовательские утилиты и библиотечный слой | Базовая версия `0.1.0`; чистый Blood CLI и основные модули |
| 1 | Пользовательское ядро и прототипы, близкие к ядру | VFS, таблица процессов, факты хоста, конвейеры shell, симуляции аллокатора/кольца/планировщика/системных вызовов |
| Bring-up ядра | Загрузочное ядро x86-64 с процессами, памятью и основами SMP | **В `main` (не выпущено):** ring 3, системные вызовы, COW fork, статический ELF64, размещённый VFS, освобождение страниц, запуск AP и TLB shootdown IPI |
| Совместимость с ABI Linux | Запуск неизменённых статических бинарников Linux | Не начато; остаются пробелы в поверхности системных вызовов и загрузчике |

Полные фазы, критерии завершения и блокеры — в [docs/ROADMAP.md](../../docs/ROADMAP.md). Текущие приоритеты — очереди выполнения на CPU, питаемые таймерами LAPIC, более богатый VFS/накопитель, поддержка динамического ELF и более строгие квоты/учёт.

## Ограничения

**Пробелы инструментария (Blood 0.0.30)**

- Нет freestanding/bare-metal цели; Blood нацелен на хост-платформы и линкует runtime.
- Нет inline-ассемблера или привилегированных интринсиков для таблиц дескрипторов, ловушек, таблиц страниц или входа `syscall`.
- Нет volatile/unsafe модели сырой памяти для MMIO, таблиц страниц или структур дескрипторов.
- Нет runtime-режима без аллокаций; поэтому структуры данных ядра используют пулы фиксированного размера.
- Нет сырого ABI системных вызовов и контроля пользовательского входа/разметки линкера.

Эти пробелы — причина, по которой ядро использует минимальную аппаратную границу на ассемблере/C (`boot/`) с явным списком FFI-символов в `kernel/package.blood`; Blood остаётся слоем политики ядра.

**Текущие пределы ядра**

- **SMP:** AP в сети, получают собственные тики таймера LAPIC и обслуживают IPI TLB shootdown, но очередь выполнения и планировщик по-прежнему только на BSP; пользовательская работа на AP не выполняется, очереди на CPU ещё не реализованы.
- **ELF:** только статический `ET_EXEC` x86-64 — без `PT_INTERP`, динамической компоновки, релокаций и ASLR; `argv`/`envp` ограничены 4 записями × 32 байта.
- **Хранилище и VFS:** только энергозависимая память — без блочного драйвера и постоянной ФС. VFS shell содержит 8 записей с учётом каталогов, байтовой квотой и учётом байт; размещённая таблица пользовательских файлов плоская (без каталогов) и фиксирована на 12 × 8 KiB.
- **Память и квоты:** фиксированные пулы (слоты, регионы, FD, страницы таблиц) с базовыми масками возможностей и байтовой квотой VFS shell; без учёта байт на процесс, подкачки по требованию и сигналов.
- **Сбои:** пользовательские сбои убивают процесс; сбои ядра вызывают panic и остановку.
- **Куча ядра:** куча Blood непригодна внутри ядра; структуры ядра используют статические пулы.
- **ABI Linux:** не реализован. Ядро использует собственные номера системных вызовов 1–12; `syscallsim` лишь симулирует таблицу диспетчеризации с номерами Linux.

Полный реестр пробелов — в [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) и [docs/BUGS.md](../../docs/BUGS.md).

## Участие

Issues и pull request'ы приветствуются. Перед открытием PR:

1. Запустите пользовательские проверки (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Для изменений ядра запустите check/lint ядра и тест загрузки QEMU или убедитесь, что workflow `Kernel` проходит.
3. Привязывайте утверждения к коду и тестам; если Blood 0.0.30 не может что-то выразить, задокументируйте это в [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), а не обходите скопированным или заимствованным кодом.
4. Не добавляйте код, скопированный из ядра Linux или других проектов; Linux изучается только как справочник для чтения по форме интерфейсов.

## Лицензия

MIT для оригинального кода в этом репозитории — см. [LICENSE](../../LICENSE). Ядро Linux изучается как справочник только для чтения о том, как устроен слой системных вызовов; исходный код ядра здесь не копируется, не портируется и не распространяется, и лицензия ядра Linux не распространяется на этот код.
