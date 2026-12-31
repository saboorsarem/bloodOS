<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — dự án hệ điều hành x86-64 theo giai đoạn viết bằng Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Giấy phép: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **Một dự án hệ điều hành theo giai đoạn viết bằng Blood.**<br>
  CLI và lớp thư viện không gian người dùng bằng Blood thuần, cùng ảnh nhân x86-64 có thể khởi động với tiến trình ring 3, fork COW, trình nạp ELF64 tĩnh, VFS trong bộ nhớ và khởi tạo SMP.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="Ảnh bìa bloodOS — nhân x86-64 có thể khởi động, ring 3, fork COW, ELF64 tĩnh, khởi tạo SMP" width="100%">
</p>

## Ngôn ngữ

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <strong>Tiếng Việt</strong> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Theo dõi tôi trên X"></a>
</p>

> **Trạng thái dự án: thử nghiệm (`0.1.0`, chưa có bản phát hành gắn thẻ).** `main` chứa công việc khởi tạo nhân đang hoạt động và lõi không gian người dùng giai đoạn 1. Nhân khởi động trong QEMU và vượt qua bài kiểm tra khởi động theo kịch bản trong CI, nhưng **chưa phải là hệ điều hành dùng được**: bộ lập lịch chạy một hàng đợi duy nhất trên BSP, lưu trữ là tạm thời, trình nạp ELF chỉ xử lý ảnh `ET_EXEC` tĩnh, và lỗi nhân dẫn đến panic. Xem [Hạn chế](#hạn-chế) và [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Mục lục

- [Tổng quan](#tổng-quan)
- [Khả năng hiện tại](#khả-năng-hiện-tại)
- [Bắt đầu nhanh](#bắt-đầu-nhanh)
- [Shell nhân](#shell-nhân)
- [Tham chiếu CLI](#tham-chiếu-cli)
- [Cấu trúc kho](#cấu-trúc-kho)
- [Kiểm thử và CI](#kiểm-thử-và-ci)
- [Lộ trình](#lộ-trình)
- [Hạn chế](#hạn-chế)
- [Đóng góp](#đóng-góp)
- [Giấy phép](#giấy-phép)

## Tổng quan

bloodOS là nỗ lực xây dựng hệ điều hành bằng [Blood](https://github.com/anomalyco/blood) 0.0.29 đồng thời nói rõ chuỗi công cụ có thể và không thể diễn đạt điều gì. Kho được tổ chức theo giai đoạn, mỗi giai đoạn có tiêu chí hoàn thành kiểm chứng được:

1. **Nền tảng không gian người dùng (`src/`)** — CLI `bloodos` hoạt động, các mô-đun thư viện và 48 bài kiểm tra VM. Mã này là Blood thuần, không phụ thuộc ngoài và không dùng FFI.
2. **Lõi không gian người dùng và nguyên mẫu (`src/`)** — VFS trong bộ nhớ, bảng tiến trình, lớp dữ kiện máy chủ, bộ máy shell/đường ống, cùng nguyên mẫu cấu trúc dữ liệu dạng nhân có thể kiểm thử (bộ cấp phát first-fit, bộ đệm vòng, bộ lập lịch round-robin, bảng điều phối lời gọi hệ thống).
3. **Khởi tạo nhân có thể khởi động (`boot/`, `kernel/`, `user/`)** — ảnh nhân x86-64 thực sự khởi động trong QEMU qua ISO multiboot của GRUB. Chính sách nhân — shell nối tiếp, điều phối lệnh, VFS trong bộ nhớ và quyết định luồng — là Blood. Ranh giới phần cứng (stub khởi động, bảng mô tả, stub ngoại lệ/bộ định thời, chuyển ngữ cảnh và shim runtime) được cố ý giữ tối thiểu bằng hợp ngữ/C vì Blood 0.0.29 không có đích freestanding, hợp ngữ nội tuyến hay truy cập bộ nhớ thô khả biến.

Dự án tách hai thứ: **CLI `bloodos` không gian người dùng** là tiến trình máy chủ bình thường và báo `kernel none`; **ảnh nhân** là sản phẩm riêng được xây từ `kernel/` và `boot/`.

## Khả năng hiện tại

### Không gian người dùng (CLI `bloodos`)

- **Blood thuần, không phụ thuộc** — `blood pkg lock` báo không phụ thuộc đã xác minh; không có C, Rust, TypeScript, Node hay FFI trong `src/`.
- **14 mô-đun thư viện** bao gồm đường dẫn, phân tích đối số, truy cập môi trường, thao tác tệp, thông tin tiến trình, siêu dữ liệu phiên bản, VFS trong bộ nhớ, bảng tiến trình, dữ kiện máy chủ, đường ống shell, bộ cấp phát, bộ đệm vòng, bộ lập lịch và mô phỏng điều phối lời gọi hệ thống.
- **48 bài kiểm tra VM** trên các lớp bộ nhớ xác định của Blood, kèm bộ kiểm thử tích hợp shell.
- **Đường ống theo kịch bản** qua `bloodos -c 'env | grep PATH | count'` hoặc `bloodos shell`.

### Nhân x86-64 có thể khởi động

- **Khởi động và shell** — ISO multiboot GRUB → cầu nối chế độ dài 32→64 bit → điểm vào nhân Blood; shell nối tiếp COM1 với điều phối lệnh trong nhân.
- **Bộ định thời và bộ lập lịch ưu tiên** — PIT 100 Hz trên vectơ IDT 32; lập lịch round-robin mỗi 5 tick giữa luồng nhân và tiến trình ring 3.
- **Ngoại lệ và cô lập lỗi** — vectơ IDT 0–31 in vectơ, tên, mã lỗi và RIP (kèm CR2 cho `#PF`) trước khi dừng; lỗi chế độ người dùng giết tiến trình vi phạm (`status 139`) và trả quyền điều khiển cho shell.
- **Tiến trình ring 3** — bảng trang theo tiến trình với ánh xạ nhân chỉ dành cho giám sát, vùng người dùng riêng tại `0x40000000`, chuyển ngăn xếp qua TSS, khe người dùng có thể bị chiếm quyền và mặt nạ quyền theo tiến trình (`console`, `vfs`, `ticks`) với hạn mức cố định.
- **Lời gọi hệ thống** — cả `int 0x80` và `syscall`/`sysret` (với `swapgs` và trạng thái GS theo CPU): `write`, `exit`, `ticks`, `read`, `open` (gồm `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **`fork` sao chép khi ghi** — bảng trang 4 KiB trên vùng bộ nhớ 16 MiB có đếm tham chiếu; ghi vào trang chia sẻ gây trap và sao chép; bảng trang và trang được thu hồi khi thoát (`churn 30`).
- **Trình nạp ELF64 tĩnh** — `exec` nạp ảnh `ET_EXEC` từ VFS được lưu trữ với `argc`, `argv` và `envp`; `user/init.S` được hợp dịch thành `init.elf` tĩnh thực sự lúc xây dựng.
- **VFS trong bộ nhớ và FD người dùng** — VFS của shell Blood nhận biết thư mục (thư mục cha được kiểm tra khi tạo/ghi), áp hạn mức byte có thể cấu hình (`vfs quota <bytes>`) và báo byte đã dùng/dung lượng trong `vfs list`; nó công bố tệp vào bảng lưu trữ (12 tệp × 8 KiB) nơi `open`/`read`/`write`/`readdir`/`unlink` của người dùng hoạt động, và `vfs read`/`vfs list` của shell nhìn thấy tệp do người dùng tạo.
- **Khởi tạo SMP** — phân tích ACPI MADT, bật x2APIC, khởi động AP qua INIT-SIPI-SIPI với `boot/ap_trampoline.S`, trạng thái theo CPU và IPI TLB shootdown (vectơ `0x81`); spinlock bảo vệ vùng trang, vùng bảng trang và bảng VFS lưu trữ. AP chạy bộ định thời LAPIC riêng và giữ bộ đếm tick độc lập theo CPU, nhưng hàng đợi của bộ lập lịch vẫn trên BSP.
- **Khởi động được CI xác minh** — quy trình `Kernel` xây nhân và ISO, khởi động trong QEMU với `-smp 2` và kiểm chứng phiên theo kịch bản (demo ring 3, fork/exec/ELF, COW, bề mặt FD, VFS vòng tròn, churn, SMP trực tuyến/IPI, đường panic).

### Trạng thái trong nháy mắt

| | |
|---|---|
| Phiên bản | `0.1.0` (thử nghiệm; chưa có bản phát hành gắn thẻ) |
| CLI không gian người dùng | Blood thuần 0.0.29, không phụ thuộc, 48 bài kiểm tra VM |
| Ảnh nhân | `kernel.elf` x86-64 có thể khởi động / ISO GRUB; nhân Blood + ranh giới khởi động tối thiểu |
| CI nhân | Check, lint, build, ISO, khởi động QEMU theo kịch bản (`-smp 2`) |
| Giấy phép | MIT (chỉ mã gốc — xem [Giấy phép](#giấy-phép)) |

## Bắt đầu nhanh

### Điều kiện tiên quyết

- **Blood 0.0.29** (ghim trong `package.blood` và `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) cho liên kết gốc và hợp dịch nhân
- **Cho ảnh nhân:** QEMU (`qemu-system-x86_64`) và cho ISO là `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Cài Blood 0.0.29:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### Xây dựng và chạy CLI không gian người dùng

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

`bloodos info` báo giai đoạn xây dựng và nói rõ CLI không gian người dùng không phải nhân:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Xây dựng và khởi động nhân

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Đầu ra nối tiếp ban đầu mong đợi:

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

`scripts/run-qemu.sh` chạy phiên theo kịch bản và thất bại nếu không xuất hiện mọi dấu hiệu mong đợi (kiểm tra ring 3 hello/lỗi/quyền, fork, exec, trình nạp ELF, `syscall`/`sysret`, waitpid, thao tác FD, fork COW, VFS hai chiều, churn, SMP trực tuyến/IPI, panic nhân).

## Shell nhân

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="Shell nhân bloodOS trong QEMU: đầu ra help và dấu nhắc bloodOS> trên COM1" width="100%">
</p>

<p align="center">
  <sub>Console nối tiếp QEMU — đầu ra <code>help</code> và dấu nhắc <code>bloodOS&gt;</code> trên COM1.</sub>
</p>

Shell nhân đọc dòng từ COM1. Chạy `help` để xem danh sách lệnh đầy đủ.

| Lệnh | Mô tả |
|---|---|
| `help` | In danh sách lệnh của shell. |
| `status` | Trạng thái khởi động nhân, bộ định thời, bộ lập lịch, CPU, chế độ người dùng và tóm tắt VFS. |
| `ticks` | In bộ đếm tick của bộ định thời PIT. |
| `ps` | In bảng luồng: chỉ mục, PID, loại, trạng thái, tick, bộ đếm công việc, mã thoát, quyền, tên. |
| `spawn` / `kill N` | Khởi chạy luồng công việc nhân / giết luồng chỉ mục `N`. |
| `cpus` | Trạng thái trực tuyến theo CPU, tick bộ định thời BSP, vòng chờ của AP và bộ đếm IPI TLB shootdown. |
| `ls` | Liệt kê VFS trong bộ nhớ. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Tạo thư mục, ghi/đọc tệp, liệt kê VFS trong bộ nhớ và giới hạn byte lưu trữ. |
| `run N` | Khởi chạy chương trình người dùng `N` trong không gian địa chỉ riêng (xem dưới). |
| `churn N` | Tạo và thu hồi `N` tiến trình để kiểm tra thu hồi bảng trang. |
| `echo X` | In `X`. |
| `panic` | Kích hoạt `#UD` và đường panic của nhân (dùng cho bài kiểm tra khởi động). |
| `halt` | Dừng nhân qua thiết bị debug-exit của QEMU. |

### Chương trình demo `run N`

| N | Demo | Nội dung kiểm tra |
|---|---|---|
| 0 | `hello` | Vào ring 3, lời gọi `write`, `exit`. |
| 1 | `fault` | Opcode không hợp lệ trong ring 3 → `USERFAULT`, tiến trình bị giết, shell sống sót. |
| 2 | `spin` | Hai tiến trình ring 3 có thể bị chiếm quyền tích lũy tick bộ định thời. |
| 3 | `file` | `open`/`read` trên tệp tích hợp và tệp công bố trong VFS. |
| 4 | `nocap` | Mặt nạ quyền từ chối `open`. |
| 5 | `peek` | Người dùng đọc bộ nhớ nhân chỉ dành cho giám sát gây lỗi (`CR2=0x100000`). |
| 6 | `read0` | Đọc console không chặn trả về 0 byte. |
| 7 | `fork` | Fork với nhánh cha/con tách biệt. |
| 8 | `exec` | `exec` thay ảnh tiến trình bằng blob tích hợp. |
| 9 | `syscall`/`sysret` | Đường lệnh `syscall` với trạng thái GS theo CPU. |
| 10 | `waitfork` | Cha chặn trong `wait` và thu mã thoát của con. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` trên VFS lưu trữ. |
| 12 | `loader` | `init.elf` ELF64 tĩnh được nạp với `argv`/`envp`. |
| 13 | `cow` | `fork` sao chép khi ghi: con thấy `C`, cha vẫn thấy `A`. |

## Tham chiếu CLI

`bloodos <lệnh> [args...]` chạy như tiến trình bình thường trên máy chủ.

| Lệnh | Mô tả |
|---|---|
| `bloodos version` | In `bloodOS <version> (<stage>)`. |
| `bloodos info` | Tóm tắt tiến trình: phiên bản, giai đoạn, chuỗi công cụ, cwd, số argv/env, thời gian Unix, `kernel none`. |
| `bloodos env [name]` | Liệt kê môi trường dạng dòng `NAME=value`, hoặc in một biến (lỗi: `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Nối các đoạn đường dẫn không có dấu phân cách đôi. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Phân tách đường dẫn. |
| `bloodos path normalize <value>` | Gộp `.`, `..` và dấu phân cách lặp; dừng ở gốc. |
| `bloodos stat <path>` | In `size <n> bytes (<human>)` hoặc `missing: <path>`. |
| `bloodos ls [path]` | Liệt kê thư mục, đánh dấu thư mục bằng `/`. |
| `bloodos cat <path>` | In tệp. |
| `bloodos wc <path>` | In `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Dữ kiện máy chủ: OS, cwd, home, shell, tmpdir, số env, mục PATH, thời gian Unix, `kernel none`. |
| `bloodos vfs demo` | Demo VFS trong bộ nhớ: ghi, đọc, liệt kê, xóa. |
| `bloodos proc demo` | Demo bảng tiến trình: tạo, trạng thái, thoát, thu hồi. |
| `bloodos alloc-sim` | Demo bộ cấp phát first-fit: tách, giải phóng, tái dùng, gộp. |
| `bloodos sched-sim [quantum] [work...]` | Mô phỏng bộ lập lịch round-robin (quantum mặc định 2, tải `7 4 5`). |
| `bloodos syscall-sim` | Mô phỏng điều phối lời gọi hệ thống với số Linux x86-64 và dạng errno. |
| `bloodos ring-sim` | Demo bộ đệm vòng dung lượng cố định: làm đầy, ghi đè, xem, xả. |
| `bloodos shell [script]` | Chạy các dòng kịch bản với đường ống `\|`; đọc stdin nếu không có kịch bản. |
| `bloodos grep <needle>` | Lọc các dòng đầu vào đường ống chứa `<needle>`. |
| `bloodos count` | Đếm các dòng đầu vào đường ống. |
| `bloodos help` | In cách dùng, tùy chọn và ví dụ. |

**Tùy chọn toàn cục**

| Tùy chọn | Ý nghĩa |
|---|---|
| `-h`, `--help` | Hiện trợ giúp. |
| `-V`, `--version` | Hiện phiên bản. |
| `-o`, `--output <file>` | Ghi đầu ra lệnh vào tệp thay vì stdout. |
| `-c`, `--command <script>` | Chạy các dòng kịch bản shell có đường ống, ví dụ `bloodos -c 'env \| grep PATH \| count'`. |

> **Lưu ý:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` và `proc demo` là nguyên mẫu/mô phỏng không gian người dùng trên bộ nhớ thường. Bộ lập lịch, bộ cấp phát và VFS thực sự nằm trong ảnh nhân có thể khởi động.

## Cấu trúc kho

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

## Kiểm thử và CI

**Không gian người dùng**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Quy trình Linux (`.github/workflows/linux.yml`) chạy toàn bộ nội dung trên, xây tệp nhị phân gốc `bloodos` và chạy bộ tích hợp trên `ubuntu-latest`.

**Nhân**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

Quy trình nhân (`.github/workflows/kernel.yml`) kiểm tra và lint gói nhân, xây `kernel.elf` và `bloodos.iso`, rồi khởi động ISO trong QEMU với `-smp 2`. Kịch bản khởi động kiểm chứng đầu ra ring 3, từ chối quyền, phục hồi lỗi người dùng, fork/exec, `syscall`/`sysret`, `wait`, bề mặt FD, nạp ELF64 với `argv`/`envp`, cô lập COW, khả năng hiển thị VFS hai chiều, thu hồi bảng trang (`churn 30`), cả hai CPU trực tuyến với AP TLB-shootdown IPI và đường panic `#UD` cuối cùng.

## Lộ trình

| Giai đoạn | Mục tiêu | Trạng thái |
|---|---|---|
| 0 | Tiện ích không gian người dùng và lớp thư viện | Phiên bản cơ sở `0.1.0`; CLI Blood thuần và các mô-đun lõi |
| 1 | Lõi không gian người dùng và nguyên mẫu gần nhân | VFS, bảng tiến trình, dữ kiện máy chủ, đường ống shell, mô phỏng cấp phát/vòng/lập lịch/lời gọi hệ thống |
| Khởi tạo nhân | Nhân x86-64 có thể khởi động với tiến trình, bộ nhớ và nền tảng SMP | **Trên `main` (chưa phát hành):** ring 3, lời gọi hệ thống, fork COW, ELF64 tĩnh, VFS lưu trữ, thu hồi trang, khởi động AP và TLB shootdown IPI |
| Tương thích ABI Linux | Chạy tệp nhị phân Linux tĩnh không sửa đổi | Chưa bắt đầu; còn khoảng trống ở bề mặt lời gọi hệ thống và trình nạp |

Các giai đoạn đầy đủ, tiêu chí hoàn thành và điểm nghẽn nằm trong [docs/ROADMAP.md](../../docs/ROADMAP.md). Ưu tiên hiện tại là hàng đợi thực thi theo CPU do bộ định thời LAPIC cấp, VFS/lưu trữ phong phú hơn, hỗ trợ ELF động và hạn mức/kế toán chắc chắn hơn.

## Hạn chế

**Khoảng trống chuỗi công cụ (Blood 0.0.29)**

- Không có đích freestanding/bare-metal; Blood nhắm nền tảng máy chủ và liên kết runtime.
- Không có hợp ngữ nội tuyến hoặc intrinsic đặc quyền cho bảng mô tả, trap, bảng trang hoặc điểm vào `syscall`.
- Không có mô hình bộ nhớ thô khả biến/không an toàn cho MMIO, bảng trang hoặc cấu trúc mô tả.
- Không có chế độ runtime không cấp phát; do đó cấu trúc dữ liệu nhân dùng vùng kích thước cố định.
- Không có ABI lời gọi hệ thống thô hoặc điều khiển bố cục điểm vào/liên kết tùy chỉnh.

Những khoảng trống này là lý do nhân dùng ranh giới phần cứng tối thiểu bằng hợp ngữ/C (`boot/`) với danh sách ký hiệu FFI tường minh trong `kernel/package.blood`; Blood vẫn là lớp chính sách của nhân.

**Giới hạn nhân hiện tại**

- **SMP:** AP trực tuyến, nhận tick bộ định thời LAPIC riêng và phục vụ IPI TLB shootdown, nhưng hàng đợi thực thi và bộ lập lịch vẫn chỉ trên BSP; không có công việc người dùng trên AP và hàng đợi theo CPU chưa được cài đặt.
- **ELF:** chỉ `ET_EXEC` tĩnh x86-64 — không có `PT_INTERP`, liên kết động, di chuyển hay ASLR; `argv`/`envp` giới hạn 4 mục × 32 byte.
- **Lưu trữ và VFS:** chỉ bộ nhớ tạm thời — không có trình điều khiển khối hay hệ thống tệp bền vững. VFS của shell giữ 8 mục với đường dẫn nhận biết thư mục, hạn mức byte và kế toán byte; bảng tệp người dùng lưu trữ phẳng (không có thư mục) và cố định 12 × 8 KiB.
- **Bộ nhớ và hạn mức:** vùng cố định (khe, vùng, FD, trang bảng) với mặt nạ quyền cơ bản và hạn mức byte VFS của shell; không có kế toán byte theo tiến trình, phân trang theo yêu cầu hay tín hiệu.
- **Lỗi:** lỗi người dùng giết tiến trình; lỗi nhân gây panic và dừng.
- **Heap nhân:** heap của Blood không dùng được trong nhân; cấu trúc nhân dùng vùng tĩnh.
- **ABI Linux:** chưa cài đặt. Nhân dùng số lời gọi hệ thống riêng 1–12; `syscallsim` chỉ mô phỏng bảng điều phối theo số Linux.

Sổ ghi khoảng trống đầy đủ nằm trong [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) và [docs/BUGS.md](../../docs/BUGS.md).

## Đóng góp

Chào đón issue và pull request. Trước khi mở PR:

1. Chạy các cổng không gian người dùng (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Với thay đổi nhân, chạy check/lint nhân và bài kiểm tra khởi động QEMU, hoặc xác nhận quy trình `Kernel` đạt.
3. Giữ các tuyên bố gắn với mã và kiểm thử; nếu Blood 0.0.29 không thể diễn đạt điều gì, hãy ghi lại trong [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) thay vì lách bằng mã sao chép hoặc vay mượn.
4. Không thêm mã sao chép từ nhân Linux hoặc dự án khác; Linux chỉ được nghiên cứu như tài liệu tham khảo chỉ-đọc về hình dạng giao diện.

## Giấy phép

MIT cho mã gốc trong kho này — xem [LICENSE](../../LICENSE). Nhân Linux được nghiên cứu như tài liệu tham khảo chỉ-đọc về cách một lớp lời gọi hệ thống được định hình; không có mã nguồn nhân nào được sao chép, chuyển cổng hay phân phối lại ở đây, và giấy phép của nhân Linux không mở rộng đến mã này.
