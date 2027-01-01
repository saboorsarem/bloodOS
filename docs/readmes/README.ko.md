<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — Blood로 작성된 단계별 x86-64 운영체제 프로젝트" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="라이선스: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  **Blood로 작성된 단계별 운영체제 프로젝트.**<br>
  순수 Blood 사용자 공간 CLI 및 라이브러리 계층과, ring 3 프로세스, COW fork, 정적 ELF64 로더, 메모리 내 VFS, SMP 브링업을 갖춘 부팅 가능한 x86-64 커널 이미지.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="bloodOS 커버 — 부팅 가능한 x86-64 커널, ring 3, COW fork, 정적 ELF64, SMP 브링업" width="100%">
</p>

## 언어

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <strong>한국어</strong> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="X에서 팔로우하기"></a>
</p>

> **프로젝트 상태: 실험적 (`0.1.0`, 아직 태그된 릴리스 없음).** `main`에는 진행 중인 커널 브링업과 1단계 사용자 공간 코어가 포함되어 있습니다. 커널은 QEMU에서 부팅되고 스크립트화된 CI 부팅 테스트를 통과하지만, **아직 사용 가능한 운영체제는 아닙니다**: 스케줄러는 BSP에서 단일 실행 큐만 돌리고, 저장소는 휘발성이며, ELF 로더는 정적 `ET_EXEC` 이미지만 처리하고, 커널 오류는 panic으로 이어집니다. [제한 사항](#제한-사항) 및 [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md)를 참조하세요.

## 목차

- [개요](#개요)
- [현재 기능](#현재-기능)
- [빠른 시작](#빠른-시작)
- [커널 셸](#커널-셸)
- [CLI 참조](#cli-참조)
- [저장소 구조](#저장소-구조)
- [테스트 및 CI](#테스트-및-ci)
- [로드맵](#로드맵)
- [제한 사항](#제한-사항)
- [기여](#기여)
- [라이선스](#라이선스)

## 개요

bloodOS는 [Blood](https://github.com/anomalyco/blood) 0.0.30로 운영체제를 구축하려는 시도이며, 툴체인이 무엇을 표현할 수 있고 없는지 명시합니다. 저장소는 각각 검증 가능한 종료 기준을 가진 단계로 구성됩니다:

1. **사용자 공간 기반 (`src/`)** — 동작하는 `bloodos` CLI, 라이브러리 모듈, 48개의 VM 테스트. 이 코드는 순수 Blood이며 외부 의존성이 없고 FFI를 사용하지 않습니다.
2. **사용자 공간 코어와 프로토타입 (`src/`)** — 메모리 내 VFS, 프로세스 테이블, 호스트 사실 계층, 셸/파이프라인 엔진, 그리고 테스트 가능한 커널 형태의 자료 구조 프로토타입(최초 적합 할당자, 링 버퍼, 라운드 로빈 스케줄러, 시스템 콜 디스패치 테이블).
3. **부팅 가능한 커널 브링업 (`boot/`, `kernel/`, `user/`)** — GRUB multiboot ISO를 통해 QEMU에서 부팅되는 실제 x86-64 커널 이미지. 커널 정책 — 직렬 셸, 명령 디스패치, 메모리 내 VFS, 스레드 결정 — 은 Blood입니다. 하드웨어 경계(부트 스텁, 디스크립터 테이블, 예외/타이머 스텁, 컨텍스트 스위치, 런타임 shim)는 Blood 0.0.30에 freestanding 타깃, 인라인 어셈블리, 휘발성 원시 메모리 접근이 없기 때문에 의도적으로 최소한의 어셈블리/C로 유지됩니다.

프로젝트는 두 가지를 분리합니다: **사용자 공간 `bloodos` CLI**는 일반 호스트 프로세스이며 `kernel none`을 보고합니다; **커널 이미지**는 `kernel/`과 `boot/`에서 빌드되는 별도 산출물입니다.

## 현재 기능

### 사용자 공간 (`bloodos` CLI)

- **순수 Blood, 의존성 제로** — `blood pkg lock`은 검증된 의존성이 0개라고 보고합니다; `src/`에 C, Rust, TypeScript, Node 또는 FFI가 없습니다.
- **14개의 라이브러리 모듈** — 경로, 인수 파싱, 환경 접근, 파일 작업, 프로세스 정보, 버전 메타데이터, 메모리 내 VFS, 프로세스 테이블, 호스트 사실, 셸 파이프라인, 할당자, 링 버퍼, 스케줄러, 시스템 콜 디스패치 시뮬레이션을 다룹니다.
- **48개의 VM 테스트** — Blood의 결정적 인메모리 계층에서 실행되며, 셸 통합 스위트가 함께 있습니다.
- **스크립트 파이프라인** — `bloodos -c 'env | grep PATH | count'` 또는 `bloodos shell`을 통해 사용합니다.

### 부팅 가능한 x86-64 커널

- **부팅과 셸** — GRUB multiboot ISO → 32→64비트 롱 모드 트램폴린 → Blood 커널 진입점; COM1 직렬 셸과 커널 내 명령 디스패치.
- **타이머와 선점형 스케줄러** — IDT 벡터 32의 100 Hz PIT; 5틱마다 커널 스레드와 ring 3 프로세스 사이를 라운드 로빈 스케줄링.
- **예외와 오류 격리** — IDT 벡터 0–31은 정지 전에 벡터, 이름, 오류 코드, RIP(`#PF`의 경우 CR2 포함)를 출력합니다; 사용자 모드 오류는 문제 프로세스를 종료(`status 139`)하고 제어를 셸로 반환합니다.
- **Ring 3 프로세스** — 프로세스별 페이지 테이블과 슈퍼바이저 전용 커널 매핑, `0x40000000`의 전용 사용자 영역, TSS 스택 전환, 선점 가능한 사용자 슬롯, 프로세스별 기능 마스크(`console`, `vfs`, `ticks`)와 고정 할당량.
- **시스템 콜** — `int 0x80`과 `syscall`/`sysret`(CPU별 GS 상태를 위한 `swapgs` 포함) 모두 지원: `write`, `exit`, `ticks`, `read`, `open`(`O_CREAT` 포함), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **쓰기 시 복사 `fork`** — 참조 카운트가 있는 16 MiB 페이지 풀 위의 4 KiB 페이지 테이블; 공유 페이지에 쓰면 트랩이 발생하고 복사합니다; 종료 시 페이지 테이블과 페이지가 회수됩니다(`churn 30`).
- **정적 ELF64 로더** — `exec`는 호스팅 VFS에서 `ET_EXEC` 이미지를 `argc`, `argv`, `envp`와 함께 로드합니다; `user/init.S`는 빌드 시 실제 정적 `init.elf`로 어셈블됩니다.
- **메모리 내 VFS와 사용자 FD** — Blood 셸의 VFS는 디렉터리를 인식하고(생성/쓰기 시 부모를 검증), 설정 가능한 바이트 할당량(`vfs quota <bytes>`)을 적용하며 `vfs list`에 사용/용량 바이트를 보고합니다; 파일을 호스팅 테이블(12개 파일 × 8 KiB)에 게시하여 사용자 `open`/`read`/`write`/`readdir`/`unlink`가 동작하고, 셸의 `vfs read`/`vfs list`도 사용자 생성 파일을 봅니다.
- **SMP 브링업** — ACPI MADT 파싱, x2APIC 활성화, `boot/ap_trampoline.S`를 통한 INIT-SIPI-SIPI AP 시작, CPU별 상태, TLB shootdown IPI(벡터 `0x81`); 스핀락이 페이지 풀, 페이지 테이블 풀, 호스팅 VFS 테이블을 보호합니다. AP는 자체 LAPIC 타이머를 실행하고 독립적인 CPU별 틱 카운터를 유지하지만, 스케줄러 실행 큐는 여전히 BSP에 있습니다.
- **CI 검증 부팅** — `Kernel` 워크플로가 커널과 ISO를 빌드하고 `-smp 2`로 QEMU에서 부팅한 뒤 스크립트 세션(ring 3 데모, fork/exec/ELF, COW, FD 표면, VFS 왕복, churn, SMP 온라인/IPI, panic 경로)을 검증합니다.

### 한눈에 보는 상태

| | |
|---|---|
| 버전 | `0.1.0` (실험적; 태그된 릴리스 없음) |
| 사용자 공간 CLI | 순수 Blood 0.0.30, 의존성 제로, VM 테스트 48개 |
| 커널 이미지 | 부팅 가능한 x86-64 `kernel.elf` / GRUB ISO; Blood 커널 + 최소 부트 경계 |
| 커널 CI | Check, lint, 빌드, ISO, 스크립트화 QEMU 부팅(`-smp 2`) |
| 라이선스 | MIT(원본 코드만 — [라이선스](#라이선스) 참조) |

## 빠른 시작

### 사전 요구 사항

- **Blood 0.0.30** (`package.blood`와 `kernel/package.blood`에 고정)
- **Clang/LLD** (Clang 16+) — 네이티브 링크와 커널 어셈블용
- **커널 이미지용:** QEMU(`qemu-system-x86_64`), ISO용 `grub-mkrescue`(`grub-pc-bin`, `xorriso`, `mtools`)

Blood 0.0.30 설치:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### 사용자 공간 CLI 빌드 및 실행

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

`bloodos info`는 빌드 단계를 보고하고 사용자 공간 CLI가 커널이 아님을 명시합니다:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### 커널 빌드 및 부팅

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

예상되는 초기 직렬 출력:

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

`scripts/run-qemu.sh`는 스크립트 세션을 실행하며 모든 예상 마커가 나타나지 않으면 실패합니다(ring 3 hello/오류/기능 검사, fork, exec, ELF 로더, `syscall`/`sysret`, waitpid, FD 작업, COW fork, 양방향 VFS, churn, SMP 온라인/IPI, 커널 panic).

## 커널 셸

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="QEMU의 bloodOS 커널 셸: help 출력과 COM1의 bloodOS> 프롬프트" width="100%">
</p>

<p align="center">
  <sub>QEMU 직렬 콘솔 — <code>help</code> 출력과 COM1의 <code>bloodOS&gt;</code> 프롬프트.</sub>
</p>

커널 셸은 COM1에서 줄을 읽습니다. 전체 명령 목록은 `help`를 실행하세요.

| 명령 | 설명 |
|---|---|
| `help` | 셸 명령 목록을 출력합니다. |
| `status` | 커널 부팅 상태, 타이머, 스케줄러, CPU, 사용자 모드, VFS 요약. |
| `ticks` | PIT 타이머 틱 카운터를 출력합니다. |
| `ps` | 스레드 테이블 출력: 인덱스, PID, 종류, 상태, 틱, 작업 카운터, 종료 코드, 기능, 이름. |
| `spawn` / `kill N` | 커널 작업자 스레드를 시작 / 인덱스 `N` 스레드를 종료합니다. |
| `cpus` | CPU별 온라인 상태, BSP 타이머 틱, AP 유휴 루프, TLB shootdown IPI 카운트. |
| `ls` | 메모리 내 VFS를 나열합니다. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | 디렉터리 생성, 파일 쓰기/읽기, 메모리 내 VFS 나열, 저장 바이트 제한. |
| `run N` | 사용자 프로그램 `N`을 자체 주소 공간에서 시작합니다(아래 참조). |
| `churn N` | 페이지 테이블 회수를 시험하기 위해 `N`개 프로세스를 생성하고 수거합니다. |
| `echo X` | `X`를 출력합니다. |
| `panic` | `#UD`와 커널 panic 경로를 트리거합니다(부팅 테스트에서 사용). |
| `halt` | QEMU debug-exit 장치를 통해 커널을 중지합니다. |

### `run N` 데모 프로그램

| N | 데모 | 시험 내용 |
|---|---|---|
| 0 | `hello` | Ring 3 진입, `write` 시스템 콜, `exit`. |
| 1 | `fault` | Ring 3의 잘못된 opcode → `USERFAULT`, 프로세스 종료, 셸 생존. |
| 2 | `spin` | 선점 가능한 ring 3 프로세스 두 개가 타이머 틱을 누적. |
| 3 | `file` | 내장 파일과 VFS 게시 파일에 대한 `open`/`read`. |
| 4 | `nocap` | 기능 마스크가 `open`을 거부. |
| 5 | `peek` | 슈퍼바이저 전용 커널 메모리에 대한 사용자 읽기 실패(`CR2=0x100000`). |
| 6 | `read0` | 비차단 콘솔 읽기가 0바이트 반환. |
| 7 | `fork` | 부모/자식 분기가 분리된 fork. |
| 8 | `exec` | `exec`가 프로세스 이미지를 내장 blob으로 교체. |
| 9 | `syscall`/`sysret` | CPU별 GS 상태를 사용하는 `syscall` 명령 경로. |
| 10 | `waitfork` | 부모가 `wait`에서 블록되고 자식 종료 상태를 수거. |
| 11 | `fdops` | 호스팅 VFS에서 `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink`. |
| 12 | `loader` | `argv`/`envp`와 함께 로드되는 정적 ELF64 `init.elf`. |
| 13 | `cow` | 쓰기 시 복사 `fork`: 자식은 `C`를, 부모는 여전히 `A`를 봅니다. |

## CLI 참조

`bloodos <명령> [args...]`는 호스트의 일반 프로세스로 실행됩니다.

| 명령 | 설명 |
|---|---|
| `bloodos version` | `bloodOS <version> (<stage>)`를 출력합니다. |
| `bloodos info` | 프로세스 요약: 버전, 단계, 툴체인, cwd, argv/env 개수, Unix 시간, `kernel none`. |
| `bloodos env [name]` | 환경을 `NAME=value` 줄로 나열하거나 변수 하나를 출력합니다(실패 시 `not set: <name>`). |
| `bloodos path join <base> <child> ...` | 중복 구분자 없이 경로 세그먼트를 결합합니다. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | 경로 분해. |
| `bloodos path normalize <value>` | `.`, `..`, 반복 구분자를 축약하며 루트에서 멈춥니다. |
| `bloodos stat <path>` | `size <n> bytes (<human>)` 또는 `missing: <path>`를 출력합니다. |
| `bloodos ls [path]` | 디렉터리를 나열하며 디렉터리는 `/`로 표시합니다. |
| `bloodos cat <path>` | 파일을 출력합니다. |
| `bloodos wc <path>` | `<lines> <words> <bytes> <name>`을 출력합니다. |
| `bloodos sysinfo` | 호스트 사실: OS, cwd, home, shell, tmpdir, env 개수, PATH 항목, Unix 시간, `kernel none`. |
| `bloodos vfs demo` | 메모리 내 VFS 데모: 쓰기, 읽기, 나열, 제거. |
| `bloodos proc demo` | 프로세스 테이블 데모: 생성, 상태, 종료, 수거. |
| `bloodos alloc-sim` | 최초 적합 할당자 데모: 분할, 해제, 재사용, 병합. |
| `bloodos sched-sim [quantum] [work...]` | 라운드 로빈 스케줄러 시뮬레이션(기본 quantum 2, 부하 `7 4 5`). |
| `bloodos syscall-sim` | Linux x86-64 번호와 errno 형태를 사용하는 시스템 콜 디스패치 시뮬레이션. |
| `bloodos ring-sim` | 고정 용량 링 버퍼 데모: 채우기, 덮어쓰기, 엿보기, 비우기. |
| `bloodos shell [script]` | `\|` 파이프라인이 있는 스크립트 줄을 실행하고, 스크립트가 없으면 stdin을 읽습니다. |
| `bloodos grep <needle>` | `<needle>`을 포함하는 파이프 입력 줄을 필터링합니다. |
| `bloodos count` | 파이프 입력 줄 수를 셉니다. |
| `bloodos help` | 사용법, 옵션, 예제를 출력합니다. |

**전역 옵션**

| 옵션 | 의미 |
|---|---|
| `-h`, `--help` | 도움말 표시. |
| `-V`, `--version` | 버전 표시. |
| `-o`, `--output <file>` | 명령 출력을 stdout 대신 파일에 씁니다. |
| `-c`, `--command <script>` | 파이프라인이 있는 셸 스크립트 줄을 실행합니다. 예: `bloodos -c 'env \| grep PATH \| count'`. |

> **참고:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo`, `proc demo`는 일반 메모리 위의 사용자 공간 프로토타입/시뮬레이션입니다. 실제 스케줄러, 할당자, VFS는 부팅 가능한 커널 이미지 내부에 있습니다.

## 저장소 구조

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

## 테스트 및 CI

**사용자 공간**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Linux 워크플로(`.github/workflows/linux.yml`)는 위의 모든 단계를 실행하고 네이티브 `bloodos` 바이너리를 빌드하며 `ubuntu-latest`에서 통합 스위트를 실행합니다.

**커널**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

커널 워크플로(`.github/workflows/kernel.yml`)는 커널 패키지를 검사하고 lint한 뒤 `kernel.elf`와 `bloodos.iso`를 빌드하고, ISO를 `-smp 2`로 QEMU에서 부팅합니다. 부팅 스크립트는 ring 3 출력, 기능 거부, 사용자 오류 복구, fork/exec, `syscall`/`sysret`, `wait`, FD 표면, `argv`/`envp`를 포함한 ELF64 로딩, COW 격리, 양방향 VFS 가시성, 페이지 테이블 회수(`churn 30`), AP TLB shootdown IPI와 함께 두 CPU 온라인, 마지막 `#UD` panic 경로를 검증합니다.

## 로드맵

| 단계 | 목표 | 상태 |
|---|---|---|
| 0 | 사용자 공간 유틸리티와 라이브러리 계층 | 기본 버전 `0.1.0`; 순수 Blood CLI와 핵심 모듈 |
| 1 | 사용자 공간 코어와 커널 인접 프로토타입 | VFS, 프로세스 테이블, 호스트 사실, 셸 파이프라인, 할당자/링/스케줄러/시스템 콜 시뮬레이션 |
| 커널 브링업 | 프로세스, 메모리, SMP 기반을 갖춘 부팅 가능한 x86-64 커널 | **`main`에 있음(미출시):** ring 3, 시스템 콜, COW fork, 정적 ELF64, 호스팅 VFS, 페이지 회수, AP 시작, TLB shootdown IPI |
| Linux ABI 호환 | 수정되지 않은 정적 Linux 바이너리 실행 | 미시작; 시스템 콜 표면과 로더 격차가 남아 있음 |

전체 단계, 종료 기준, 차단 요소는 [docs/ROADMAP.md](../../docs/ROADMAP.md)에 있습니다. 현재 우선순위는 LAPIC 타이머가 공급하는 CPU별 실행 큐, 더 풍부한 VFS/저장소, 동적 ELF 지원, 더 강력한 할당량/회계입니다.

## 제한 사항

**툴체인 격차 (Blood 0.0.30)**

- freestanding/베어메탈 타깃 없음; Blood는 호스트 플랫폼을 대상으로 하며 런타임을 링크합니다.
- 디스크립터 테이블, 트랩, 페이지 테이블 또는 `syscall` 진입을 위한 인라인 어셈블리나 특권 내장 함수 없음.
- MMIO, 페이지 테이블, 디스크립터 구조를 위한 휘발성/불안전 원시 메모리 모델 없음.
- 할당 없는 런타임 모드 없음; 따라서 커널 자료 구조는 고정 크기 풀을 사용합니다.
- 원시 시스템 콜 ABI 또는 사용자 지정 진입/링커 레이아웃 제어 없음.

이러한 격차 때문에 커널은 `kernel/package.blood`에 명시적 FFI 기호 목록을 둔 최소 어셈블리/C 하드웨어 경계(`boot/`)를 사용합니다; Blood는 여전히 커널 정책 계층입니다.

**현재 커널 한계**

- **SMP:** AP는 온라인 상태이며 자체 LAPIC 타이머 틱을 받고 TLB shootdown IPI를 처리하지만, 실행 큐와 스케줄러는 여전히 BSP 전용입니다; AP에서 사용자 작업이 실행되지 않으며 CPU별 실행 큐는 아직 구현되지 않았습니다.
- **ELF:** 정적 `ET_EXEC` x86-64만 지원 — `PT_INTERP`, 동적 링크, 재배치, ASLR 없음; `argv`/`envp`는 4개 × 32바이트로 제한됩니다.
- **저장소와 VFS:** 휘발성 메모리만 사용 — 블록 드라이버나 영구 파일 시스템 없음. 셸 VFS는 디렉터리 인식 경로, 바이트 할당량, 바이트 회계를 갖춘 8개 항목을 보관합니다; 호스팅 사용자 파일 테이블은 평면(디렉터리 없음)이며 12 × 8 KiB로 고정됩니다.
- **메모리와 할당량:** 고정 풀(슬롯, 영역, FD, 페이지 테이블 페이지)과 기본 기능 마스크, 셸 VFS 바이트 할당량; 프로세스별 바이트 회계, 요구 페이징, 시그널 없음.
- **오류:** 사용자 오류는 프로세스를 종료하고, 커널 오류는 panic 후 정지합니다.
- **커널 힙:** Blood 힙은 커널 내에서 사용할 수 없습니다; 커널 구조는 정적 풀을 사용합니다.
- **Linux ABI:** 미구현. 커널은 자체 시스템 콜 번호 1–12를 사용하며, `syscallsim`은 Linux 번호 디스패치 테이블만 시뮬레이션합니다.

전체 격차 기록은 [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md), [docs/BUGS.md](../../docs/BUGS.md)에 있습니다.

## 기여

이슈와 풀 리퀘스트를 환영합니다. PR을 열기 전에:

1. 사용자 공간 게이트를 실행하세요(`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. 커널 변경의 경우 커널 check/lint와 QEMU 부팅 테스트를 실행하거나 `Kernel` 워크플로 통과를 확인하세요.
3. 주장을 코드와 테스트에 연결하세요; Blood 0.0.30이 표현할 수 없는 것은 복사하거나 빌려온 코드로 우회하지 말고 [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md)에 기록하세요.
4. Linux 커널이나 다른 프로젝트에서 복사한 코드를 추가하지 마세요; Linux는 인터페이스 형태에 대한 읽기 전용 참고 자료로만 연구합니다.

## 라이선스

이 저장소의 원본 코드에 대해 MIT — [LICENSE](../../LICENSE)를 참조하세요. Linux 커널은 시스템 콜 계층이 어떻게 구성되는지에 대한 읽기 전용 참고 자료로만 연구됩니다; 여기서 커널 소스 코드는 복사, 이식, 재배포되지 않으며 Linux 커널의 라이선스는 이 코드에 적용되지 않습니다.
