<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — مشروع نظام تشغيل x86-64 مرحلي مكتوب بلغة Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="الرخصة: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **مشروع نظام تشغيل مرحلي مكتوب بلغة Blood.**<br>
  واجهة سطر أوامر وطبقة مكتبات في فضاء المستخدم مكتوبة بـ Blood الخالص، بالإضافة إلى صورة نواة x86-64 قابلة للإقلاع تدعم عمليات ring 3 وfork بالنسخ عند الكتابة ومحمّل ELF64 ثابت وVFS في الذاكرة وتهيئة SMP.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="غلاف bloodOS — نواة x86-64 قابلة للإقلاع، ring 3، fork COW، ELF64 ثابت، تهيئة SMP" width="100%">
</p>

## اللغة

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <strong>العربية</strong> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="تابعني على X"></a>
</p>

> **حالة المشروع: تجريبي (`0.1.0`، لا يوجد إصدار موسوم بعد).** يحتوي `main` على عمل تهيئة النواة الجاري ونواة فضاء المستخدم للمرحلة 1. تُقلع النواة في QEMU وتجتاز اختبار إقلاع آلي في CI، لكنها **ليست نظام تشغيل صالحاً للاستخدام بعد**: المجدول يشغّل قائمة انتظار واحدة على BSP، والتخزين متطاير، ومحمّل ELF يتعامل فقط مع صور `ET_EXEC` الثابتة، وأخطاء النواة تؤدي إلى panic. راجع [القيود](#القيود) و[GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## المحتويات

- [نظرة عامة](#نظرة-عامة)
- [القدرات الحالية](#القدرات-الحالية)
- [البدء السريع](#البدء-السريع)
- [صدفة النواة](#صدفة-النواة)
- [مرجع CLI](#مرجع-cli)
- [هيكل المستودع](#هيكل-المستودع)
- [الاختبارات وCI](#الاختبارات-وci)
- [خارطة الطريق](#خارطة-الطريق)
- [القيود](#القيود)
- [المساهمة](#المساهمة)
- [الرخصة](#الرخصة)

## نظرة عامة

bloodOS محاولة لبناء نظام تشغيل بلغة [Blood](https://github.com/anomalyco/blood) 0.0.29 مع الإفصاح الصريح عما تستطيع سلسلة الأدوات التعبير عنه وما لا تستطيع. المستودع منظّم على مراحل، لكل منها معيار خروج قابل للتحقق:

1. **أساس فضاء المستخدم (`src/`)** — واجهة `bloodos` عاملة ووحدات مكتبات و48 اختبار VM. هذا الكود هو Blood خالص، بلا تبعيات خارجية ولا FFI.
2. **نواة فضاء المستخدم والنماذج الأولية (`src/`)** — VFS في الذاكرة وجدول عمليات وطبقة حقائق المضيف ومحرك صدفة/خطوط أنابيب، إضافة إلى نماذج أولية قابلة للاختبار لهياكل بيانات على شكل النواة (مخصّص first-fit، مخزن حلقي، مجدول round-robin، جدول توزيع نداءات النظام).
3. **تهيئة نواة قابلة للإقلاع (`boot/`، `kernel/`، `user/`)** — صورة نواة x86-64 حقيقية تُقلع تحت QEMU عبر ISO متعدد الإقلاع من GRUB. سياسة النواة — صدفة تسلسلية وتوزيع أوامر وVFS في الذاكرة وقرارات الخيوط — هي Blood. حدود العتاد (stub الإقلاع، جداول الواصفات، stubs الاستثناءات/المؤقت، تبديل السياق وshim وقت التشغيل) تبقى عمداً قليلاً من التجميع/C لأن Blood 0.0.29 لا يملك هدف freestanding ولا تجميعاً مضمّناً ولا وصولاً متطايراً للذاكرة الخام.

يفصل المشروع بين أمرين: **واجهة `bloodos` في فضاء المستخدم** عملية مضيف عادية وتُبلغ `kernel none`؛ و**صورة النواة** أثر منفصل يُبنى من `kernel/` و`boot/`.

## القدرات الحالية

### فضاء المستخدم (واجهة `bloodos`)

- **Blood خالص، بلا تبعيات** — يُبلغ `blood pkg lock` عن صفر تبعيات مُتحقق منها؛ لا C ولا Rust ولا TypeScript ولا Node ولا FFI في `src/`.
- **14 وحدة مكتبات** تغطي المسارات وتحليل الوسائط والوصول للبيئة وعمليات الملفات ومعلومات العمليات وبيانات الإصدار وVFS في الذاكرة وجداول العمليات وحقائق المضيف وخطوط أنابيب الصدفة والمخصّص والمخزن الحلقي والمجدول ومحاكاة توزيع نداءات النظام.
- **48 اختبار VM** على طبقات Blood الحتمية في الذاكرة، إضافة إلى مجموعة تكامل للصدفة.
- **خطوط أنابيب نصية** عبر `bloodos -c 'env | grep PATH | count'` أو `bloodos shell`.

### نواة x86-64 قابلة للإقلاع

- **الإقلاع والصدفة** — ISO متعدد الإقلاع من GRUB → منصة انتقال 32→64 بت للوضع الطويل → مدخل نواة Blood؛ صدفة تسلسلية COM1 مع توزيع أوامر داخل النواة.
- **المؤقت والمجدول الاستباقي** — PIT بتردد 100 هرتز على متجه IDT 32؛ جدولة round-robin كل 5 نبضات بين خيوط النواة وعمليات ring 3.
- **الاستثناءات وعزل الأخطاء** — متجهات IDT 0–31 تطبع المتجه والاسم ورمز الخطأ وRIP (وCR2 عند `#PF`) قبل التوقف؛ أخطاء وضع المستخدم تقتل العملية المخالفة (`status 139`) وتعيد التحكم إلى الصدفة.
- **عمليات ring 3** — جداول صفحات لكل عملية مع تعيينات نواة للمشرف فقط، ومنطقة مستخدم مخصصة عند `0x40000000`، وتبديل مكدس عبر TSS، وخانات مستخدم قابلة للاستباق، وأقنعة قدرات لكل عملية (`console`، `vfs`، `ticks`) بحصص ثابتة.
- **نداءات النظام** — كل من `int 0x80` و`syscall`/`sysret` (مع `swapgs` وحالة GS لكل CPU): `write`، `exit`، `ticks`، `read`، `open` (بما فيها `O_CREAT`)، `close`، `fork`، `exec`، `yield`، `wait`، `readdir`، `unlink`.
- **`fork` بالنسخ عند الكتابة** — جداول صفحات 4 KiB فوق مجمّع صفحات 16 MiB بعدّ مراجع؛ الكتابة في الصفحات المشتركة تسبب فخاً وتنسخ؛ تُستعاد جداول الصفحات والصفحات عند الخروج (`churn 30`).
- **محمّل ELF64 ثابت** — `exec` يحمّل صور `ET_EXEC` من VFS المستضاف مع `argc` و`argv` و`envp`؛ يُجمَّع `user/init.S` إلى `init.elf` ثابت حقيقي وقت البناء.
- **VFS في الذاكرة وواصفات المستخدم** — VFS الخاص بصدفة Blood واعٍ للمجلدات (يُتحقق من الآباء عند الإنشاء/الكتابة)، ويفرض حصة بايتات قابلة للضبط (`vfs quota <bytes>`)، ويُبلغ عن البايتات المستخدمة/السعة في `vfs list`؛ ينشر الملفات في جدول مستضاف (12 ملفاً × 8 KiB) تعمل عليه `open`/`read`/`write`/`readdir`/`unlink` للمستخدم، وترى `vfs read`/`vfs list` في الصدفة الملفات التي أنشأها المستخدم.
- **تهيئة SMP** — تحليل ACPI MADT، وتمكين x2APIC، وإقلاع AP عبر INIT-SIPI-SIPI باستخدام `boot/ap_trampoline.S`، وحالة لكل CPU وIPIs لإبطال TLB (المتجه `0x81`)؛ Spinlocks تحمي مجمّع الصفحات ومجمّع جداول الصفحات وجدول VFS المستضاف. تشغّل APs مؤقتات LAPIC خاصة بها وتحفظ عدّادات نبضات مستقلة لكل CPU، لكن قائمة انتظار المجدول تبقى على BSP.
- **إقلاع مُتحقق منه في CI** — سير عمل `Kernel` يبني النواة وISO ويقلعها في QEMU بـ `-smp 2` ويتحقق من الجلسة النصية (عروض ring 3، fork/exec/ELF، COW، سطح FD، ذهاب وإياب VFS، churn، SMP متصل/IPIs، مسار panic).

### الحالة باختصار

| | |
|---|---|
| الإصدار | `0.1.0` (تجريبي؛ لا إصدار موسوم بعد) |
| واجهة فضاء المستخدم | Blood خالص 0.0.29، صفر تبعيات، 48 اختبار VM |
| صورة النواة | `kernel.elf` x86-64 قابلة للإقلاع / ISO من GRUB؛ نواة Blood + حدود إقلاع دنيا |
| CI النواة | Check وlint وبناء وISO وإقلاع QEMU آلي (`-smp 2`) |
| الرخصة | MIT (الكود الأصلي فقط — راجع [الرخصة](#الرخصة)) |

## البدء السريع

### المتطلبات المسبقة

- **Blood 0.0.29** (مثبّت في `package.blood` و`kernel/package.blood`)
- **Clang/LLD** (Clang 16+) للربط الأصلي وتجميع النواة
- **لصورة النواة:** QEMU (`qemu-system-x86_64`) وللـ ISO أداة `grub-mkrescue` (`grub-pc-bin`، `xorriso`، `mtools`)

تثبيت Blood 0.0.29:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### بناء وتشغيل واجهة فضاء المستخدم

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

يُبلغ `bloodos info` عن مرحلة البناء ويصرّح بأن واجهة فضاء المستخدم ليست نواة:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### بناء النواة وإقلاعها

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

المخرجات التسلسلية الافتتاحية المتوقعة:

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

يشغّل `scripts/run-qemu.sh` جلسة نصية ويفشل ما لم تظهر كل العلامات المتوقعة (فحوص hello/الخطأ/القدرات في ring 3، fork، exec، محمّل ELF، `syscall`/`sysret`، waitpid، عمليات FD، fork COW، VFS ثنائي الاتجاه، churn، SMP متصل/IPIs، panic النواة).

## صدفة النواة

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="صدفة نواة bloodOS في QEMU: مخرجات help ومؤشر bloodOS> على COM1" width="100%">
</p>

<p align="center">
  <sub>طرفية QEMU التسلسلية — مخرجات <code>help</code> ومؤشر <code>bloodOS&gt;</code> على COM1.</sub>
</p>

تقرأ صدفة النواة الأسطر من COM1. شغّل `help` لقائمة الأوامر الكاملة.

| الأمر | الوصف |
|---|---|
| `help` | يطبع قائمة أوامر الصدفة. |
| `status` | حالة إقلاع النواة والمؤقت والمجدول وCPU ووضع المستخدم وملخص VFS. |
| `ticks` | يطبع عدّاد نبضات مؤقت PIT. |
| `ps` | يطبع جدول الخيوط: الفهرس، PID، النوع، الحالة، النبضات، عدّاد العمل، رمز الخروج، القدرات، الاسم. |
| `spawn` / `kill N` | يبدأ خيط عمل في النواة / يقتل الخيط ذا الفهرس `N`. |
| `cpus` | حالة الاتصال لكل CPU، نبضات مؤقت BSP، حلقات خمول APs، وعدّادات IPI لإبطال TLB. |
| `ls` | يسرد VFS في الذاكرة. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | إنشاء مجلدات، كتابة/قراءة ملفات، سرد VFS في الذاكرة، وتحديد سقف البايتات المخزنة. |
| `run N` | يشغّل برنامج المستخدم `N` في فضاء عنونة خاص به (انظر أدناه). |
| `churn N` | ينشئ ويحصد `N` عملية لاختبار استعادة جداول الصفحات. |
| `echo X` | يطبع `X`. |
| `panic` | يطلق `#UD` ومسار panic في النواة (يستخدمه اختبار الإقلاع). |
| `halt` | يوقف النواة عبر جهاز debug-exit في QEMU. |

### برامج العرض `run N`

| N | العرض | ما يختبره |
|---|---|---|
| 0 | `hello` | دخول ring 3، نداء `write`، `exit`. |
| 1 | `fault` | تعليمة غير صالحة في ring 3 → `USERFAULT`، تُقتل العملية، والصدفة تبقى. |
| 2 | `spin` | عمليتان استباقيتان في ring 3 تجمعان نبضات المؤقت. |
| 3 | `file` | `open`/`read` على ملفات مدمجة ومنشورة في VFS. |
| 4 | `nocap` | قناع القدرات يرفض `open`. |
| 5 | `peek` | قراءة المستخدم لذاكرة نواة مخصصة للمشرف تفشل (`CR2=0x100000`). |
| 6 | `read0` | قراءة غير حاجزة من الطرفية تعيد 0 بايت. |
| 7 | `fork` | fork بفرعين منفصلين للأب والابن. |
| 8 | `exec` | `exec` يستبدل صورة العملية بكتلة مدمجة. |
| 9 | `syscall`/`sysret` | مسار تعليمة `syscall` مع حالة GS لكل CPU. |
| 10 | `waitfork` | الأب يحجب في `wait` ويحصد حالة خروج الابن. |
| 11 | `fdops` | `open(O_CREAT)` و`write` و`read` و`readdir` و`unlink` على VFS المستضاف. |
| 12 | `loader` | `init.elf` ثابت ELF64 يُحمّل مع `argv`/`envp`. |
| 13 | `cow` | `fork` بالنسخ عند الكتابة: الابن يرى `C` والأب ما زال يرى `A`. |

## مرجع CLI

يعمل `bloodos <أمر> [args...]` كعملية عادية على المضيف.

| الأمر | الوصف |
|---|---|
| `bloodos version` | يطبع `bloodOS <version> (<stage>)`. |
| `bloodos info` | ملخص العملية: الإصدار، المرحلة، سلسلة الأدوات، cwd، عدد argv/env، وقت Unix، `kernel none`. |
| `bloodos env [name]` | يسرد البيئة كأسطر `NAME=value` أو يطبع متغيراً واحداً (يفشل بـ `not set: <name>`). |
| `bloodos path join <base> <child> ...` | يدمج مقاطع المسار دون فواصل مزدوجة. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | تفكيك المسار. |
| `bloodos path normalize <value>` | يطوي `.` و`..` والفوارض المتكررة؛ يتوقف عند الجذر. |
| `bloodos stat <path>` | يطبع `size <n> bytes (<human>)` أو `missing: <path>`. |
| `bloodos ls [path]` | يسرد مجلداً مع تمييز المجلدات بـ `/`. |
| `bloodos cat <path>` | يطبع ملفاً. |
| `bloodos wc <path>` | يطبع `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | حقائق المضيف: OS، cwd، home، shell، tmpdir، عدد env، مدخلات PATH، وقت Unix، `kernel none`. |
| `bloodos vfs demo` | عرض VFS في الذاكرة: كتابة، قراءة، سرد، حذف. |
| `bloodos proc demo` | عرض جدول العمليات: إنشاء، حالة، خروج، حصد. |
| `bloodos alloc-sim` | عرض مخصّص first-fit: تقسيم، تحرير، إعادة استخدام، دمج. |
| `bloodos sched-sim [quantum] [work...]` | محاكاة مجدول round-robin (الكم الافتراضي 2، الأحمال `7 4 5`). |
| `bloodos syscall-sim` | محاكاة توزيع نداءات النظام بأرقام Linux x86-64 وأشكال errno. |
| `bloodos ring-sim` | عرض مخزن حلقي بسعة ثابتة: ملء، كتابة فوقية، نظرة، تفريغ. |
| `bloodos shell [script]` | يشغّل أسطر نصية بخطوط أنابيب `\|`؛ يقرأ stdin إن لم يُعطَ نص. |
| `bloodos grep <needle>` | يرشّح أسطر الإدخال الممرّرة التي تحتوي `<needle>`. |
| `bloodos count` | يعدّ أسطر الإدخال الممرّرة. |
| `bloodos help` | يطبع الاستخدام والخيارات والأمثلة. |

**الخيارات العامة**

| الخيار | المعنى |
|---|---|
| `-h`, `--help` | إظهار المساعدة. |
| `-V`, `--version` | إظهار الإصدار. |
| `-o`, `--output <file>` | كتابة مخرجات الأمر إلى ملف بدلاً من stdout. |
| `-c`, `--command <script>` | تشغيل أسطر نصية للصدفة بخطوط أنابيب، مثل `bloodos -c 'env \| grep PATH \| count'`. |

> **ملاحظة:** `sched-sim` و`alloc-sim` و`ring-sim` و`syscall-sim` و`vfs demo` و`proc demo` نماذج أولية/محاكاة في فضاء المستخدم فوق ذاكرة عادية. المجدول والمخصّص وVFS الحقيقيون هم الموجودون داخل صورة النواة القابلة للإقلاع.

## هيكل المستودع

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

## الاختبارات وCI

**فضاء المستخدم**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

يشغّل سير عمل Linux (`.github/workflows/linux.yml`) كل ما سبق، ويبني ثنائي `bloodos` الأصلي وينفّذ مجموعة التكامل على `ubuntu-latest`.

**النواة**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

يتحقق سير عمل النواة (`.github/workflows/kernel.yml`) من حزمة النواة ويشغّل lint عليها، ويبني `kernel.elf` و`bloodos.iso`، ثم يقلع ISO في QEMU بـ `-smp 2`. يتحقق سكربت الإقلاع من مخرجات ring 3 ورفض القدرات واستعادة أخطاء المستخدم وfork/exec و`syscall`/`sysret` و`wait` وسطح FD وتحميل ELF64 مع `argv`/`envp` وعزل COW ورؤية VFS ثنائية الاتجاه واستعادة جداول الصفحات (`churn 30`) واتصال المعالجين مع AP TLB-shootdown IPIs ومسار panic الأخير `#UD`.

## خارطة الطريق

| المرحلة | الهدف | الحالة |
|---|---|---|
| 0 | أدوات فضاء المستخدم وطبقة المكتبات | الإصدار الأساسي `0.1.0`؛ واجهة Blood خالص والوحدات الأساسية |
| 1 | نواة فضاء المستخدم ونماذج قريبة من النواة | VFS، جدول عمليات، حقائق المضيف، خطوط أنابيب الصدفة، محاكاة المخصّص/الحلقة/المجدول/نداءات النظام |
| تهيئة النواة | نواة x86-64 قابلة للإقلاع مع عمليات وذاكرة وأسس SMP | **على `main` (غير مُصدر):** ring 3، نداءات النظام، fork COW، ELF64 ثابت، VFS مستضاف، استعادة صفحات، إقلاع APs وTLB shootdown IPIs |
| توافق ABI مع Linux | تشغيل ثنائيات Linux الثابتة دون تعديل | لم يبدأ؛ تبقى فجوات في سطح نداءات النظام والمحمّل |

المراحل الكاملة ومعايير الخروج والمعوقات في [docs/ROADMAP.md](../../docs/ROADMAP.md). الأولويات الحالية هي قوائم انتظار تنفيذ لكل CPU تغذيها مؤقتات LAPIC، وVFS/تخزين أغنى، ودعم ELF ديناميكي، وحصص/محاسبة أقوى.

## القيود

**فجوات سلسلة الأدوات (Blood 0.0.29)**

- لا هدف freestanding/عتاد عارٍ؛ يستهدف Blood منصات المضيف ويربط وقت تشغيل.
- لا تجميع مضمّن ولا دوال باطنة خاصة لجداول الواصفات أو الفخاخ أو جداول الصفحات أو مدخل `syscall`.
- لا نموذج ذاكرة خام متطاير/غير آمن لـ MMIO أو جداول الصفحات أو هياكل الواصفات.
- لا وضع وقت تشغيل بلا تخصيص؛ لذا تستخدم هياكل بيانات النواة مجمّعات بحجم ثابت.
- لا ABI خام لنداءات النظام ولا تحكماً مخصصاً بالمدخل/تخطيط الرابط.

هذه الفجوات هي سبب استخدام النواة لحدود عتاد دنيا بالتجميع/C (`boot/`) مع قائمة رموز FFI صريحة في `kernel/package.blood`؛ يبقى Blood طبقة سياسة النواة.

**حدود النواة الحالية**

- **SMP:** APs متصلة وتتلقى نبضات مؤقت LAPIC خاصة وتخدم IPIs إبطال TLB، لكن قائمة الانتظار والمجدول ما زالا على BSP فقط؛ لا يعمل عمل مستخدم على APs وقوائم الانتظار لكل CPU غير منفذة بعد.
- **ELF:** فقط `ET_EXEC` ثابت x86-64 — لا `PT_INTERP` ولا ربط ديناميكي ولا إعادة تحديد ولا ASLR؛ `argv`/`envp` محدودان بـ 4 مدخلات × 32 بايت.
- **التخزين وVFS:** ذاكرة متطايرة فقط — لا مشغّل كتل ولا نظام ملفات دائم. يحتفظ VFS في الصدفة بـ 8 مدخلات بمسارات واعية للمجلدات وحصة بايتات ومحاسبة بايتات؛ جدول ملفات المستخدم المستضاف مسطّح (بلا مجلدات) وثابت عند 12 × 8 KiB.
- **الذاكرة والحصص:** مجمّعات ثابتة (خانات، مناطق، FDs، صفحات جداول) بأقنعة قدرات أساسية وحصة بايتات VFS الصدفة؛ لا محاسبة بايتات لكل عملية ولا ترحيل عند الطلب ولا إشارات.
- **الأخطاء:** أخطاء المستخدم تقتل العملية؛ أخطاء النواة تسبب panic وتوقف.
- **كومة النواة:** كومة Blood غير قابلة للاستخدام داخل النواة؛ تستخدم هياكل النواة مجمّعات ثابتة.
- **ABI Linux:** غير منفذ. تستخدم النواة أرقام نداءات نظام خاصة 1–12؛ `syscallsim` يحاكي فقط جدول توزيع بأرقام Linux.

السجل الكامل للفجوات في [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) و[docs/BOOT.md](../../docs/BOOT.md) و[docs/BUGS.md](../../docs/BUGS.md).

## المساهمة

نرحّب بالمشكلات وطلبات السحب. قبل فتح PR:

1. شغّل بوابات فضاء المستخدم (`blood check` و`blood lint src/` و`blood test --engine vm --all-reaching` و`bash tests/integration.sh ./bloodos`).
2. لتغييرات النواة، شغّل check/lint النواة واختبار إقلاع QEMU، أو تأكد من نجاح سير عمل `Kernel`.
3. أبقِ الادعاءات مرتبطة بالكود والاختبارات؛ إن لم يستطع Blood 0.0.29 التعبير عن شيء فوثّقه في [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) بدلاً من الالتفاف عليه بكود منسوخ أو مستعار.
4. لا تضف كوداً منسوخاً من نواة Linux أو مشاريع أخرى؛ تُدرس Linux فقط كمرجع للقراءة فقط لشكل الواجهات.

## الرخصة

MIT للكود الأصلي في هذا المستودع — راجع [LICENSE](../../LICENSE). تُدرس نواة Linux كمرجع للقراءة فقط لكيفية تشكّل طبقة نداءات النظام؛ لا يُنسخ أو يُنقل أو يُعاد توزيع أي كود مصدري للنواة هنا، ورخصة نواة Linux لا تمتد إلى هذا الكود.
