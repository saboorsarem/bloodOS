<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — Blood で書かれた段階的 x86-64 オペレーティングシステムプロジェクト" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="ライセンス: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **Blood で書かれた段階的なオペレーティングシステムプロジェクト。**<br>
  純粋な Blood によるユーザー空間 CLI とライブラリ層、および ring 3 プロセス、COW fork、静的 ELF64 ローダー、インメモリ VFS、SMP ブリングアップを備えた起動可能な x86-64 カーネルイメージ。
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="bloodOS カバー — 起動可能な x86-64 カーネル、ring 3、COW fork、静的 ELF64、SMP ブリングアップ" width="100%">
</p>

## 言語

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <strong>日本語</strong> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="X でフォローする"></a>
</p>

> **プロジェクトの状態: 実験的（`0.1.0`、タグ付きリリースはまだありません）。** `main` には進行中のカーネルブリングアップとフェーズ 1 のユーザー空間コアが含まれています。カーネルは QEMU で起動し、スクリプト化された CI 起動テストに合格しますが、**まだ実用的なオペレーティングシステムではありません**: スケジューラは BSP 上の単一実行キューで動作し、ストレージは揮発性で、ELF ローダーは静的 `ET_EXEC` イメージのみを扱い、カーネル障害は panic します。[制限事項](#制限事項)と [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) を参照してください。

## 目次

- [概要](#概要)
- [現在の機能](#現在の機能)
- [クイックスタート](#クイックスタート)
- [カーネルシェル](#カーネルシェル)
- [CLI リファレンス](#cli-リファレンス)
- [リポジトリ構成](#リポジトリ構成)
- [テストと CI](#テストと-ci)
- [ロードマップ](#ロードマップ)
- [制限事項](#制限事項)
- [コントリビューション](#コントリビューション)
- [ライセンス](#ライセンス)

## 概要

bloodOS は [Blood](https://github.com/anomalyco/blood) 0.0.29 でオペレーティングシステムを構築する試みであり、ツールチェーンが表現できることとできないことを明示します。リポジトリはフェーズごとに構成され、それぞれに検証可能な終了基準があります:

1. **ユーザー空間ベースライン（`src/`）** — 動作する `bloodos` CLI、ライブラリモジュール、48 個の VM テスト。このコードは純粋な Blood で、外部依存はなく、FFI も使用しません。
2. **ユーザー空間コアとプロトタイプ（`src/`）** — インメモリ VFS、プロセステーブル、ホストファクト層、シェル/パイプラインエンジン、さらにテスト可能なカーネル形状のデータ構造プロトタイプ（first-fit アロケータ、リングバッファ、ラウンドロビンスケジューラ、システムコールディスパッチテーブル）。
3. **起動可能なカーネルのブリングアップ（`boot/`、`kernel/`、`user/`）** — GRUB multiboot ISO 経由で QEMU 上で起動する実際の x86-64 カーネルイメージ。カーネルポリシー — シリアルシェル、コマンドディスパッチ、インメモリ VFS、スレッド決定 — は Blood です。ハードウェア境界（ブートスタブ、ディスクリプタテーブル、例外/タイマースタブ、コンテキストスイッチ、ランタイム shim）は、Blood 0.0.29 に freestanding ターゲット、インラインアセンブリ、揮発性生メモリアクセスがないため、意図的に最小限のアセンブリ/C に抑えられています。

プロジェクトは 2 つを分離しています: **ユーザー空間 `bloodos` CLI** は通常のホストプロセスで `kernel none` を報告します。**カーネルイメージ** は `kernel/` と `boot/` からビルドされる別の成果物です。

## 現在の機能

### ユーザー空間（`bloodos` CLI）

- **純粋な Blood、依存ゼロ** — `blood pkg lock` は検証済み依存が 0 件と報告します。`src/` に C、Rust、TypeScript、Node、FFI はありません。
- **14 個のライブラリモジュール** — パス、引数解析、環境アクセス、ファイル操作、プロセス情報、バージョンメタデータ、インメモリ VFS、プロセステーブル、ホストファクト、シェルパイプライン、アロケータ、リングバッファ、スケジューラ、システムコールディスパッチシミュレーション。
- **48 個の VM テスト** — Blood の決定的なインメモリ層に対して実行され、シェル統合スイートも付属します。
- **スクリプトパイプライン** — `bloodos -c 'env | grep PATH | count'` または `bloodos shell` で実行できます。

### 起動可能な x86-64 カーネル

- **ブートとシェル** — GRUB multiboot ISO → 32→64 ビットロングモードトランポリン → Blood カーネルエントリ。COM1 シリアルシェルとカーネル内コマンドディスパッチ。
- **タイマーとプリエンプティブスケジューラ** — IDT ベクター 32 の 100 Hz PIT。5 ティックごとにカーネルスレッドと ring 3 プロセスをラウンドロビンでスケジュール。
- **例外と障害分離** — IDT ベクター 0–31 は停止前にベクター、名前、エラーコード、RIP（`#PF` では CR2 も）を出力します。ユーザーモード障害は違反プロセスを終了（`status 139`）し、制御をシェルに返します。
- **Ring 3 プロセス** — プロセスごとのページテーブルとスーパーバイザ専用カーネルマッピング、`0x40000000` の専用ユーザー領域、TSS スタック切り替え、プリエンプト可能なユーザースロット、プロセスごとのケイパビリティマスク（`console`、`vfs`、`ticks`）と固定クォータ。
- **システムコール** — `int 0x80` と `syscall`/`sysret`（CPU ごとの GS 状態用の `swapgs` 付き）の両方: `write`、`exit`、`ticks`、`read`、`open`（`O_CREAT` を含む）、`close`、`fork`、`exec`、`yield`、`wait`、`readdir`、`unlink`。
- **コピーオンライト `fork`** — 参照カウント付き 16 MiB ページプール上の 4 KiB ページテーブル。共有ページへの書き込みはトラップしてコピーします。終了時にページテーブルとページを回収します（`churn 30`）。
- **静的 ELF64 ローダー** — `exec` はホスト VFS から `ET_EXEC` イメージを `argc`、`argv`、`envp` 付きでロードします。`user/init.S` はビルド時に実際の静的 `init.elf` へアセンブルされます。
- **インメモリ VFS とユーザー FD** — Blood シェルの VFS はディレクトリを認識し（作成/書き込み時に親を検証）、設定可能なバイトクォータ（`vfs quota <bytes>`）を適用し、`vfs list` で使用/容量バイトを報告します。ファイルをホストテーブル（12 ファイル × 8 KiB）へ公開し、ユーザーの `open`/`read`/`write`/`readdir`/`unlink` がそこを操作し、シェルの `vfs read`/`vfs list` もユーザー作成ファイルを認識します。
- **SMP ブリングアップ** — ACPI MADT の解析、x2APIC の有効化、`boot/ap_trampoline.S` による INIT-SIPI-SIPI AP 起動、CPU ごとの状態、TLB shootdown IPI（ベクター `0x81`）。スピンロックがページプール、ページテーブルプール、ホスト VFS テーブルを保護します。AP は独自の LAPIC タイマーを動かし独立した CPU ごとのティックカウンタを保持しますが、スケジューラの実行キューは BSP に残ります。
- **CI 検証済みブート** — `Kernel` ワークフローがカーネルと ISO をビルドし、`-smp 2` で QEMU 起動し、スクリプトセッション（ring 3 デモ、fork/exec/ELF、COW、FD サーフェス、VFS ラウンドトリップ、churn、SMP オンライン/IPI、panic 経路）を検証します。

### 状態の概要

| | |
|---|---|
| バージョン | `0.1.0`（実験的、タグ付きリリースなし） |
| ユーザー空間 CLI | 純粋な Blood 0.0.29、依存ゼロ、VM テスト 48 個 |
| カーネルイメージ | 起動可能な x86-64 `kernel.elf` / GRUB ISO。Blood カーネル + 最小ブート境界 |
| カーネル CI | Check、lint、ビルド、ISO、スクリプト化 QEMU ブート（`-smp 2`） |
| ライセンス | MIT（オリジナルコードのみ — [ライセンス](#ライセンス) 参照） |

## クイックスタート

### 前提条件

- **Blood 0.0.29**（`package.blood` と `kernel/package.blood` で固定）
- **Clang/LLD**（Clang 16+）— ネイティブリンクとカーネルアセンブリ用
- **カーネルイメージ用:** QEMU（`qemu-system-x86_64`）、ISO 用の `grub-mkrescue`（`grub-pc-bin`、`xorriso`、`mtools`）

Blood 0.0.29 のインストール:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### ユーザー空間 CLI のビルドと実行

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

`bloodos info` はビルド段階を報告し、ユーザー空間 CLI がカーネルではないことを明示します:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### カーネルのビルドと起動

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

期待される初期シリアル出力:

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

`scripts/run-qemu.sh` はスクリプトセッションを実行し、期待されるすべてのマーカーが現れなければ失敗します（ring 3 hello/障害/ケイパビリティチェック、fork、exec、ELF ローダー、`syscall`/`sysret`、waitpid、FD 操作、COW fork、双方向 VFS、churn、SMP オンライン/IPI、カーネル panic）。

## カーネルシェル

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="QEMU の bloodOS カーネルシェル: help 出力と COM1 の bloodOS> プロンプト" width="100%">
</p>

<p align="center">
  <sub>QEMU シリアルコンソール — <code>help</code> 出力と COM1 の <code>bloodOS&gt;</code> プロンプト。</sub>
</p>

カーネルシェルは COM1 から行を読み取ります。完全なコマンド一覧は `help` で表示します。

| コマンド | 説明 |
|---|---|
| `help` | シェルのコマンド一覧を表示します。 |
| `status` | カーネル起動状態、タイマー、スケジューラ、CPU、ユーザーモード、VFS の概要。 |
| `ticks` | PIT タイマーのティックカウンタを表示します。 |
| `ps` | スレッドテーブルを表示: インデックス、PID、種別、状態、ティック、作業カウンタ、終了コード、ケイパビリティ、名前。 |
| `spawn` / `kill N` | カーネルワーカースレッドを起動 / インデックス `N` のスレッドを終了します。 |
| `cpus` | CPU ごとのオンライン状態、BSP タイマーティック、AP のアイドルループ、TLB shootdown IPI カウント。 |
| `ls` | インメモリ VFS を一覧します。 |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | ディレクトリ作成、ファイルの書き込み/読み取り、インメモリ VFS の一覧、保存バイト数の上限設定。 |
| `run N` | ユーザープログラム `N` を独自のアドレス空間で起動します（下記参照）。 |
| `churn N` | ページテーブル回収を試すため `N` 個のプロセスを生成・回収します。 |
| `echo X` | `X` を表示します。 |
| `panic` | `#UD` とカーネル panic 経路をトリガーします（起動テストで使用）。 |
| `halt` | QEMU の debug-exit デバイスでカーネルを停止します。 |

### `run N` デモプログラム

| N | デモ | 検証内容 |
|---|---|---|
| 0 | `hello` | Ring 3 エントリ、`write` システムコール、`exit`。 |
| 1 | `fault` | Ring 3 での不正なオペコード → `USERFAULT`、プロセス終了、シェルは生存。 |
| 2 | `spin` | プリエンプト可能な 2 つの ring 3 プロセスがタイマーティックを蓄積。 |
| 3 | `file` | 組み込みファイルと VFS 公開ファイルへの `open`/`read`。 |
| 4 | `nocap` | ケイパビリティマスクが `open` を拒否。 |
| 5 | `peek` | スーパーバイザ専用カーネルメモリへのユーザー読み取りが失敗（`CR2=0x100000`）。 |
| 6 | `read0` | 非ブロッキングのコンソール読み取りが 0 バイトを返す。 |
| 7 | `fork` | 親子ブランチが分離した fork。 |
| 8 | `exec` | `exec` がプロセスイメージを組み込み blob で置き換える。 |
| 9 | `syscall`/`sysret` | CPU ごとの GS 状態を使う `syscall` 命令経路。 |
| 10 | `waitfork` | 親が `wait` でブロックし、子の終了ステータスを回収。 |
| 11 | `fdops` | ホスト VFS での `open(O_CREAT)`、`write`、`read`、`readdir`、`unlink`。 |
| 12 | `loader` | `argv`/`envp` 付きでロードされる静的 ELF64 `init.elf`。 |
| 13 | `cow` | コピーオンライト `fork`: 子は `C` を、親は依然として `A` を見る。 |

## CLI リファレンス

`bloodos <コマンド> [args...]` はホスト上の通常プロセスとして実行されます。

| コマンド | 説明 |
|---|---|
| `bloodos version` | `bloodOS <version> (<stage>)` を表示します。 |
| `bloodos info` | プロセス概要: バージョン、段階、ツールチェーン、cwd、argv/env 数、Unix 時間、`kernel none`。 |
| `bloodos env [name]` | 環境を `NAME=value` 行で一覧、または 1 変数を表示（失敗時は `not set: <name>`）。 |
| `bloodos path join <base> <child> ...` | 重複区切りなしでパスセグメントを結合します。 |
| `bloodos path dirname \| basename \| ext \| stem <value>` | パス分解。 |
| `bloodos path normalize <value>` | `.`、`..`、連続区切りを畳み込み、ルートで停止します。 |
| `bloodos stat <path>` | `size <n> bytes (<human>)` または `missing: <path>` を表示します。 |
| `bloodos ls [path]` | ディレクトリを一覧し、ディレクトリには `/` を付けます。 |
| `bloodos cat <path>` | ファイルを表示します。 |
| `bloodos wc <path>` | `<lines> <words> <bytes> <name>` を表示します。 |
| `bloodos sysinfo` | ホストファクト: OS、cwd、home、shell、tmpdir、env 数、PATH エントリ、Unix 時間、`kernel none`。 |
| `bloodos vfs demo` | インメモリ VFS デモ: 書き込み、読み取り、一覧、削除。 |
| `bloodos proc demo` | プロセステーブルデモ: 生成、状態、終了、回収。 |
| `bloodos alloc-sim` | first-fit アロケータデモ: 分割、解放、再利用、結合。 |
| `bloodos sched-sim [quantum] [work...]` | ラウンドロビンスケジューラシミュレーション（既定 quantum 2、負荷 `7 4 5`）。 |
| `bloodos syscall-sim` | Linux x86-64 番号と errno 形状を使うシステムコールディスパッチシミュレーション。 |
| `bloodos ring-sim` | 固定容量リングバッファデモ: 満杯、上書き、ピーク、ドレイン。 |
| `bloodos shell [script]` | `\|` パイプライン付きスクリプト行を実行。スクリプト未指定時は stdin を読みます。 |
| `bloodos grep <needle>` | `<needle>` を含むパイプ入力行を絞り込みます。 |
| `bloodos count` | パイプ入力行を数えます。 |
| `bloodos help` | 使用方法、オプション、例を表示します。 |

**グローバルオプション**

| オプション | 意味 |
|---|---|
| `-h`, `--help` | ヘルプを表示。 |
| `-V`, `--version` | バージョンを表示。 |
| `-o`, `--output <file>` | コマンド出力を stdout ではなくファイルへ書き込みます。 |
| `-c`, `--command <script>` | パイプライン付きシェルスクリプト行を実行（例: `bloodos -c 'env \| grep PATH \| count'`）。 |

> **注:** `sched-sim`、`alloc-sim`、`ring-sim`、`syscall-sim`、`vfs demo`、`proc demo` は通常メモリ上のユーザー空間プロトタイプ/シミュレーションです。実際のスケジューラ、アロケータ、VFS は起動可能なカーネルイメージ内にあります。

## リポジトリ構成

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

## テストと CI

**ユーザー空間**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Linux ワークフロー（`.github/workflows/linux.yml`）は上記すべてを実行し、ネイティブ `bloodos` バイナリをビルドし、`ubuntu-latest` で統合スイートを実行します。

**カーネル**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

カーネルワークフロー（`.github/workflows/kernel.yml`）はカーネルパッケージを check/lint し、`kernel.elf` と `bloodos.iso` をビルドし、`-smp 2` で QEMU 起動します。起動スクリプトは ring 3 出力、ケイパビリティ拒否、ユーザー障害復旧、fork/exec、`syscall`/`sysret`、`wait`、FD サーフェス、`argv`/`envp` 付き ELF64 ロード、COW 分離、双方向 VFS 可視性、ページテーブル回収（`churn 30`）、AP の TLB shootdown IPI を含む両 CPU オンライン、最後の `#UD` panic 経路を検証します。

## ロードマップ

| フェーズ | 目標 | 状態 |
|---|---|---|
| 0 | ユーザー空間ユーティリティとライブラリ層 | ベースバージョン `0.1.0`。純粋な Blood CLI とコアモジュール |
| 1 | ユーザー空間コアとカーネル隣接プロトタイプ | VFS、プロセステーブル、ホストファクト、シェルパイプライン、アロケータ/リング/スケジューラ/システムコールシミュレーション |
| カーネルブリングアップ | プロセス、メモリ、SMP 基盤を備えた起動可能な x86-64 カーネル | **`main` 上（未リリース）:** ring 3、システムコール、COW fork、静的 ELF64、ホスト VFS、ページ回収、AP 起動、TLB shootdown IPI |
| Linux ABI 互換 | 未変更の静的 Linux バイナリを実行 | 未着手。システムコールサーフェスとローダーにギャップが残る |

完全なフェーズ、終了基準、ブロッカーは [docs/ROADMAP.md](../../docs/ROADMAP.md) にあります。現在の優先事項は LAPIC タイマーが供給する CPU ごとの実行キュー、より豊かな VFS/ストレージ、動的 ELF サポート、より厳格なクォータ/会計です。

## 制限事項

**ツールチェーンのギャップ（Blood 0.0.29）**

- freestanding/ベアメタルターゲットなし。Blood はホストプラットフォームを対象とし、ランタイムをリンクします。
- ディスクリプタテーブル、トラップ、ページテーブル、`syscall` エントリ用のインラインアセンブリや特権組み込み関数なし。
- MMIO、ページテーブル、ディスクリプタ構造用の揮発性/アンセーフな生メモリモデルなし。
- 非割り当てランタイムモードなし。そのためカーネルデータ構造は固定サイズプールを使用します。
- 生のシステムコール ABI やカスタムのエントリ/リンカレイアウト制御なし。

これらのギャップのため、カーネルは `kernel/package.blood` に明示的な FFI シンボル一覧を持つ最小限のアセンブリ/C ハードウェア境界（`boot/`）を使用します。Blood は引き続きカーネルポリシー層です。

**現在のカーネル制限**

- **SMP:** AP はオンラインで、独自の LAPIC タイマーティックを受け取り TLB shootdown IPI を処理しますが、実行キューとスケジューラは依然 BSP 専用です。AP 上でユーザー作業は実行されず、CPU ごとの実行キューは未実装です。
- **ELF:** 静的 `ET_EXEC` x86-64 のみ — `PT_INTERP`、動的リンク、リロケーション、ASLR なし。`argv`/`envp` は 4 エントリ × 32 バイトまで。
- **ストレージと VFS:** 揮発性メモリのみ — ブロックドライバや永続ファイルシステムなし。シェル VFS はディレクトリ認識パス、バイトクォータ、バイト会計を備えた 8 エントリを保持します。ホストユーザーファイルテーブルはフラット（ディレクトリなし）で 12 × 8 KiB 固定です。
- **メモリとクォータ:** 固定プール（スロット、リージョン、FD、ページテーブルページ）に基本的なケイパビリティマスクとシェル VFS バイトクォータ。プロセスごとのバイト会計、デマンドページング、シグナルはありません。
- **障害:** ユーザー障害はプロセスを終了し、カーネル障害は panic して停止します。
- **カーネルヒープ:** Blood ヒープはカーネル内で使用できません。カーネル構造は静的プールを使用します。
- **Linux ABI:** 未実装。カーネルは独自のシステムコール番号 1–12 を使用し、`syscallsim` は Linux 番号のディスパッチテーブルをシミュレートするだけです。

完全なギャップ台帳は [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md)、[docs/BOOT.md](../../docs/BOOT.md)、[docs/BUGS.md](../../docs/BUGS.md) にあります。

## コントリビューション

Issue と pull request を歓迎します。PR を開く前に:

1. ユーザー空間ゲートを実行してください（`blood check`、`blood lint src/`、`blood test --engine vm --all-reaching`、`bash tests/integration.sh ./bloodos`）。
2. カーネル変更ではカーネルの check/lint と QEMU 起動テストを実行するか、`Kernel` ワークフローの成功を確認してください。
3. 主張はコードとテストに結び付けてください。Blood 0.0.29 が表現できないものは、コピーや借用したコードで回避せず [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) に記録してください。
4. Linux カーネルや他のプロジェクトからコピーしたコードを追加しないでください。Linux はインターフェース形状の読み取り専用リファレンスとしてのみ研究します。

## ライセンス

このリポジトリのオリジナルコードは MIT — [LICENSE](../../LICENSE) を参照してください。Linux カーネルはシステムコール層の形状に関する読み取り専用リファレンスとしてのみ研究され、カーネルソースはここでコピー、移植、再配布されず、Linux カーネルのライセンスはこのコードに及びません。
