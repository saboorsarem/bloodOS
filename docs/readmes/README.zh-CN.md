<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — 用 Blood 编写的分阶段 x86-64 操作系统项目" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="许可证：MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **一个用 Blood 编写的分阶段操作系统项目。**<br>
  纯 Blood 的用户态 CLI 与库层，以及可启动的 x86-64 内核镜像，支持 ring 3 进程、COW fork、静态 ELF64 加载器、内存 VFS 与 SMP 启动。
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="bloodOS 封面 — 可启动的 x86-64 内核、ring 3、COW fork、静态 ELF64、SMP 启动" width="100%">
</p>

## 语言

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <strong>简体中文</strong> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="在 X 上关注我"></a>
</p>

> **项目状态：实验性（`0.1.0`，尚未发布带标签的版本）。** `main` 包含正在进行的內核启动工作与第一阶段用户态核心。内核可在 QEMU 中启动并通过脚本化的 CI 启动测试，但**还不是一个可用的操作系统**：调度器仅在 BSP 上运行单个运行队列，存储是易失的，ELF 加载器仅支持静态 `ET_EXEC` 镜像，内核错误会触发 panic。参见[限制](#限制)与 [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md)。

## 目录

- [概述](#概述)
- [当前能力](#当前能力)
- [快速开始](#快速开始)
- [内核 Shell](#内核-shell)
- [CLI 参考](#cli-参考)
- [仓库结构](#仓库结构)
- [测试与 CI](#测试与-ci)
- [路线图](#路线图)
- [限制](#限制)
- [贡献](#贡献)
- [许可证](#许可证)

## 概述

bloodOS 尝试用 [Blood](https://github.com/anomalyco/blood) 0.0.29 构建一个操作系统，并明确说明该工具链能表达什么、不能表达什么。仓库按阶段组织，每个阶段都有可检查的退出标准：

1. **用户态基线（`src/`）** — 可用的 `bloodos` CLI、库模块与 48 个 VM 测试。这些代码是纯 Blood，无外部依赖，也不使用 FFI。
2. **用户态核心与原型（`src/`）** — 内存 VFS、进程表、主机事实层、shell/管道引擎，以及可测试的内核形态数据结构原型（首次适应分配器、环形缓冲区、轮转调度器、系统调用分发表）。
3. **可启动内核的 bring-up（`boot/`、`kernel/`、`user/`）** — 真实的内核镜像，通过 GRUB multiboot ISO 在 QEMU 中启动。内核策略——串口 shell、命令分发、内存 VFS 与线程决策——由 Blood 实现。硬件边界（启动桩、描述符表、异常/定时器桩、上下文切换与运行时 shim）刻意保持为少量汇编/C，因为 Blood 0.0.29 没有 freestanding 目标、内联汇编或易失性原始内存访问。

项目将两件事分开：**用户态 `bloodos` CLI** 是普通的主机进程，报告 `kernel none`；**内核镜像** 是由 `kernel/` 与 `boot/` 构建的独立产物。

## 当前能力

### 用户态（`bloodos` CLI）

- **纯 Blood、零依赖** — `blood pkg lock` 报告零个已验证依赖；`src/` 中没有 C、Rust、TypeScript、Node 或 FFI。
- **14 个库模块**，涵盖路径、参数解析、环境访问、文件操作、进程信息、版本元数据、内存 VFS、进程表、主机事实、shell 管道、分配器、环形缓冲区、调度器与系统调用分发模拟。
- **48 个 VM 测试**，针对 Blood 的确定性内存层运行，另有 shell 集成测试套件。
- **脚本化管道**，通过 `bloodos -c 'env | grep PATH | count'` 或 `bloodos shell`。

### 可启动的 x86-64 内核

- **启动与 shell** — GRUB multiboot ISO → 32→64 位长模式跳板 → Blood 内核入口；COM1 串口 shell，内核内命令分发。
- **定时器与抢占式调度** — IDT 向量 32 上的 100 Hz PIT；每 5 个 tick 在内核线程与 ring 3 进程之间轮转调度。
- **异常与错误隔离** — IDT 向量 0–31 在停机前打印向量、名称、错误码与 RIP（`#PF` 还打印 CR2）；用户态错误会终止违规进程（`status 139`）并将控制权交还 shell。
- **Ring 3 进程** — 每进程页表，内核映射仅限监督者；`0x40000000` 处有专用用户区；TSS 栈切换；可抢占的用户槽位；每进程能力掩码（`console`、`vfs`、`ticks`）与固定配额。
- **系统调用** — 同时支持 `int 0x80` 与 `syscall`/`sysret`（含 `swapgs` 与每 CPU GS 状态）：`write`、`exit`、`ticks`、`read`、`open`（含 `O_CREAT`）、`close`、`fork`、`exec`、`yield`、`wait`、`readdir`、`unlink`。
- **写时复制 `fork`** — 基于引用计数 16 MiB 页池的 4 KiB 页表；写入共享页会触发陷阱并复制；退出时回收页表与页面（`churn 30`）。
- **静态 ELF64 加载器** — `exec` 从托管 VFS 加载 `ET_EXEC` 镜像，传递 `argc`、`argv` 与 `envp`；构建时将 `user/init.S` 汇编为真正的静态 `init.elf`。
- **内存 VFS 与用户 FD** — Blood shell 的 VFS 支持目录（创建/写入时校验父目录），执行可配置的字节配额（`vfs quota <bytes>`），并在 `vfs list` 中报告已用/容量字节；它把文件发布到托管表（12 个文件 × 8 KiB），用户的 `open`/`read`/`write`/`readdir`/`unlink` 在其中操作，shell 的 `vfs read`/`vfs list` 也能看到用户创建的文件。
- **SMP bring-up** — 解析 ACPI MADT、启用 x2APIC、通过 `boot/ap_trampoline.S` 以 INIT-SIPI-SIPI 启动 AP、每 CPU 状态与 TLB shootdown IPI（向量 `0x81`）；自旋锁保护页池、页表池与托管 VFS 表。AP 运行各自的 LAPIC 定时器并维护独立的每 CPU tick 计数，但调度器运行队列仍留在 BSP。
- **CI 验证启动** — `Kernel` 工作流构建内核与 ISO，以 `-smp 2` 在 QEMU 中启动，并断言脚本化会话（ring 3 演示、fork/exec/ELF、COW、FD 表面、VFS 往返、churn、SMP 上线/IPI、panic 路径）。

### 状态一览

| | |
|---|---|
| 版本 | `0.1.0`（实验性；尚无带标签版本） |
| 用户态 CLI | 纯 Blood 0.0.29，零依赖，48 个 VM 测试 |
| 内核镜像 | 可启动的 x86-64 `kernel.elf` / GRUB ISO；Blood 内核 + 最小启动边界 |
| 内核 CI | Check、lint、构建、ISO、脚本化 QEMU 启动（`-smp 2`） |
| 许可证 | MIT（仅原创代码 — 见[许可证](#许可证)） |

## 快速开始

### 前置条件

- **Blood 0.0.29**（固定于 `package.blood` 与 `kernel/package.blood`）
- **Clang/LLD**（Clang 16+），用于原生链接与内核汇编
- **内核镜像需要：** QEMU（`qemu-system-x86_64`），以及构建 ISO 所需的 `grub-mkrescue`（`grub-pc-bin`、`xorriso`、`mtools`）

安装 Blood 0.0.29：

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### 构建并运行用户态 CLI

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

`bloodos info` 报告构建阶段，并明确说明用户态 CLI 不是内核：

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### 构建并启动内核

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

预期的初始串口输出：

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

`scripts/run-qemu.sh` 运行脚本化会话，若未出现所有预期标记则失败（ring 3 hello/错误/能力检查、fork、exec、ELF 加载器、`syscall`/`sysret`、waitpid、FD 操作、COW fork、双向 VFS、churn、SMP 上线/IPI、内核 panic）。

## 内核 Shell

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="QEMU 中的 bloodOS 内核 Shell：help 输出与 COM1 上的 bloodOS> 提示符" width="100%">
</p>

<p align="center">
  <sub>QEMU 串口控制台 — <code>help</code> 输出与 COM1 上的 <code>bloodOS&gt;</code> 提示符。</sub>
</p>

内核 shell 从 COM1 读取行。运行 `help` 查看完整命令列表。

| 命令 | 描述 |
|---|---|
| `help` | 打印 shell 命令列表。 |
| `status` | 内核启动状态、定时器、调度器、CPU、用户态与 VFS 摘要。 |
| `ticks` | 打印 PIT 定时器 tick 计数。 |
| `ps` | 打印线程表：索引、PID、类型、状态、tick、工作计数、退出码、能力、名称。 |
| `spawn` / `kill N` | 启动一个工作内核线程 / 终止索引为 `N` 的线程。 |
| `cpus` | 每 CPU 上线状态、BSP 定时器 tick、AP 空闲循环与 TLB shootdown IPI 计数。 |
| `ls` | 列出内存 VFS。 |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | 创建目录、写入/读取文件、列出内存 VFS，并限制其存储字节数。 |
| `run N` | 在独立地址空间中启动用户程序 `N`（见下文）。 |
| `churn N` | 创建并回收 `N` 个进程，以测试页表回收。 |
| `echo X` | 打印 `X`。 |
| `panic` | 触发 `#UD` 与内核 panic 路径（供启动测试使用）。 |
| `halt` | 通过 QEMU debug-exit 设备停止内核。 |

### `run N` 演示程序

| N | 演示 | 测试内容 |
|---|---|---|
| 0 | `hello` | Ring 3 入口、`write` 系统调用、`exit`。 |
| 1 | `fault` | Ring 3 中的无效操作码 → `USERFAULT`，进程被终止，shell 存活。 |
| 2 | `spin` | 两个可抢占的 ring 3 进程累计定时器 tick。 |
| 3 | `file` | 对内置文件与 VFS 发布文件执行 `open`/`read`。 |
| 4 | `nocap` | 能力掩码拒绝 `open`。 |
| 5 | `peek` | 用户读取仅监督者可访问的内核内存失败（`CR2=0x100000`）。 |
| 6 | `read0` | 非阻塞控制台读取返回 0 字节。 |
| 7 | `fork` | 父子分支独立的 fork。 |
| 8 | `exec` | `exec` 用内置 blob 替换进程镜像。 |
| 9 | `syscall`/`sysret` | 带每 CPU GS 状态的 `syscall` 指令路径。 |
| 10 | `waitfork` | 父进程在 `wait` 中阻塞，回收子进程退出状态。 |
| 11 | `fdops` | 在托管 VFS 上执行 `open(O_CREAT)`、`write`、`read`、`readdir`、`unlink`。 |
| 12 | `loader` | 加载带 `argv`/`envp` 的静态 ELF64 `init.elf`。 |
| 13 | `cow` | 写时复制 `fork`：子进程看到 `C`，父进程仍看到 `A`。 |

## CLI 参考

`bloodos <命令> [args...]` 作为主机上的普通进程运行。

| 命令 | 描述 |
|---|---|
| `bloodos version` | 打印 `bloodOS <version> (<stage>)`。 |
| `bloodos info` | 进程摘要：版本、阶段、工具链、cwd、argv/env 数量、Unix 时间、`kernel none`。 |
| `bloodos env [name]` | 以 `NAME=value` 行列出环境，或打印单个变量（失败时输出 `not set: <name>`）。 |
| `bloodos path join <base> <child> ...` | 连接路径段，避免重复分隔符。 |
| `bloodos path dirname \| basename \| ext \| stem <value>` | 路径分解。 |
| `bloodos path normalize <value>` | 折叠 `.`、`..` 与重复分隔符；到根为止。 |
| `bloodos stat <path>` | 打印 `size <n> bytes (<human>)` 或 `missing: <path>`。 |
| `bloodos ls [path]` | 列出目录，目录以 `/` 标记。 |
| `bloodos cat <path>` | 打印文件。 |
| `bloodos wc <path>` | 打印 `<lines> <words> <bytes> <name>`。 |
| `bloodos sysinfo` | 主机事实：OS、cwd、home、shell、tmpdir、env 数量、PATH 条目、Unix 时间、`kernel none`。 |
| `bloodos vfs demo` | 内存 VFS 演示：写入、读取、列出、删除。 |
| `bloodos proc demo` | 进程表演示：创建、状态、退出、回收。 |
| `bloodos alloc-sim` | 首次适应分配器演示：分割、释放、复用、合并。 |
| `bloodos sched-sim [quantum] [work...]` | 轮转调度器模拟（默认 quantum 2，负载 `7 4 5`）。 |
| `bloodos syscall-sim` | 使用 Linux x86-64 编号与 errno 形态的系统调用分发模拟。 |
| `bloodos ring-sim` | 固定容量环形缓冲区演示：填满、覆盖、查看、排空。 |
| `bloodos shell [script]` | 运行带 `\|` 管道的脚本行；未提供脚本时读取 stdin。 |
| `bloodos grep <needle>` | 过滤包含 `<needle>` 的管道输入行。 |
| `bloodos count` | 统计管道输入行数。 |
| `bloodos help` | 打印用法、选项与示例。 |

**全局选项**

| 选项 | 含义 |
|---|---|
| `-h`, `--help` | 显示帮助。 |
| `-V`, `--version` | 显示版本。 |
| `-o`, `--output <file>` | 将命令输出写入文件而非 stdout。 |
| `-c`, `--command <script>` | 运行带管道的 shell 脚本行，例如 `bloodos -c 'env \| grep PATH \| count'`。 |

> **注意：** `sched-sim`、`alloc-sim`、`ring-sim`、`syscall-sim`、`vfs demo` 与 `proc demo` 是普通内存上的用户态原型/模拟。真正的调度器、分配器与 VFS 位于可启动内核镜像中。

## 仓库结构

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

## 测试与 CI

**用户态**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Linux 工作流（`.github/workflows/linux.yml`）运行上述全部内容，构建原生 `bloodos` 二进制并在 `ubuntu-latest` 上执行集成测试套件。

**内核**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

内核工作流（`.github/workflows/kernel.yml`）对内核包执行 check 与 lint，构建 `kernel.elf` 与 `bloodos.iso`，然后以 `-smp 2` 在 QEMU 中启动 ISO。启动脚本断言 ring 3 输出、能力拒绝、用户错误恢复、fork/exec、`syscall`/`sysret`、`wait`、FD 表面、带 `argv`/`envp` 的 ELF64 加载、COW 隔离、双向 VFS 可见性、页表回收（`churn 30`）、双 CPU 上线及 AP TLB shootdown IPI，以及最终的 `#UD` panic 路径。

## 路线图

| 阶段 | 目标 | 状态 |
|---|---|---|
| 0 | 用户态工具与库层 | 基线版本 `0.1.0`；纯 Blood CLI 与核心模块 |
| 1 | 用户态核心与内核邻近原型 | VFS、进程表、主机事实、shell 管道、分配器/环形缓冲/调度器/系统调用模拟 |
| 内核 bring-up | 具备进程、内存与 SMP 基础的可启动 x86-64 内核 | **在 `main` 上（未发布）：** ring 3、系统调用、COW fork、静态 ELF64、托管 VFS、页面回收、AP 启动与 TLB shootdown IPI |
| Linux ABI 兼容 | 运行未修改的静态 Linux 二进制 | 未开始；系统调用表面与加载器仍有缺口 |

完整阶段、退出标准与阻塞项见 [docs/ROADMAP.md](../../docs/ROADMAP.md)。当前优先事项是由 LAPIC 定时器驱动的每 CPU 运行队列、更丰富的 VFS/存储、动态 ELF 支持以及更严格的配额/记账。

## 限制

**工具链缺口（Blood 0.0.29）**

- 没有 freestanding/裸机目标；Blood 面向主机平台并链接运行时。
- 没有用于描述符表、陷阱、页表或 `syscall` 入口的内联汇编或特权内建函数。
- 没有用于 MMIO、页表或描述符结构的易失性/不安全原始内存模型。
- 没有无分配运行时模式；因此内核数据结构使用固定大小的池。
- 没有原始系统调用 ABI 或自定义入口/链接布局控制。

这些缺口正是内核使用最小汇编/C 硬件边界（`boot/`）并在 `kernel/package.blood` 中显式列出 FFI 符号的原因；Blood 仍然是内核策略层。

**当前内核限制**

- **SMP：** AP 已上线，接收自己的 LAPIC 定时器 tick 并处理 TLB shootdown IPI，但运行队列与调度器仍仅在 BSP；AP 上不运行用户工作，每 CPU 运行队列尚未实现。
- **ELF：** 仅支持静态 `ET_EXEC` x86-64 — 不支持 `PT_INTERP`、动态链接、重定位或 ASLR；`argv`/`envp` 上限为 4 项 × 32 字节。
- **存储与 VFS：** 仅易失内存 — 没有块驱动或持久文件系统。shell VFS 有 8 个条目，支持目录感知路径、字节配额与字节记账；托管用户文件表为扁平结构（无目录），固定为 12 × 8 KiB。
- **内存与配额：** 固定池（槽位、区域、FD、页表页）配基本能力掩码与 shell VFS 字节配额；没有每进程字节记账、按需分页或信号。
- **错误：** 用户错误终止进程；内核错误触发 panic 并停机。
- **内核堆：** Blood 堆无法在内核中使用；内核结构使用静态池。
- **Linux ABI：** 未实现。内核使用自己的系统调用号 1–12；`syscallsim` 仅模拟 Linux 编号的分发表。

完整缺口记录见 [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md)、[docs/BOOT.md](../../docs/BOOT.md) 与 [docs/BUGS.md](../../docs/BUGS.md)。

## 贡献

欢迎 issue 与 pull request。提交 PR 前：

1. 运行用户态检查（`blood check`、`blood lint src/`、`blood test --engine vm --all-reaching`、`bash tests/integration.sh ./bloodos`）。
2. 内核改动请运行内核 check/lint 与 QEMU 启动测试，或确认 `Kernel` 工作流通过。
3. 让声明与代码和测试保持一致；如果 Blood 0.0.29 无法表达某事，请在 [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) 中记录，而不是用复制或借用的代码绕过。
4. 不要添加从 Linux 内核或其他项目复制的代码；Linux 仅作为接口形态的只读参考进行研究。

## 许可证

本仓库原创代码采用 MIT — 见 [LICENSE](../../LICENSE)。Linux 内核仅作为系统调用层形态的只读参考进行研究；此处不复制、移植或再分发任何内核源码，Linux 内核许可证也不延伸至本代码。
