<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — پروژه سیستم عامل x86-64 مرحله‌ای نوشته‌شده در Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="جواز: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  **یک پروژه سیستم عامل مرحله‌ای که در Blood نوشته شده است.**<br>
  CLI و لایه کتابخانه در فضای کاربر با Blood خالص، به‌همراه تصویر هسته x86-64 قابل بوت با پروسه‌های ring 3، فورک COW، لودر ELF64 ثابت، VFS در حافظه و راه‌اندازی SMP.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="جلد bloodOS — هسته x86-64 قابل بوت، ring 3، فورک COW، ELF64 ثابت، راه‌اندازی SMP" width="100%">
</p>

## زبان

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <strong>دری</strong>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="مرا در X دنبال کنید"></a>
</p>

> **وضعیت پروژه: آزمایشی (`0.1.0`، هنوز هیچ انتشار برچسب‌خورده‌ای وجود ندارد).** `main` کار فعال راه‌اندازی هسته و هسته فضای کاربر فاز ۱ را در بر دارد. هسته در QEMU بوت می‌شود و تست بوت اسکریپتی CI را می‌گذراند، اما **هنوز یک سیستم عامل قابل استفاده نیست**: زمان‌بند تنها یک صف اجرا روی BSP دارد، ذخیره‌سازی فرار است، لودر ELF تنها تصاویر ثابت `ET_EXEC` را پردازش می‌کند و خطاهای هسته به panic منتهی می‌شوند. [محدودیت‌ها](#محدودیت‌ها) و [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) را ببینید.

## فهرست مطالب

- [نمای کلی](#نمای-کلی)
- [توانایی‌های فعلی](#تواناییهای-فعلی)
- [شروع سریع](#شروع-سریع)
- [شل هسته](#شل-هسته)
- [مرجع CLI](#مرجع-cli)
- [ساختار مخزن](#ساختار-مخزن)
- [تست‌ها و CI](#تستها-و-ci)
- [نقشه راه](#نقشه-راه)
- [محدودیت‌ها](#محدودیتها)
- [سهم‌دهی](#سهمدهی)
- [جواز](#جواز)

## نمای کلی

bloodOS تلاشی برای ساخت یک سیستم عامل در [Blood](https://github.com/anomalyco/blood) 0.0.30 است و در همان حال صریحاً بیان می‌کند که زنجیره ابزار چه چیزی را می‌تواند و چه چیزی را نمی‌تواند بیان کند. مخزن در فازها سازماندهی شده و هر فاز معیار خروج قابل بررسی دارد:

1. **پایه فضای کاربر (`src/`)** — یک CLI فعال `bloodos`، ماژول‌های کتابخانه و ۴۸ تست VM. این کد Blood خالص است، وابستگی خارجی ندارد و از FFI استفاده نمی‌کند.
2. **هسته فضای کاربر و نمونه‌های اولیه (`src/`)** — VFS در حافظه، جدول پروسه‌ها، لایه حقایق میزبان، موتور شل/لوله‌ها، و نمونه‌های اولیه قابل تست ساختارهای داده به شکل هسته (تخصیص‌دهنده first-fit، بافر حلقه‌ای، زمان‌بند round-robin، جدول ارسال فراخوانی‌های سیستم).
3. **راه‌اندازی هسته قابل بوت (`boot/`، `kernel/`، `user/`)** — تصویر واقعی هسته x86-64 که از طریق ISO multiboot گروپ در QEMU بوت می‌شود. سیاست هسته — شل سریالی، ارسال فرمان، VFS در حافظه و تصمیمات رشته‌ها — Blood است. مرز سخت‌افزار (stub بوت، جداول توصیف‌گر، stubهای استثنا/تایمر، تغییر زمینه و shim زمان اجرا) عمداً حداقل اسمبلی/C است زیرا Blood 0.0.30 هدف freestanding، اسمبلی درون‌خطی یا دسترسی فرار به حافظه خام ندارد.

پروژه دو چیز را جدا نگه می‌دارد: **CLI فضای کاربر `bloodos`** یک پروسه عادی میزبان است و `kernel none` گزارش می‌دهد؛ **تصویر هسته** یک محصول جداگانه است که از `kernel/` و `boot/` ساخته می‌شود.

## توانایی‌های فعلی

### فضای کاربر (CLI `bloodos`)

- **Blood خالص، صفر وابستگی** — `blood pkg lock` صفر وابستگی تأییدشده گزارش می‌دهد؛ در `src/` هیچ C، Rust، TypeScript، Node یا FFI وجود ندارد.
- **۱۴ ماژول کتابخانه** شامل مسیرها، تجزیه آرگومان، دسترسی به محیط، عملیات فایل، اطلاعات پروسه، فراداده نسخه، VFS در حافظه، جداول پروسه‌ها، حقایق میزبان، لوله‌های شل، تخصیص‌دهنده، بافر حلقه‌ای، زمان‌بند و شبیه‌سازی‌های ارسال فراخوانی‌های سیستم.
- **۴۸ تست VM** روی لایه‌های حافظه قطعی Blood، به‌همراه مجموعه یکپارچگی شل.
- **لوله‌های اسکریپتی** از طریق `bloodos -c 'env | grep PATH | count'` یا `bloodos shell`.

### هسته x86-64 قابل بوت

- **بوت و شل** — ISO multiboot گروپ → پرش حالت طولانی ۳۲→۶۴ بیتی → ورود هسته Blood؛ شل سریالی COM1 با ارسال فرمان درون هسته.
- **تایمر و زمان‌بند پیش‌دستانه** — PIT با ۱۰۰ هرتز روی وکتور IDT ۳۲؛ زمان‌بندی round-robin هر ۵ tick بین رشته‌های هسته و پروسه‌های ring 3.
- **استثناها و جداسازی خطا** — وکتورهای IDT ۰–۳۱ پیش از توقف وکتور، نام، کد خطا و RIP (به‌علاوه CR2 برای `#PF`) را چاپ می‌کنند؛ خطاهای حالت کاربر پروسه خاطی را می‌کشند (`status 139`) و کنترل را به شل برمی‌گردانند.
- **پروسه‌های ring 3** — جداول صفحه به ازای هر پروسه با نگاشت‌های هسته فقط برای ناظر، ناحیه کاربر اختصاصی در `0x40000000`، تغییر پشته از طریق TSS، اسلات‌های کاربر قابل پیش‌دستی و ماسک‌های قابلیت به ازای هر پروسه (`console`، `vfs`، `ticks`) با سهمیه‌های ثابت.
- **فراخوانی‌های سیستم** — هم `int 0x80` و هم `syscall`/`sysret` (با `swapgs` و وضعیت GS به ازای هر CPU): `write`، `exit`، `ticks`، `read`، `open` (شامل `O_CREAT`)، `close`، `fork`، `exec`، `yield`، `wait`، `readdir`، `unlink`.
- **`fork` با کپی هنگام نوشتن** — جداول صفحه 4 KiB روی مخزن صفحه 16 MiB با شمارش ارجاع؛ نوشتن در صفحات مشترک تله ایجاد کرده و کپی می‌کند؛ جداول صفحه و صفحات هنگام خروج بازیابی می‌شوند (`churn 30`).
- **لودر ELF64 ثابت** — `exec` تصاویر `ET_EXEC` را از VFS میزبان با `argc`، `argv` و `envp` بارگذاری می‌کند؛ `user/init.S` هنگام ساخت به یک `init.elf` ثابت واقعی اسمبل می‌شود.
- **VFS در حافظه و FDهای کاربر** — VFS شل Blood از پوشه‌ها آگاه است (والدین هنگام ایجاد/نوشتن اعتبارسنجی می‌شوند)، سهمیه بایت قابل تنظیم را اعمال می‌کند (`vfs quota <bytes>`) و بایت‌های مصرفی/ظرفیت را در `vfs list` گزارش می‌دهد؛ فایل‌ها را در جدول میزبان (۱۲ فایل × 8 KiB) منتشر می‌کند که `open`/`read`/`write`/`readdir`/`unlink` کاربر در آن کار می‌کنند، و `vfs read`/`vfs list` شل فایل‌های ساخته‌شده توسط کاربر را می‌بینند.
- **راه‌اندازی SMP** — تجزیه ACPI MADT، فعال‌سازی x2APIC، شروع AP از طریق INIT-SIPI-SIPI با `boot/ap_trampoline.S`، وضعیت به ازای هر CPU و IPIهای TLB shootdown (وکتور `0x81`)؛ spinlockها از مخزن صفحه، مخزن جداول صفحه و جدول VFS میزبان محافظت می‌کنند. APها تایمرهای LAPIC خود را اجرا می‌کنند و شمارنده‌های tick مستقل به ازای هر CPU دارند، اما صف اجرای زمان‌بند روی BSP باقی می‌ماند.
- **بوت تأییدشده در CI** — گردش کار `Kernel` هسته و ISO را می‌سازد، آن را با `-smp 2` در QEMU بوت می‌کند و نشست اسکریپتی را بررسی می‌کند (دموهای ring 3، fork/exec/ELF، COW، سطح FD، رفت‌وبرگشت VFS، churn، SMP آنلاین/IPIها، مسیر panic).

### وضعیت در یک نگاه

| | |
|---|---|
| نسخه | `0.1.0` (آزمایشی؛ هنوز انتشار برچسب‌خورده‌ای نیست) |
| CLI فضای کاربر | Blood خالص 0.0.30، صفر وابستگی، ۴۸ تست VM |
| تصویر هسته | `kernel.elf` x86-64 قابل بوت / ISO گروپ؛ هسته Blood + مرز بوت حداقلی |
| CI هسته | Check، lint، ساخت، ISO، بوت اسکریپتی QEMU (`-smp 2`) |
| جواز | MIT (تنها کد اصلی — [جواز](#جواز) را ببینید) |

## شروع سریع

### پیش‌نیازها

- **Blood 0.0.30** (در `package.blood` و `kernel/package.blood` ثابت شده)
- **Clang/LLD** (Clang 16+) برای پیوند بومی و اسمبل هسته
- **برای تصویر هسته:** QEMU (`qemu-system-x86_64`) و برای ISO، `grub-mkrescue` (`grub-pc-bin`، `xorriso`، `mtools`)

نصب Blood 0.0.30:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### ساخت و اجرای CLI فضای کاربر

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

`bloodos info` مرحله ساخت را گزارش می‌دهد و صریحاً می‌گوید که CLI فضای کاربر هسته نیست:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### ساخت و بوت هسته

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

خروجی سریالی آغازین مورد انتظار:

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

`scripts/run-qemu.sh` یک نشست اسکریپتی اجرا می‌کند و در صورت نیامدن همه نشانه‌های مورد انتظار شکست می‌خورد (بررسی‌های ring 3 hello/خطا/قابلیت، fork، exec، لودر ELF، `syscall`/`sysret`، waitpid، عملیات FD، فورک COW، VFS دوطرفه، churn، SMP آنلاین/IPIها، panic هسته).

## شل هسته

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="شل هسته bloodOS در QEMU: خروجی help و اعلان bloodOS> روی COM1" width="100%">
</p>

<p align="center">
  <sub>کنسول سریالی QEMU — خروجی <code>help</code> و اعلان <code>bloodOS&gt;</code> روی COM1.</sub>
</p>

شل هسته خطوط را از COM1 می‌خواند. برای فهرست کامل فرمان‌ها `help` را اجرا کنید.

| فرمان | توضیح |
|---|---|
| `help` | فهرست فرمان‌های شل را چاپ می‌کند. |
| `status` | وضعیت بوت هسته، تایمر، زمان‌بند، CPU، حالت کاربر و خلاصه VFS. |
| `ticks` | شمارنده tick تایمر PIT را چاپ می‌کند. |
| `ps` | جدول رشته‌ها را چاپ می‌کند: شاخص، PID، نوع، وضعیت، tickها، شمارنده کار، کد خروج، قابلیت‌ها، نام. |
| `spawn` / `kill N` | یک رشته کاری هسته را شروع می‌کند / رشته با شاخص `N` را می‌کشد. |
| `cpus` | وضعیت آنلاین هر CPU، tickهای تایمر BSP، حلقه‌های بیکاری AP و شمارنده‌های IPI توقف TLB. |
| `ls` | VFS در حافظه را فهرست می‌کند. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | ایجاد پوشه، نوشتن/خواندن فایل، فهرست VFS در حافظه و محدود کردن بایت‌های ذخیره‌شده. |
| `run N` | برنامه کاربر `N` را در فضای آدرس خودش شروع می‌کند (پایین را ببینید). |
| `churn N` | `N` پروسه را ایجاد و جمع‌آوری می‌کند تا بازیابی جداول صفحه آزموده شود. |
| `echo X` | `X` را چاپ می‌کند. |
| `panic` | `#UD` و مسیر panic هسته را فعال می‌کند (توسط تست بوت استفاده می‌شود). |
| `halt` | هسته را از طریق دستگاه debug-exit در QEMU متوقف می‌کند. |

### برنامه‌های نمایشی `run N`

| N | دمو | چه چیزی را می‌آزماید |
|---|---|---|
| ۰ | `hello` | ورود ring 3، فراخوانی `write`، `exit`. |
| ۱ | `fault` | کد عملیات نامعتبر در ring 3 → `USERFAULT`، پروسه کشته می‌شود، شل زنده می‌ماند. |
| ۲ | `spin` | دو پروسه قابل پیش‌دستی ring 3 tickهای تایمر را جمع می‌کنند. |
| ۳ | `file` | `open`/`read` روی فایل‌های داخلی و منتشرشده در VFS. |
| ۴ | `nocap` | ماسک قابلیت `open` را رد می‌کند. |
| ۵ | `peek` | خواندن حافظه هسته فقط برای ناظر از سوی کاربر خطا می‌دهد (`CR2=0x100000`). |
| ۶ | `read0` | خواندن غیرمسدودکننده کنسول ۰ بایت برمی‌گرداند. |
| ۷ | `fork` | فورک با شاخه‌های جداگانه والد/فرزند. |
| ۸ | `exec` | `exec` تصویر پروسه را با یک blob داخلی جایگزین می‌کند. |
| ۹ | `syscall`/`sysret` | مسیر فرمان `syscall` با وضعیت GS به ازای هر CPU. |
| ۱۰ | `waitfork` | والد در `wait` مسدود می‌شود و وضعیت خروج فرزند را جمع می‌کند. |
| ۱۱ | `fdops` | `open(O_CREAT)`، `write`، `read`، `readdir`، `unlink` روی VFS میزبان. |
| ۱۲ | `loader` | `init.elf` ثابت ELF64 که با `argv`/`envp` بارگذاری می‌شود. |
| ۱۳ | `cow` | فورک کپی هنگام نوشتن: فرزند `C` را می‌بیند، والد هنوز `A` را. |

## مرجع CLI

`bloodos <فرمان> [args...]` به‌عنوان یک پروسه عادی روی میزبان اجرا می‌شود.

| فرمان | توضیح |
|---|---|
| `bloodos version` | `bloodOS <version> (<stage>)` را چاپ می‌کند. |
| `bloodos info` | خلاصه پروسه: نسخه، مرحله، زنجیره ابزار، cwd، تعداد argv/env، زمان Unix، `kernel none`. |
| `bloodos env [name]` | محیط را به صورت خطوط `NAME=value` فهرست می‌کند، یا یک متغیر را چاپ می‌کند (خطا با `not set: <name>`). |
| `bloodos path join <base> <child> ...` | قطعات مسیر را بدون جداکننده‌های دوگانه به هم می‌چسباند. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | تجزیه مسیر. |
| `bloodos path normalize <value>` | `.`، `..` و جداکننده‌های تکراری را جمع می‌کند؛ در ریشه متوقف می‌شود. |
| `bloodos stat <path>` | `size <n> bytes (<human>)` یا `missing: <path>` را چاپ می‌کند. |
| `bloodos ls [path]` | یک پوشه را فهرست می‌کند و پوشه‌ها را با `/` علامت می‌زند. |
| `bloodos cat <path>` | یک فایل را چاپ می‌کند. |
| `bloodos wc <path>` | `<lines> <words> <bytes> <name>` را چاپ می‌کند. |
| `bloodos sysinfo` | حقایق میزبان: OS، cwd، home، shell، tmpdir، تعداد env، ورودی‌های PATH، زمان Unix، `kernel none`. |
| `bloodos vfs demo` | دموی VFS در حافظه: نوشتن، خواندن، فهرست، حذف. |
| `bloodos proc demo` | دموی جدول پروسه‌ها: ایجاد، وضعیت، خروج، جمع‌آوری. |
| `bloodos alloc-sim` | دموی تخصیص‌دهنده first-fit: تقسیم، آزادسازی، استفاده مجدد، ادغام. |
| `bloodos sched-sim [quantum] [work...]` | شبیه‌سازی زمان‌بند round-robin (quantum پیش‌فرض ۲، بارها `7 4 5`). |
| `bloodos syscall-sim` | شبیه‌سازی ارسال فراخوانی‌های سیستم با شماره‌های Linux x86-64 و شکل‌های errno. |
| `bloodos ring-sim` | دموی بافر حلقه‌ای با ظرفیت ثابت: پر کردن، بازنویسی، نگاه، تخلیه. |
| `bloodos shell [script]` | خطوط اسکریپت را با لوله‌های `\|` اجرا می‌کند؛ بدون اسکریپت stdin را می‌خواند. |
| `bloodos grep <needle>` | خطوط ورودی لوله را که `<needle>` دارند فیلتر می‌کند. |
| `bloodos count` | خطوط ورودی لوله را می‌شمارد. |
| `bloodos help` | کاربرد، گزینه‌ها و مثال‌ها را چاپ می‌کند. |

**گزینه‌های عمومی**

| گزینه | معنا |
|---|---|
| `-h`، `--help` | نمایش راهنما. |
| `-V`، `--version` | نمایش نسخه. |
| `-o`، `--output <file>` | نوشتن خروجی فرمان در فایل به‌جای stdout. |
| `-c`، `--command <script>` | اجرای خطوط اسکریپت شل با لوله‌ها، مثلاً `bloodos -c 'env \| grep PATH \| count'`. |

> **یادداشت:** `sched-sim`، `alloc-sim`، `ring-sim`، `syscall-sim`، `vfs demo` و `proc demo` نمونه‌های اولیه/شبیه‌سازی‌های فضای کاربر روی حافظه معمولی هستند. زمان‌بند، تخصیص‌دهنده و VFS واقعی همان‌هایی هستند که در تصویر هسته قابل بوت قرار دارند.

## ساختار مخزن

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

## تست‌ها و CI

**فضای کاربر**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

گردش کار Linux (`.github/workflows/linux.yml`) همه موارد بالا را اجرا می‌کند، باینری بومی `bloodos` را می‌سازد و مجموعه یکپارچگی را روی `ubuntu-latest` اجرا می‌کند.

**هسته**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

گردش کار هسته (`.github/workflows/kernel.yml`) بسته هسته را بررسی و lint می‌کند، `kernel.elf` و `bloodos.iso` را می‌سازد، سپس ISO را با `-smp 2` در QEMU بوت می‌کند. اسکریپت بوت خروجی ring 3، رد قابلیت، بازیابی خطای کاربر، fork/exec، `syscall`/`sysret`، `wait`، سطح FD، بارگذاری ELF64 با `argv`/`envp`، جداسازی COW، دید دوطرفه VFS، بازیابی جداول صفحه (`churn 30`)، آنلاین بودن هر دو CPU با AP TLB-shootdown IPIها و مسیر نهایی panic `#UD` را بررسی می‌کند.

## نقشه راه

| فاز | هدف | وضعیت |
|---|---|---|
| ۰ | ابزارهای فضای کاربر و لایه کتابخانه | نسخه پایه `0.1.0`؛ CLI Blood خالص و ماژول‌های هسته |
| ۱ | هسته فضای کاربر و نمونه‌های نزدیک به هسته | VFS، جدول پروسه‌ها، حقایق میزبان، لوله‌های شل، شبیه‌سازی‌های تخصیص‌دهنده/حلقه/زمان‌بند/فراخوانی سیستم |
| راه‌اندازی هسته | هسته x86-64 قابل بوت با پروسه‌ها، حافظه و پایه‌های SMP | **روی `main` (منتشرنشده):** ring 3، فراخوانی‌های سیستم، فورک COW، ELF64 ثابت، VFS میزبان، بازیابی صفحات، شروع AP و TLB shootdown IPIها |
| سازگاری با ABI لینوکس | اجرای باینری‌های ثابت لینوکس بدون تغییر | شروع نشده؛ شکاف‌ها در سطح فراخوانی‌های سیستم و لودر باقی است |

فازهای کامل، معیارهای خروج و موانع در [docs/ROADMAP.md](../../docs/ROADMAP.md) است. اولویت‌های فعلی صف‌های اجرای هر CPU با تغذیه تایمرهای LAPIC، VFS/ذخیره‌سازی غنی‌تر، پشتیبانی ELF پویا و سهمیه/حسابداری قوی‌تر است.

## محدودیت‌ها

**شکاف‌های زنجیره ابزار (Blood 0.0.30)**

- هدف freestanding/بیرون‌ازسیستم وجود ندارد؛ Blood پلتفرم‌های میزبان را هدف می‌گیرد و زمان اجرا پیوند می‌دهد.
- اسمبلی درون‌خطی یا درون‌ساخت‌های ویژه برای جداول توصیف‌گر، تله‌ها، جداول صفحه یا ورود `syscall` وجود ندارد.
- مدل حافظه خام فرار/ناامن برای MMIO، جداول صفحه یا ساختارهای توصیف‌گر وجود ندارد.
- حالت زمان اجرا بدون تخصیص وجود ندارد؛ بنابراین ساختارهای داده هسته از مخزن‌های اندازه ثابت استفاده می‌کنند.
- ABI خام فراخوانی سیستم یا کنترل چیدمان ورود/پیونددهنده سفارشی وجود ندارد.

این شکاف‌ها دلیل استفاده هسته از مرز سخت‌افزار حداقلی اسمبلی/C (`boot/`) با فهرست صریح نمادهای FFI در `kernel/package.blood` است؛ Blood همچنان لایه سیاست هسته است.

**محدودیت‌های فعلی هسته**

- **SMP:** APها آنلاین هستند، tickهای تایمر LAPIC خود را می‌گیرند و IPIهای توقف TLB را سرویس می‌دهند، اما صف اجرا و زمان‌بند هنوز فقط روی BSP هستند؛ هیچ کار کاربری روی APها اجرا نمی‌شود و صف‌های اجرای هر CPU هنوز پیاده‌سازی نشده‌اند.
- **ELF:** تنها `ET_EXEC` ثابت x86-64 — بدون `PT_INTERP`، پیوند پویا، جابه‌جایی یا ASLR؛ `argv`/`envp` به ۴ ورودی × ۳۲ بایت محدود است.
- **ذخیره‌سازی و VFS:** تنها حافظه فرار — بدون درایور بلوک یا سیستم فایل پایدار. VFS شل ۸ ورودی با مسیرهای آگاه از پوشه، سهمیه بایت و حسابداری بایت دارد؛ جدول فایل‌های کاربر میزبان تخت (بدون پوشه) و ثابت در ۱۲ × 8 KiB است.
- **حافظه و سهمیه‌ها:** مخزن‌های ثابت (اسلات‌ها، نواحی، FDها، صفحات جدول) با ماسک‌های قابلیت پایه و سهمیه بایت VFS شل؛ بدون حسابداری بایت به ازای هر پروسه، صفحه‌بندی بر حسب تقاضا یا سیگنال‌ها.
- **خطاها:** خطاهای کاربر پروسه را می‌کشند؛ خطاهای هسته به panic و توقف منتهی می‌شوند.
- **کومه هسته:** کومه Blood در هسته قابل استفاده نیست؛ ساختارهای هسته از مخزن‌های ثابت استفاده می‌کنند.
- **ABI لینوکس:** پیاده‌سازی نشده. هسته از شماره‌های فراخوانی سیستم خودش ۱–۱۲ استفاده می‌کند؛ `syscallsim` تنها یک جدول ارسال با شماره‌گذاری لینوکس را شبیه‌سازی می‌کند.

دفتر کامل شکاف‌ها در [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md)، [docs/BOOT.md](../../docs/BOOT.md) و [docs/BUGS.md](../../docs/BUGS.md) است.

## سهم‌دهی

مسائل و درخواست‌های کشش پذیرفته می‌شوند. پیش از باز کردن PR:

۱. دروازه‌های فضای کاربر را اجرا کنید (`blood check`، `blood lint src/`، `blood test --engine vm --all-reaching`، `bash tests/integration.sh ./bloodos`).
۲. برای تغییرات هسته، check/lint هسته و تست بوت QEMU را اجرا کنید، یا تأیید کنید که گردش کار `Kernel` می‌گذرد.
۳. ادعاها را به کد و تست‌ها پیوند دهید؛ اگر Blood 0.0.30 نمی‌تواند چیزی را بیان کند، آن را در [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) ثبت کنید نه اینکه با کد کپی‌شده یا قرضی دور بزنید.
۴. کدی که از هسته لینوکس یا پروژه‌های دیگر کپی شده اضافه نکنید؛ لینوکس تنها به‌عنوان مرجع فقط‌خواندنی برای شکل واسط‌ها مطالعه می‌شود.

## جواز

MIT برای کد اصلی این مخزن — [LICENSE](../../LICENSE) را ببینید. هسته لینوکس تنها به‌عنوان مرجع فقط‌خواندنی درباره شکل‌گیری لایه فراخوانی‌های سیستم مطالعه می‌شود؛ هیچ کد منبع هسته‌ای اینجا کپی، انتقال یا بازتوزیع نمی‌شود و جواز هسته لینوکس به این کد گسترش نمی‌یابد.
