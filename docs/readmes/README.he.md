<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — פרויקט מערכת הפעלה x86-64 רב-שלבי ב-Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="רישיון: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **פרויקט מערכת הפעלה רב-שלבי שנכתב ב-Blood.**<br>
  CLI ושכבת ספריות במרחב המשתמש ב-Blood טהור, וכן תמונת ליבה x86-64 שניתנת לאתחול עם תהליכי ring 3, fork COW, טוען ELF64 סטטי, VFS בזיכרון ואתחול SMP.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="עטיפת bloodOS — ליבת x86-64 שניתנת לאתחול, ring 3, COW fork, ELF64 סטטי, אתחול SMP" width="100%">
</p>

## שפה

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <strong>עברית</strong> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="עקוב אחריי ב-X"></a>
</p>

> **סטטוס הפרויקט: ניסיוני (`0.1.0`, עדיין אין גרסה מתויגת).** `main` מכיל את עבודת אתחול הליבה הפעילה ואת ליבת מרחב המשתמש של שלב 1. הליבה מאתחלת ב-QEMU ועוברת בדיקת אתחול מתוסרטת ב-CI, אבל **היא עדיין אינה מערכת הפעלה שמישה**: המתזמן מריץ תור אחד על ה-BSP, האחסון נדיף, טוען ה-ELF מטפל רק בתמונות `ET_EXEC` סטטיות, ותקלות ליבה גורמות ל-panic. ראו [מגבלות](#מגבלות) ו-[GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## תוכן העניינים

- [סקירה כללית](#סקירה-כללית)
- [יכולות נוכחיות](#יכולות-נוכחיות)
- [התחלה מהירה](#התחלה-מהירה)
- [מעטפת הליבה](#מעטפת-הליבה)
- [מדריך CLI](#מדריך-cli)
- [מבנה המאגר](#מבנה-המאגר)
- [בדיקות ו-CI](#בדיקות-ו-ci)
- [מפת דרכים](#מפת-דרכים)
- [מגבלות](#מגבלות)
- [תרומה](#תרומה)
- [רישיון](#רישיון)

## סקירה כללית

bloodOS הוא ניסיון לבנות מערכת הפעלה ב-[Blood](https://github.com/anomalyco/blood) 0.0.29 תוך הצהרה מפורשת מה כלי הפיתוח יכולים לבטא ומה לא. המאגר מאורגן בשלבים, שלכל אחד קריטריון יציאה שניתן לבדיקה:

1. **בסיס מרחב המשתמש (`src/`)** — CLI `bloodos` עובד, מודולי ספרייה ו-48 בדיקות VM. הקוד הוא Blood טהור, ללא תלויות חיצוניות וללא FFI.
2. **ליבת מרחב המשתמש ואבות-טיפוס (`src/`)** — VFS בזיכרון, טבלת תהליכים, שכבת עובדות מארח, מנוע מעטפת/צינורות, ואבות-טיפוס ניתנים לבדיקה של מבני נתונים בצורת ליבה (מקצה first-fit, חוצץ טבעתי, מתזמן round-robin, טבלת שיגור קריאות מערכת).
3. **אתחול ליבה ניתנת לאתחול (`boot/`, `kernel/`, `user/`)** — תמונת ליבה x86-64 אמיתית שמאתחלת ב-QEMU דרך ISO multiboot של GRUB. מדיניות הליבה — מעטפת טורית, שיגור פקודות, VFS בזיכרון והחלטות חוטים — היא Blood. גבול החומרה (stub אתחול, טבלאות מתארים, stubs חריגות/טיימר, החלפת הקשר ו-shim זמן ריצה) נשמר בכוונה למינימום אסמבלי/C כי ל-Blood 0.0.29 אין יעד freestanding, אסמבלי מוטבע או גישה תנודתית לזיכרון גולמי.

הפרויקט מפריד בין שני דברים: **ה-CLI `bloodos` במרחב המשתמש** הוא תהליך מארח רגיל ומדווח `kernel none`; **תמונת הליבה** היא ארטיפקט נפרד שנבנה מ-`kernel/` ו-`boot/`.

## יכולות נוכחיות

### מרחב המשתמש (CLI `bloodos`)

- **Blood טהור, אפס תלויות** — `blood pkg lock` מדווח על אפס תלויות מאומתות; אין C, Rust, TypeScript, Node או FFI ב-`src/`.
- **14 מודולי ספרייה** המכסים נתיבים, ניתוח ארגומנטים, גישה לסביבה, פעולות קבצים, מידע תהליכים, מטא-נתוני גרסה, VFS בזיכרון, טבלאות תהליכים, עובדות מארח, צינורות מעטפת, מקצה, חוצץ טבעתי, מתזמן והדמיות שיגור קריאות מערכת.
- **48 בדיקות VM** על שכבות הזיכרון הדטרמיניסטיות של Blood, וכן חבילת אינטגרציה למעטפת.
- **צינורות מתוסרטים** דרך `bloodos -c 'env | grep PATH | count'` או `bloodos shell`.

### ליבת x86-64 ניתנת לאתחול

- **אתחול ומעטפת** — ISO multiboot של GRUB → טרמפולינת מצב ארוך 32→64 סיביות → כניסת ליבת Blood; מעטפת טורית COM1 עם שיגור פקודות בתוך הליבה.
- **טיימר ומתזמן preemptive** — PIT ב-100 Hz על וקטור IDT 32; תזמון round-robin כל 5 tick בין חוטי ליבה לתהליכי ring 3.
- **חריגות ובידוד תקלות** — וקטורי IDT 0–31 מדפיסים וקטור, שם, קוד שגיאה ו-RIP (בתוספת CR2 עבור `#PF`) לפני עצירה; תקלות במצב משתמש הורגות את התהליך הפוגע (`status 139`) ומחזירות שליטה למעטפת.
- **תהליכי ring 3** — טבלאות עמודים לכל תהליך עם מיפויי ליבה למפקח בלבד, אזור משתמש ייעודי ב-`0x40000000`, החלפת מחסנית דרך TSS, משבצות משתמש preemptible ומסכות יכולות לכל תהליך (`console`, `vfs`, `ticks`) עם מכסות קבועות.
- **קריאות מערכת** — גם `int 0x80` וגם `syscall`/`sysret` (עם `swapgs` ומצב GS לכל CPU): `write`, `exit`, `ticks`, `read`, `open` (כולל `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **`fork` copy-on-write** — טבלאות עמודים של 4 KiB מעל מאגר עמודים של 16 MiB עם ספירת הפניות; כתיבה לעמודים משותפים מעוררת מלכודת ומעתיקה; טבלאות עמודים ועמודים משוחזרים ביציאה (`churn 30`).
- **טוען ELF64 סטטי** — `exec` טוען תמונות `ET_EXEC` מה-VFS המארח עם `argc`, `argv` ו-`envp`; `user/init.S` מורכב ל-`init.elf` סטטי אמיתי בזמן הבנייה.
- **VFS בזיכרון ו-FD משתמש** — ה-VFS של מעטפת Blood מודע לתיקיות (אבות מאומתים ביצירה/כתיבה), אוכף מכסת בתים ניתנת להגדרה (`vfs quota <bytes>`) ומדווח בתים בשימוש/קיבולת ב-`vfs list`; הוא מפרסם קבצים לטבלה מארחת (12 קבצים × 8 KiB) שבה פועלים `open`/`read`/`write`/`readdir`/`unlink` של המשתמש, ו-`vfs read`/`vfs list` של המעטפת רואים קבצים שנוצרו על ידי המשתמש.
- **אתחול SMP** — ניתוח ACPI MADT, הפעלת x2APIC, הפעלת AP דרך INIT-SIPI-SIPI עם `boot/ap_trampoline.S`, מצב לכל CPU ו-IPI של TLB shootdown (וקטור `0x81`); spinlocks מגנים על מאגר העמודים, מאגר טבלאות העמודים וטבלת ה-VFS המארחת. ה-AP מריצים טיימרי LAPIC משלהם ושומרים מוני tick עצמאיים לכל CPU, אבל תור הריצה של המתזמן נשאר על ה-BSP.
- **אתחול מאומת ב-CI** — זרימת העבודה `Kernel` בונה את הליבה וה-ISO, מאתחלת ב-QEMU עם `-smp 2` ובודקת את הסשן המתוסרט (הדגמות ring 3, fork/exec/ELF, COW, משטח FD, סבב VFS, churn, SMP מקוון/IPI, נתיב panic).

### מצב במבט אחד

| | |
|---|---|
| גרסה | `0.1.0` (ניסיונית; עדיין אין גרסה מתויגת) |
| CLI מרחב משתמש | Blood טהור 0.0.29, אפס תלויות, 48 בדיקות VM |
| תמונת ליבה | `kernel.elf` x86-64 ניתן לאתחול / ISO של GRUB; ליבת Blood + גבול אתחול מינימלי |
| CI ליבה | Check, lint, בנייה, ISO, אתחול QEMU מתוסרט (`-smp 2`) |
| רישיון | MIT (קוד מקורי בלבד — ראו [רישיון](#רישיון)) |

## התחלה מהירה

### דרישות מקדימות

- **Blood 0.0.29** (מוצמד ב-`package.blood` וב-`kernel/package.blood`)
- **Clang/LLD** (Clang 16+) לקישור נייטיבי ולהרכבת הליבה
- **לתמונת הליבה:** QEMU (`qemu-system-x86_64`) ול-ISO, `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

התקנת Blood 0.0.29:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### בנייה והרצה של CLI מרחב המשתמש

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

`bloodos info` מדווח על שלב הבנייה ומצהיר במפורש שה-CLI במרחב המשתמש אינו ליבה:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### בנייה ואתחול הליבה

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

פלט טורי פתיחה צפוי:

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

`scripts/run-qemu.sh` מריץ סשן מתוסרט ונכשל אם לא מופיעים כל הסמנים הצפויים (בדיקות ring 3 hello/תקלה/יכולות, fork, exec, טוען ELF, `syscall`/`sysret`, waitpid, פעולות FD, fork COW, VFS דו-כיווני, churn, SMP מקוון/IPI, panic ליבה).

## מעטפת הליבה

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="מעטפת ליבת bloodOS ב-QEMU: פלט help והנחיית bloodOS> ב-COM1" width="100%">
</p>

<p align="center">
  <sub>קונסולה טורית של QEMU — פלט <code>help</code> והנחיית <code>bloodOS&gt;</code> ב-COM1.</sub>
</p>

מעטפת הליבה קוראת שורות מ-COM1. הריצו `help` לרשימת הפקודות המלאה.

| פקודה | תיאור |
|---|---|
| `help` | מדפיסה את רשימת פקודות המעטפת. |
| `status` | מצב אתחול הליבה, טיימר, מתזמן, CPU, מצב משתמש וסיכום VFS. |
| `ticks` | מדפיסה את מונה ה-ticks של טיימר PIT. |
| `ps` | מדפיסה את טבלת החוטים: אינדקס, PID, סוג, מצב, ticks, מונה עבודה, קוד יציאה, יכולות, שם. |
| `spawn` / `kill N` | מפעילה חוט עבודה של הליבה / הורגת חוט באינדקס `N`. |
| `cpus` | מצב מקוון לכל CPU, ticks טיימר BSP, לולאות סרק של AP ומוני IPI של TLB shootdown. |
| `ls` | מציגה את ה-VFS בזיכרון. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | יצירת תיקיות, כתיבה/קריאה של קבצים, הצגת ה-VFS בזיכרון והגבלת בתים מאוחסנים. |
| `run N` | מפעילה את תוכנית המשתמש `N` במרחב הכתובות שלה (ראו למטה). |
| `churn N` | יוצרת וקוצרת `N` תהליכים כדי לבדוק שחזור טבלאות עמודים. |
| `echo X` | מדפיסה `X`. |
| `panic` | מפעילה `#UD` ואת נתיב ה-panic של הליבה (בשימוש בדיקת האתחול). |
| `halt` | עוצרת את הליבה דרך התקן debug-exit של QEMU. |

### תוכניות הדגמה `run N`

| N | הדגמה | מה נבדק |
|---|---|---|
| 0 | `hello` | כניסה ל-ring 3, קריאת `write`, `exit`. |
| 1 | `fault` | אופקוד לא חוקי ב-ring 3 → `USERFAULT`, התהליך נהרג, המעטפת שורדת. |
| 2 | `spin` | שני תהליכי ring 3 preemptible צוברים ticks של טיימר. |
| 3 | `file` | `open`/`read` על קבצים מובנים וקבצים שפורסמו ב-VFS. |
| 4 | `nocap` | מסכת היכולות דוחה `open`. |
| 5 | `peek` | קריאת משתמש בזיכרון ליבה למפקח בלבד נכשלת (`CR2=0x100000`). |
| 6 | `read0` | קריאת קונסולה לא חוסמת מחזירה 0 בתים. |
| 7 | `fork` | fork עם ענפי אב/בן נפרדים. |
| 8 | `exec` | `exec` מחליף את תמונת התהליך ב-blob מובנה. |
| 9 | `syscall`/`sysret` | נתיב הוראת `syscall` עם מצב GS לכל CPU. |
| 10 | `waitfork` | האב נחסם ב-`wait` וקוצר את קוד היציאה של הבן. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` על ה-VFS המארח. |
| 12 | `loader` | `init.elf` ELF64 סטטי נטען עם `argv`/`envp`. |
| 13 | `cow` | `fork` copy-on-write: הבן רואה `C`, האב עדיין רואה `A`. |

## מדריך CLI

`bloodos <פקודה> [args...]` רץ כתהליך רגיל על המארח.

| פקודה | תיאור |
|---|---|
| `bloodos version` | מדפיסה `bloodOS <version> (<stage>)`. |
| `bloodos info` | סיכום תהליך: גרסה, שלב, כלי פיתוח, cwd, ספירת argv/env, זמן Unix, `kernel none`. |
| `bloodos env [name]` | מציגה את הסביבה כשורות `NAME=value`, או מדפיסה משתנה אחד (נכשלת עם `not set: <name>`). |
| `bloodos path join <base> <child> ...` | מחברת מקטעי נתיב ללא מפרידים כפולים. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | פירוק נתיב. |
| `bloodos path normalize <value>` | מקפלת `.`, `..` ומפרידים חוזרים; עוצרת בשורש. |
| `bloodos stat <path>` | מדפיסה `size <n> bytes (<human>)` או `missing: <path>`. |
| `bloodos ls [path]` | מציגה תיקייה, מסמנת תיקיות ב-`/`. |
| `bloodos cat <path>` | מדפיסה קובץ. |
| `bloodos wc <path>` | מדפיסה `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | עובדות מארח: OS, cwd, home, shell, tmpdir, ספירת env, רשומות PATH, זמן Unix, `kernel none`. |
| `bloodos vfs demo` | הדגמת VFS בזיכרון: כתיבה, קריאה, הצגה, הסרה. |
| `bloodos proc demo` | הדגמת טבלת תהליכים: יצירה, מצב, יציאה, קצירה. |
| `bloodos alloc-sim` | הדגמת מקצה first-fit: פיצול, שחרור, שימוש חוזר, מיזוג. |
| `bloodos sched-sim [quantum] [work...]` | הדמיית מתזמן round-robin (quantum ברירת מחדל 2, עומסים `7 4 5`). |
| `bloodos syscall-sim` | הדמיית שיגור קריאות מערכת עם מספרי Linux x86-64 וצורות errno. |
| `bloodos ring-sim` | הדגמת חוצץ טבעתי בקיבולת קבועה: מילוי, דריסה, הצצה, ניקוז. |
| `bloodos shell [script]` | מריצה שורות סקריפט עם צינורות `\|`; קוראת stdin אם לא ניתן סקריפט. |
| `bloodos grep <needle>` | מסננת שורות קלט מצינור המכילות `<needle>`. |
| `bloodos count` | סופרת שורות קלט מצינור. |
| `bloodos help` | מדפיסה שימוש, אפשרויות ודוגמאות. |

**אפשרויות גלובליות**

| אפשרות | משמעות |
|---|---|
| `-h`, `--help` | הצגת עזרה. |
| `-V`, `--version` | הצגת גרסה. |
| `-o`, `--output <file>` | כתיבת פלט הפקודה לקובץ במקום stdout. |
| `-c`, `--command <script>` | הרצת שורות סקריפט מעטפת עם צינורות, למשל `bloodos -c 'env \| grep PATH \| count'`. |

> **הערה:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` ו-`proc demo` הם אבות-טיפוס/הדמיות במרחב המשתמש מעל זיכרון רגיל. המתזמן, המקצה וה-VFS האמיתיים הם אלה שבתוך תמונת הליבה הניתנת לאתחול.

## מבנה המאגר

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

## בדיקות ו-CI

**מרחב המשתמש**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

זרימת העבודה של Linux (`.github/workflows/linux.yml`) מריצה את כל האמור לעיל, בונה את הבינארי הנייטיבי `bloodos` ומריצה את חבילת האינטגרציה על `ubuntu-latest`.

**ליבה**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

זרימת העבודה של הליבה (`.github/workflows/kernel.yml`) בודקת ומריצה lint על חבילת הליבה, בונה `kernel.elf` ו-`bloodos.iso`, ואז מאתחלת את ה-ISO ב-QEMU עם `-smp 2`. סקריפט האתחול בודק פלט ring 3, דחיית יכולות, התאוששות מתקלות משתמש, fork/exec, `syscall`/`sysret`, `wait`, משטח FD, טעינת ELF64 עם `argv`/`envp`, בידוד COW, נראות VFS דו-כיוונית, שחזור טבלאות עמודים (`churn 30`), שני ה-CPU מקוונים עם AP TLB-shootdown IPI ונתיב ה-panic האחרון `#UD`.

## מפת דרכים

| שלב | מטרה | מצב |
|---|---|---|
| 0 | כלי מרחב משתמש ושכבת ספריות | גרסת בסיס `0.1.0`; CLI Blood טהור ומודולי ליבה |
| 1 | ליבת מרחב המשתמש ואבות-טיפוס קרובים לליבה | VFS, טבלת תהליכים, עובדות מארח, צינורות מעטפת, הדמיות מקצה/טבעת/מתזמן/קריאות מערכת |
| אתחול ליבה | ליבת x86-64 ניתנת לאתחול עם תהליכים, זיכרון ויסודות SMP | **ב-`main` (לא שוחרר):** ring 3, קריאות מערכת, COW fork, ELF64 סטטי, VFS מארח, שחזור עמודים, הפעלת AP ו-TLB shootdown IPI |
| תאימות ABI של Linux | הרצת בינאריים סטטיים של Linux ללא שינוי | לא התחיל; נותרו פערים במשטח קריאות המערכת ובטוען |

שלבים מלאים, קריטריוני יציאה וחסמים נמצאים ב-[docs/ROADMAP.md](../../docs/ROADMAP.md). סדרי העדיפויות הנוכחיים הם תורי ריצה לכל CPU שמזינים טיימרי LAPIC, VFS/אחסון עשירים יותר, תמיכה ב-ELF דינמי ומכסות/חשבונאות חזקות יותר.

## מגבלות

**פערי כלי פיתוח (Blood 0.0.29)**

- אין יעד freestanding/bare-metal; Blood מכוון לפלטפורמות מארח ומקשר זמן ריצה.
- אין אסמבלי מוטבע או אינטרינסיקים מיוחדים לטבלאות מתארים, מלכודות, טבלאות עמודים או כניסת `syscall`.
- אין מודל זיכרון גולמי תנודתי/לא בטוח ל-MMIO, טבלאות עמודים או מבני מתארים.
- אין מצב זמן ריצה ללא הקצאות; לכן מבני נתוני הליבה משתמשים במאגרים בגודל קבוע.
- אין ABI גולמי לקריאות מערכת או שליטה מותאמת בכניסה/פריסת מקשר.

פערים אלה הם הסיבה שהליבה משתמשת בגבול חומרה מינימלי באסמבלי/C (`boot/`) עם רשימת סמלי FFI מפורשת ב-`kernel/package.blood`; Blood נשאר שכבת מדיניות הליבה.

**מגבלות הליבה כיום**

- **SMP:** ה-AP מקוונים, מקבלים ticks טיימר LAPIC משלהם ומשרתים IPI של TLB shootdown, אבל תור הריצה והמתזמן עדיין רק על ה-BSP; אין עבודת משתמש על AP ותורי ריצה לכל CPU עדיין לא מומשו.
- **ELF:** רק `ET_EXEC` סטטי x86-64 — ללא `PT_INTERP`, קישור דינמי, רילוקציות או ASLR; `argv`/`envp` מוגבלים ל-4 רשומות × 32 בתים.
- **אחסון ו-VFS:** זיכרון נדיף בלבד — אין מנהל התקן בלוקים או מערכת קבצים מתמשכת. ה-VFS של המעטפת מחזיק 8 רשומות עם נתיבים מודעי תיקיות, מכסת בתים וחשבונאות בתים; טבלת קבצי המשתמש המארחת שטוחה (ללא תיקיות) וקבועה ב-12 × 8 KiB.
- **זיכרון ומכסות:** מאגרים קבועים (משבצות, אזורים, FDs, עמודי טבלאות) עם מסכות יכולות בסיסיות ומכסת בתים של VFS המעטפת; אין חשבונאות בתים לכל תהליך, עימוד לפי דרישה או אותות.
- **תקלות:** תקלות משתמש הורגות את התהליך; תקלות ליבה גורמות ל-panic ולעצירה.
- **ערימת הליבה:** ערימת Blood אינה שמישה בליבה; מבני הליבה משתמשים במאגרים סטטיים.
- **ABI של Linux:** לא מיושם. הליבה משתמשת במספרי קריאות מערכת משלה 1–12; `syscallsim` רק מדמה טבלת שיגור במספור Linux.

יומן הפערים המלא נמצא ב-[GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) ו-[docs/BUGS.md](../../docs/BUGS.md).

## תרומה

Issues ו-pull requests יתקבלו בברכה. לפני פתיחת PR:

1. הריצו את שערי מרחב המשתמש (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. לשינויי ליבה, הריצו check/lint ליבה ואת בדיקת האתחול ב-QEMU, או אשרו שזרימת העבודה `Kernel` עוברת.
3. שמרו על טענות צמודות לקוד ולבדיקות; אם Blood 0.0.29 לא יכול לבטא משהו, תעדו זאת ב-[GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) במקום לעקוף בקוד מועתק או שאול.
4. אל תוסיפו קוד שהועתק מליבת Linux או מפרויקטים אחרים; Linux נחקר רק כהפניה לקריאה בלבד לצורת הממשקים.

## רישיון

MIT לקוד המקורי במאגר זה — ראו [LICENSE](../../LICENSE). ליבת Linux נחקרת כהפניה לקריאה בלבד לאיך נוצרת שכבת קריאות מערכת; שום קוד מקור של ליבה אינו מועתק, מומר או מופץ כאן מחדש, והרישיון של ליבת Linux אינו חל על קוד זה.
