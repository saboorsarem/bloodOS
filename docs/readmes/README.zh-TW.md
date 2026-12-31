<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — 以 Blood 撰寫的分階段 x86-64 作業系統專案" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="授權：MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **一個以 Blood 撰寫的分階段作業系統專案。**<br>
  純 Blood 的使用者態 CLI 與函式庫層，以及可開機的 x86-64 核心映像，支援 ring 3 行程、COW fork、靜態 ELF64 載入器、記憶體 VFS 與 SMP 啟動。
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="bloodOS 封面 — 可開機的 x86-64 核心、ring 3、COW fork、靜態 ELF64、SMP 啟動" width="100%">
</p>

## 語言

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <strong>繁體中文</strong> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="在 X 上追蹤我"></a>
</p>

> **專案狀態：實驗性（`0.1.0`，尚未有標籤版本）。** `main` 包含進行中的核心啟動工作與第一階段使用者態核心。核心可在 QEMU 中開機並通過腳本化的 CI 開機測試，但**還不是可用的作業系統**：排程器僅在 BSP 上執行單一執行佇列，儲存是易失的，ELF 載入器僅支援靜態 `ET_EXEC` 映像，核心錯誤會觸發 panic。參見[限制](#限制)與 [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md)。

## 目錄

- [概觀](#概觀)
- [目前能力](#目前能力)
- [快速開始](#快速開始)
- [核心 Shell](#核心-shell)
- [CLI 參考](#cli-參考)
- [儲存庫結構](#儲存庫結構)
- [測試與 CI](#測試與-ci)
- [路線圖](#路線圖)
- [限制](#限制)
- [貢獻](#貢獻)
- [授權](#授權)

## 概觀

bloodOS 嘗試以 [Blood](https://github.com/anomalyco/blood) 0.0.29 建構作業系統，並明確說明工具鏈能表達什麼、不能表達什麼。儲存庫依階段組織，每個階段都有可檢查的退出條件：

1. **使用者態基線（`src/`）** — 可用的 `bloodos` CLI、函式庫模組與 48 個 VM 測試。這些程式碼是純 Blood，沒有外部相依，也不使用 FFI。
2. **使用者態核心與原型（`src/`）** — 記憶體 VFS、行程表、主機事實層、shell/管線引擎，以及可測試的核心形態資料結構原型（首次適應配置器、環形緩衝區、輪轉排程器、系統呼叫分派表）。
3. **可開機核心的 bring-up（`boot/`、`kernel/`、`user/`）** — 真實的核心映像，透過 GRUB multiboot ISO 在 QEMU 中開機。核心策略——序列埠 shell、命令分派、記憶體 VFS 與執行緒決策——由 Blood 實作。硬體邊界（開機樁、描述符表、例外/計時器樁、內容切換與執行期 shim）刻意保持為少量組譯/C，因為 Blood 0.0.29 沒有 freestanding 目標、內嵌組譯或易失性原始記憶體存取。

專案將兩件事分開：**使用者態 `bloodos` CLI** 是一般主機行程，回報 `kernel none`；**核心映像** 是由 `kernel/` 與 `boot/` 建置的獨立產物。

## 目前能力

### 使用者態（`bloodos` CLI）

- **純 Blood、零相依** — `blood pkg lock` 回報零個已驗證相依；`src/` 中沒有 C、Rust、TypeScript、Node 或 FFI。
- **14 個函式庫模組**，涵蓋路徑、引數解析、環境存取、檔案操作、行程資訊、版本中繼資料、記憶體 VFS、行程表、主機事實、shell 管線、配置器、環形緩衝區、排程器與系統呼叫分派模擬。
- **48 個 VM 測試**，針對 Blood 的確定性記憶體層執行，另有 shell 整合測試套件。
- **腳本化管線**，透過 `bloodos -c 'env | grep PATH | count'` 或 `bloodos shell`。

### 可開機的 x86-64 核心

- **開機與 shell** — GRUB multiboot ISO → 32→64 位元長模式跳板 → Blood 核心進入點；COM1 序列埠 shell，核心內命令分派。
- **計時器與搶佔式排程** — IDT 向量 32 上的 100 Hz PIT；每 5 個 tick 在核心執行緒與 ring 3 行程之間輪轉排程。
- **例外與錯誤隔離** — IDT 向量 0–31 在停止前列印向量、名稱、錯誤碼與 RIP（`#PF` 另列印 CR2）；使用者態錯誤會終止違規行程（`status 139`）並將控制權交還 shell。
- **Ring 3 行程** — 每行程頁表，核心對映僅限監督者；`0x40000000` 處有專用使用者區；TSS 堆疊切換；可搶佔的使用者槽位；每行程能力遮罩（`console`、`vfs`、`ticks`）與固定配額。
- **系統呼叫** — 同時支援 `int 0x80` 與 `syscall`/`sysret`（含 `swapgs` 與每 CPU GS 狀態）：`write`、`exit`、`ticks`、`read`、`open`（含 `O_CREAT`）、`close`、`fork`、`exec`、`yield`、`wait`、`readdir`、`unlink`。
- **寫時複製 `fork`** — 以參照計數 16 MiB 頁池為基礎的 4 KiB 頁表；寫入共享頁會觸發陷阱並複製；結束時回收頁表與頁面（`churn 30`）。
- **靜態 ELF64 載入器** — `exec` 從託管 VFS 載入 `ET_EXEC` 映像，傳遞 `argc`、`argv` 與 `envp`；建置時將 `user/init.S` 組譯為真正的靜態 `init.elf`。
- **記憶體 VFS 與使用者 FD** — Blood shell 的 VFS 支援目錄（建立/寫入時驗證父目錄），執行可設定的位元組配額（`vfs quota <bytes>`），並在 `vfs list` 中回報已用/容量位元組；它將檔案發佈到託管表（12 個檔案 × 8 KiB），使用者的 `open`/`read`/`write`/`readdir`/`unlink` 在其中操作，shell 的 `vfs read`/`vfs list` 也能看到使用者建立的檔案。
- **SMP bring-up** — 解析 ACPI MADT、啟用 x2APIC、透過 `boot/ap_trampoline.S` 以 INIT-SIPI-SIPI 啟動 AP、每 CPU 狀態與 TLB shootdown IPI（向量 `0x81`）；自旋鎖保護頁池、頁表池與託管 VFS 表。AP 執行各自的 LAPIC 計時器並維護獨立的每 CPU tick 計數，但排程器執行佇列仍留在 BSP。
- **CI 驗證開機** — `Kernel` 工作流程建置核心與 ISO，以 `-smp 2` 在 QEMU 中開機，並斷言腳本化會話（ring 3 示範、fork/exec/ELF、COW、FD 表面、VFS 往返、churn、SMP 上線/IPI、panic 路徑）。

### 狀態一覽

| | |
|---|---|
| 版本 | `0.1.0`（實驗性；尚無標籤版本） |
| 使用者態 CLI | 純 Blood 0.0.29，零相依，48 個 VM 測試 |
| 核心映像 | 可開機的 x86-64 `kernel.elf` / GRUB ISO；Blood 核心 + 最小開機邊界 |
| 核心 CI | Check、lint、建置、ISO、腳本化 QEMU 開機（`-smp 2`） |
| 授權 | MIT（僅原創程式碼 — 見[授權](#授權)） |

## 快速開始

### 前置條件

- **Blood 0.0.29**（固定於 `package.blood` 與 `kernel/package.blood`）
- **Clang/LLD**（Clang 16+），用於原生連結與核心組譯
- **核心映像需要：** QEMU（`qemu-system-x86_64`），以及建置 ISO 所需的 `grub-mkrescue`（`grub-pc-bin`、`xorriso`、`mtools`）

安裝 Blood 0.0.29：

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### 建置並執行使用者態 CLI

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

`bloodos info` 回報建置階段，並明確說明使用者態 CLI 不是核心：

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### 建置並啟動核心

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

預期的初始序列埠輸出：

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

`scripts/run-qemu.sh` 執行腳本化會話，若未出現所有預期標記則失敗（ring 3 hello/錯誤/能力檢查、fork、exec、ELF 載入器、`syscall`/`sysret`、waitpid、FD 操作、COW fork、雙向 VFS、churn、SMP 上線/IPI、核心 panic）。

## 核心 Shell

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="QEMU 中的 bloodOS 核心 Shell：help 輸出與 COM1 上的 bloodOS> 提示字元" width="100%">
</p>

<p align="center">
  <sub>QEMU 序列埠主控台 — <code>help</code> 輸出與 COM1 上的 <code>bloodOS&gt;</code> 提示字元。</sub>
</p>

核心 shell 從 COM1 讀取行。執行 `help` 查看完整命令清單。

| 命令 | 描述 |
|---|---|
| `help` | 列印 shell 命令清單。 |
| `status` | 核心開機狀態、計時器、排程器、CPU、使用者態與 VFS 摘要。 |
| `ticks` | 列印 PIT 計時器 tick 計數。 |
| `ps` | 列印執行緒表：索引、PID、類型、狀態、tick、工作計數、結束碼、能力、名稱。 |
| `spawn` / `kill N` | 啟動一個工作核心執行緒 / 終止索引為 `N` 的執行緒。 |
| `cpus` | 每 CPU 上線狀態、BSP 計時器 tick、AP 閒置迴圈與 TLB shootdown IPI 計數。 |
| `ls` | 列出記憶體 VFS。 |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | 建立目錄、寫入/讀取檔案、列出記憶體 VFS，並限制其儲存位元組數。 |
| `run N` | 在獨立位址空間中啟動使用者程式 `N`（見下文）。 |
| `churn N` | 建立並回收 `N` 個行程，以測試頁表回收。 |
| `echo X` | 列印 `X`。 |
| `panic` | 觸發 `#UD` 與核心 panic 路徑（供開機測試使用）。 |
| `halt` | 透過 QEMU debug-exit 裝置停止核心。 |

### `run N` 示範程式

| N | 示範 | 測試內容 |
|---|---|---|
| 0 | `hello` | Ring 3 進入點、`write` 系統呼叫、`exit`。 |
| 1 | `fault` | Ring 3 中的無效操作碼 → `USERFAULT`，行程被終止，shell 存活。 |
| 2 | `spin` | 兩個可搶佔的 ring 3 行程累計計時器 tick。 |
| 3 | `file` | 對內建檔案與 VFS 發佈檔案執行 `open`/`read`。 |
| 4 | `nocap` | 能力遮罩拒絕 `open`。 |
| 5 | `peek` | 使用者讀取僅監督者可存取的核記憶體失敗（`CR2=0x100000`）。 |
| 6 | `read0` | 非阻塞主控台讀取傳回 0 位元組。 |
| 7 | `fork` | 父子分支獨立的 fork。 |
| 8 | `exec` | `exec` 以內建 blob 取代行程映像。 |
| 9 | `syscall`/`sysret` | 帶每 CPU GS 狀態的 `syscall` 指令路徑。 |
| 10 | `waitfork` | 父行程在 `wait` 中阻塞，回收子行程結束狀態。 |
| 11 | `fdops` | 在託管 VFS 上執行 `open(O_CREAT)`、`write`、`read`、`readdir`、`unlink`。 |
| 12 | `loader` | 載入帶 `argv`/`envp` 的靜態 ELF64 `init.elf`。 |
| 13 | `cow` | 寫時複製 `fork`：子行程看到 `C`，父行程仍看到 `A`。 |

## CLI 參考

`bloodos <命令> [args...]` 作為主機上的普通行程執行。

| 命令 | 描述 |
|---|---|
| `bloodos version` | 列印 `bloodOS <version> (<stage>)`。 |
| `bloodos info` | 行程摘要：版本、階段、工具鏈、cwd、argv/env 數量、Unix 時間、`kernel none`。 |
| `bloodos env [name]` | 以 `NAME=value` 行列印環境，或列印單一變數（失敗時輸出 `not set: <name>`）。 |
| `bloodos path join <base> <child> ...` | 連接路徑段，避免重複分隔符。 |
| `bloodos path dirname \| basename \| ext \| stem <value>` | 路徑分解。 |
| `bloodos path normalize <value>` | 摺疊 `.`、`..` 與重複分隔符；至根為止。 |
| `bloodos stat <path>` | 列印 `size <n> bytes (<human>)` 或 `missing: <path>`。 |
| `bloodos ls [path]` | 列出目錄，目錄以 `/` 標記。 |
| `bloodos cat <path>` | 列印檔案。 |
| `bloodos wc <path>` | 列印 `<lines> <words> <bytes> <name>`。 |
| `bloodos sysinfo` | 主機事實：OS、cwd、home、shell、tmpdir、env 數量、PATH 項目、Unix 時間、`kernel none`。 |
| `bloodos vfs demo` | 記憶體 VFS 示範：寫入、讀取、列出、刪除。 |
| `bloodos proc demo` | 行程表示範：建立、狀態、結束、回收。 |
| `bloodos alloc-sim` | 首次適應配置器示範：分割、釋放、重用、合併。 |
| `bloodos sched-sim [quantum] [work...]` | 輪轉排程器模擬（預設 quantum 2，負載 `7 4 5`）。 |
| `bloodos syscall-sim` | 使用 Linux x86-64 編號與 errno 形態的系統呼叫分派模擬。 |
| `bloodos ring-sim` | 固定容量環形緩衝區示範：填滿、覆寫、窺看、排空。 |
| `bloodos shell [script]` | 執行帶 `\|` 管線的腳本行；未提供腳本時讀取 stdin。 |
| `bloodos grep <needle>` | 過濾包含 `<needle>` 的管線輸入行。 |
| `bloodos count` | 計算管線輸入行數。 |
| `bloodos help` | 列印用法、選項與範例。 |

**全域選項**

| 選項 | 意義 |
|---|---|
| `-h`, `--help` | 顯示說明。 |
| `-V`, `--version` | 顯示版本。 |
| `-o`, `--output <file>` | 將命令輸出寫入檔案而非 stdout。 |
| `-c`, `--command <script>` | 執行帶管線的 shell 腳本行，例如 `bloodos -c 'env \| grep PATH \| count'`。 |

> **注意：** `sched-sim`、`alloc-sim`、`ring-sim`、`syscall-sim`、`vfs demo` 與 `proc demo` 是一般記憶體上的使用者態原型/模擬。真正的排程器、配置器與 VFS 位於可開機核心映像中。

## 儲存庫結構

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

## 測試與 CI

**使用者態**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Linux 工作流程（`.github/workflows/linux.yml`）執行上述全部內容，建置原生 `bloodos` 二進位並在 `ubuntu-latest` 上執行整合測試套件。

**核心**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

核心工作流程（`.github/workflows/kernel.yml`）對核心套件執行 check 與 lint，建置 `kernel.elf` 與 `bloodos.iso`，然後以 `-smp 2` 在 QEMU 中啟動 ISO。開機腳本斷言 ring 3 輸出、能力拒絕、使用者錯誤復原、fork/exec、`syscall`/`sysret`、`wait`、FD 表面、帶 `argv`/`envp` 的 ELF64 載入、COW 隔離、雙向 VFS 可見性、頁表回收（`churn 30`）、雙 CPU 上線及 AP TLB shootdown IPI，以及最終的 `#UD` panic 路徑。

## 路線圖

| 階段 | 目標 | 狀態 |
|---|---|---|
| 0 | 使用者態工具與函式庫層 | 基線版本 `0.1.0`；純 Blood CLI 與核心模組 |
| 1 | 使用者態核心與核心鄰近原型 | VFS、行程表、主機事實、shell 管線、配置器/環形緩衝/排程器/系統呼叫模擬 |
| 核心 bring-up | 具備行程、記憶體與 SMP 基礎的可開機 x86-64 核心 | **在 `main` 上（未發佈）：** ring 3、系統呼叫、COW fork、靜態 ELF64、託管 VFS、頁面回收、AP 啟動與 TLB shootdown IPI |
| Linux ABI 相容 | 執行未修改的靜態 Linux 二進位 | 未開始；系統呼叫表面與載入器仍有缺口 |

完整階段、退出條件與阻塞項見 [docs/ROADMAP.md](../../docs/ROADMAP.md)。目前優先事項是由 LAPIC 計時器驅動的每 CPU 執行佇列、更豐富的 VFS/儲存、動態 ELF 支援以及更嚴格的配額/記帳。

## 限制

**工具鏈缺口（Blood 0.0.29）**

- 沒有 freestanding/裸機目標；Blood 面向主機平台並連結執行期。
- 沒有用於描述符表、陷阱、頁表或 `syscall` 進入點的內嵌組譯或特權內建函式。
- 沒有用於 MMIO、頁表或描述符結構的易失性/不安全原始記憶體模型。
- 沒有無配置執行期模式；因此核心資料結構使用固定大小的池。
- 沒有原始系統呼叫 ABI 或自訂進入/連結佈局控制。

這些缺口正是核心使用最小組譯/C 硬體邊界（`boot/`）並在 `kernel/package.blood` 中明確列出 FFI 符號的原因；Blood 仍然是核心策略層。

**目前核心限制**

- **SMP：** AP 已上線，接收自己的 LAPIC 計時器 tick 並處理 TLB shootdown IPI，但執行佇列與排程器仍僅在 BSP；AP 上不執行使用者工作，每 CPU 執行佇列尚未實作。
- **ELF：** 僅支援靜態 `ET_EXEC` x86-64 — 不支援 `PT_INTERP`、動態連結、重定位或 ASLR；`argv`/`envp` 上限為 4 項 × 32 位元組。
- **儲存與 VFS：** 僅易失記憶體 — 沒有區塊驅動或持久檔案系統。shell VFS 有 8 個項目，支援目錄感知路徑、位元組配額與位元組記帳；託管使用者檔案表為扁平結構（無目錄），固定為 12 × 8 KiB。
- **記憶體與配額：** 固定池（槽位、區域、FD、頁表頁）配基本能力遮罩與 shell VFS 位元組配額；沒有每行程位元組記帳、需求分頁或訊號。
- **錯誤：** 使用者錯誤終止行程；核心錯誤觸發 panic 並停止。
- **核心堆積：** Blood 堆積無法在核心中使用；核心結構使用靜態池。
- **Linux ABI：** 未實作。核心使用自己的系統呼叫號 1–12；`syscallsim` 僅模擬 Linux 編號的分派表。

完整缺口記錄見 [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md)、[docs/BOOT.md](../../docs/BOOT.md) 與 [docs/BUGS.md](../../docs/BUGS.md)。

## 貢獻

歡迎 issue 與 pull request。提交 PR 前：

1. 執行使用者態檢查（`blood check`、`blood lint src/`、`blood test --engine vm --all-reaching`、`bash tests/integration.sh ./bloodos`）。
2. 核心變更請執行核心 check/lint 與 QEMU 開機測試，或確認 `Kernel` 工作流程通過。
3. 讓聲明與程式碼和測試保持一致；若 Blood 0.0.29 無法表達某事，請在 [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) 中記錄，而不是用複製或借用的程式碼繞過。
4. 不要加入從 Linux 核心或其他專案複製的程式碼；Linux 僅作為介面形態的唯讀參考進行研究。

## 授權

本儲存庫原創程式碼採用 MIT — 見 [LICENSE](../../LICENSE)。Linux 核心僅作為系統呼叫層形態的唯讀參考進行研究；此處不複製、移植或再散布任何核心原始碼，Linux 核心授權也不延伸至本程式碼。
