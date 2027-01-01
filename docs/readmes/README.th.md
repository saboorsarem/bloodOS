<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — โครงการระบบปฏิบัติการ x86-64 แบบหลายระยะที่เขียนด้วย Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="สัญญาอนุญาต: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  **โครงการระบบปฏิบัติการแบบหลายระยะที่เขียนด้วย Blood**<br>
  CLI และเลเยอร์ไลบรารีในพื้นที่ผู้ใช้ที่เขียนด้วย Blood ล้วน พร้อมอิมเมจเคอร์เนล x86-64 ที่บูตได้ซึ่งมีโปรเซส ring 3, fork แบบ copy-on-write, ตัวโหลด ELF64 แบบสแตติก, VFS ในหน่วยความจำ และการเริ่มต้น SMP
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="ปก bloodOS — เคอร์เนล x86-64 ที่บูตได้, ring 3, COW fork, ELF64 แบบสแตติก, การเริ่มต้น SMP" width="100%">
</p>

## ภาษา

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <strong>ไทย</strong> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="ติดตามฉันบน X"></a>
</p>

> **สถานะโครงการ: ทดลอง (`0.1.0` ยังไม่มีรีลีสที่ติดแท็ก).** `main` มีงาน bring-up เคอร์เนลที่กำลังดำเนินอยู่และแกนพื้นที่ผู้ใช้ระยะที่ 1 เคอร์เนลบูตใน QEMU และผ่านการทดสอบการบูตแบบสคริปต์ใน CI แต่ **ยังไม่ใช่ระบบปฏิบัติการที่ใช้งานได้จริง**: ตัวจัดตารางรันคิวเดียวบน BSP, ที่เก็บข้อมูลเป็นแบบชั่วคราว, ตัวโหลด ELF รองรับเฉพาะอิมเมจ `ET_EXEC` แบบสแตติก และข้อผิดพลาดของเคอร์เนลทำให้เกิด panic ดู[ข้อจำกัด](#ข้อจำกัด) และ [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md)

## สารบัญ

- [ภาพรวม](#ภาพรวม)
- [ความสามารถปัจจุบัน](#ความสามารถปัจจุบัน)
- [เริ่มต้นอย่างรวดเร็ว](#เริ่มต้นอย่างรวดเร็ว)
- [เชลล์เคอร์เนล](#เชลล์เคอร์เนล)
- [เอกสารอ้างอิง CLI](#เอกสารอ้างอิง-cli)
- [โครงสร้างรีโป](#โครงสร้างรีโป)
- [การทดสอบและ CI](#การทดสอบและ-ci)
- [แผนงาน](#แผนงาน)
- [ข้อจำกัด](#ข้อจำกัด)
- [การมีส่วนร่วม](#การมีส่วนร่วม)
- [สัญญาอนุญาต](#สัญญาอนุญาต)

## ภาพรวม

bloodOS คือความพยายามสร้างระบบปฏิบัติการด้วย [Blood](https://github.com/anomalyco/blood) 0.0.30 โดยระบุอย่างชัดเจนว่า toolchain ทำอะไรได้และไม่ได้ ที่เก็บข้อมูลจัดเป็นระยะ แต่ละระยะมีเกณฑ์สิ้นสุดที่ตรวจสอบได้:

1. **พื้นฐานพื้นที่ผู้ใช้ (`src/`)** — CLI `bloodos` ที่ใช้งานได้, โมดูลไลบรารี และการทดสอบ VM 48 รายการ โค้ดนี้เป็น Blood ล้วน ไม่มีการพึ่งพาภายนอกและไม่ใช้ FFI
2. **แกนพื้นที่ผู้ใช้และต้นแบบ (`src/`)** — VFS ในหน่วยความจำ, ตารางโปรเซส, ชั้นข้อเท็จจริงของโฮสต์, เอนจินเชลล์/ไปป์ไลน์ และต้นแบบโครงสร้างข้อมูลรูปเคอร์เนลที่ทดสอบได้ (ตัวจัดสรรแบบ first-fit, บัฟเฟอร์วงแหวน, ตัวจัดตารางแบบ round-robin, ตารางส่งต่อการเรียกใช้ระบบ)
3. **Bring-up เคอร์เนลที่บูตได้ (`boot/`, `kernel/`, `user/`)** — อิมเมจเคอร์เนล x86-64 จริงที่บูตภายใต้ QEMU ผ่าน ISO multiboot ของ GRUB นโยบายเคอร์เนล — เชลล์อนุกรม, การส่งต่อคำสั่ง, VFS ในหน่วยความจำ และการตัดสินใจเรื่องเธรด — เขียนด้วย Blood ขอบเขตฮาร์ดแวร์ (boot stub, ตารางดีสคริปเตอร์, stub ข้อยกเว้น/ตัวจับเวลา, การสลับบริบท และ runtime shim) ถูกจำกัดไว้เพียงเล็กน้อยในแอสเซมบลี/C เพราะ Blood 0.0.30 ไม่มีเป้าหมาย freestanding, แอสเซมบลีแบบอินไลน์ หรือการเข้าถึงหน่วยความจำดิบแบบชั่วคราว

โครงการแยกสองสิ่งออกจากกัน: **CLI `bloodos` ในพื้นที่ผู้ใช้** เป็นโปรเซสปกติของโฮสต์และรายงาน `kernel none`; **อิมเมจเคอร์เนล** เป็นสิ่งสร้างแยกต่างหากที่สร้างจาก `kernel/` และ `boot/`

## ความสามารถปัจจุบัน

### พื้นที่ผู้ใช้ (CLI `bloodos`)

- **Blood ล้วน ไม่มีการพึ่งพา** — `blood pkg lock` รายงานการพึ่งพาที่ตรวจสอบแล้วเป็นศูนย์; ไม่มี C, Rust, TypeScript, Node หรือ FFI ใน `src/`
- **โมดูลไลบรารี 14 ตัว** ครอบคลุมเส้นทาง, การแยกวิเคราะห์อาร์กิวเมนต์, การเข้าถึงสภาพแวดล้อม, การดำเนินการกับไฟล์, ข้อมูลโปรเซส, เมทาดาทาเวอร์ชัน, VFS ในหน่วยความจำ, ตารางโปรเซส, ข้อเท็จจริงของโฮสต์, ไปป์ไลน์เชลล์, ตัวจัดสรร, บัฟเฟอร์วงแหวน, ตัวจัดตาราง และการจำลองการส่งต่อการเรียกใช้ระบบ
- **การทดสอบ VM 48 รายการ** บนชั้นหน่วยความจำที่กำหนดผลได้ของ Blood พร้อมชุดทดสอบการรวมเชลล์
- **ไปป์ไลน์แบบสคริปต์** ผ่าน `bloodos -c 'env | grep PATH | count'` หรือ `bloodos shell`

### เคอร์เนล x86-64 ที่บูตได้

- **การบูตและเชลล์** — ISO multiboot ของ GRUB → ทางกระโดดโหมดยาว 32→64 บิต → จุดเข้าเคอร์เนล Blood; เชลล์อนุกรม COM1 พร้อมการส่งต่อคำสั่งในเคอร์เนล
- **ตัวจับเวลาและตัวจัดตารางแบบ preemptive** — PIT 100 Hz บนเวกเตอร์ IDT 32; การจัดตารางแบบ round-robin ทุก 5 tick ระหว่างเธรดเคอร์เนลและโปรเซส ring 3
- **ข้อยกเว้นและการแยกข้อผิดพลาด** — เวกเตอร์ IDT 0–31 พิมพ์เวกเตอร์, ชื่อ, รหัสข้อผิดพลาด และ RIP (พร้อม CR2 สำหรับ `#PF`) ก่อนหยุด; ข้อผิดพลาดในโหมดผู้ใช้จะฆ่าโปรเซสที่กระทำผิด (`status 139`) และคืนการควบคุมให้เชลล์
- **โปรเซส ring 3** — ตารางหน้าต่อโปรเซสพร้อมการแมปเคอร์เนลเฉพาะผู้ดูแล, พื้นที่ผู้ใช้เฉพาะที่ `0x40000000`, การสลับสแตกผ่าน TSS, สล็อตผู้ใช้ที่ถูกแย่งชิงได้ และหน้ากากความสามารถต่อโปรเซส (`console`, `vfs`, `ticks`) พร้อมโควตาคงที่
- **การเรียกใช้ระบบ** — ทั้ง `int 0x80` และ `syscall`/`sysret` (พร้อม `swapgs` และสถานะ GS ต่อ CPU): `write`, `exit`, `ticks`, `read`, `open` (รวม `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`
- **`fork` แบบ copy-on-write** — ตารางหน้า 4 KiB บนพูลหน้า 16 MiB ที่นับการอ้างอิง; การเขียนไปยังหน้าที่ใช้ร่วมกันจะเกิด trap และคัดลอก; ตารางหน้าและหน้าถูกเรียกคืนเมื่อออก (`churn 30`)
- **ตัวโหลด ELF64 แบบสแตติก** — `exec` โหลดอิมเมจ `ET_EXEC` จาก VFS ที่โฮสต์พร้อม `argc`, `argv` และ `envp`; `user/init.S` ถูกแอสเซมเบิลเป็น `init.elf` สแตติกจริงตอนสร้าง
- **VFS ในหน่วยความจำและ FD ผู้ใช้** — VFS ของเชลล์ Blood รับรู้ไดเรกทอรี (ตรวจสอบไดเรกทอรีแม่เมื่อสร้าง/เขียน), บังคับโควตาไบต์ที่กำหนดได้ (`vfs quota <bytes>`) และรายงานไบต์ที่ใช้/ความจุใน `vfs list`; เผยแพร่ไฟล์ไปยังตารางที่โฮสต์ (12 ไฟล์ × 8 KiB) ที่ `open`/`read`/`write`/`readdir`/`unlink` ของผู้ใช้ทำงาน และ `vfs read`/`vfs list` ของเชลล์มองเห็นไฟล์ที่ผู้ใช้สร้าง
- **Bring-up SMP** — แยกวิเคราะห์ ACPI MADT, เปิดใช้ x2APIC, เริ่ม AP ผ่าน INIT-SIPI-SIPI ด้วย `boot/ap_trampoline.S`, สถานะต่อ CPU และ IPI สำหรับ TLB shootdown (เวกเตอร์ `0x81`); spinlock ปกป้องพูลหน้า, พูลตารางหน้า และตาราง VFS ที่โฮสต์ AP รันตัวจับเวลา LAPIC ของตนเองและเก็บตัวนับ tick ต่อ CPU แยกกัน แต่คิวของตัวจัดตารางยังอยู่บน BSP
- **การบูตที่ตรวจสอบใน CI** — workflow `Kernel` สร้างเคอร์เนลและ ISO, บูตใน QEMU ด้วย `-smp 2` และตรวจสอบเซสชันแบบสคริปต์ (เดโม ring 3, fork/exec/ELF, COW, พื้นผิว FD, VFS ไปกลับ, churn, SMP ออนไลน์/IPI, เส้นทาง panic)

### สถานะโดยสรุป

| | |
|---|---|
| เวอร์ชัน | `0.1.0` (ทดลอง; ยังไม่มีรีลีสที่ติดแท็ก) |
| CLI พื้นที่ผู้ใช้ | Blood ล้วน 0.0.30, ไม่มีการพึ่งพา, การทดสอบ VM 48 รายการ |
| อิมเมจเคอร์เนล | `kernel.elf` x86-64 ที่บูตได้ / ISO ของ GRUB; เคอร์เนล Blood + ขอบเขตการบูตขั้นต่ำ |
| CI เคอร์เนล | Check, lint, สร้าง, ISO, บูต QEMU แบบสคริปต์ (`-smp 2`) |
| สัญญาอนุญาต | MIT (เฉพาะโค้ดต้นฉบับ — ดู[สัญญาอนุญาต](#สัญญาอนุญาต)) |

## เริ่มต้นอย่างรวดเร็ว

### ข้อกำหนดเบื้องต้น

- **Blood 0.0.30** (ปักหมุดใน `package.blood` และ `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) สำหรับการลิงก์เนทีฟและการแอสเซมเบิลเคอร์เนล
- **สำหรับอิมเมจเคอร์เนล:** QEMU (`qemu-system-x86_64`) และสำหรับ ISO ต้องมี `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

ติดตั้ง Blood 0.0.30:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### สร้างและรัน CLI พื้นที่ผู้ใช้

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

`bloodos info` รายงานระยะการสร้างและระบุชัดเจนว่า CLI พื้นที่ผู้ใช้ไม่ใช่เคอร์เนล:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### สร้างและบูตเคอร์เนล

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

เอาต์พุตอนุกรมเริ่มต้นที่คาดหวัง:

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

`scripts/run-qemu.sh` รันเซสชันแบบสคริปต์และล้มเหลวหากเครื่องหมายที่คาดหวังไม่ปรากฏครบ (การตรวจ ring 3 hello/ข้อผิดพลาด/ความสามารถ, fork, exec, ตัวโหลด ELF, `syscall`/`sysret`, waitpid, การดำเนินการ FD, fork COW, VFS สองทิศทาง, churn, SMP ออนไลน์/IPI, panic ของเคอร์เนล)

## เชลล์เคอร์เนล

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="เชลล์เคอร์เนล bloodOS ใน QEMU: เอาต์พุต help และพรอมต์ bloodOS> บน COM1" width="100%">
</p>

<p align="center">
  <sub>คอนโซลอนุกรม QEMU — เอาต์พุต <code>help</code> และพรอมต์ <code>bloodOS&gt;</code> บน COM1</sub>
</p>

เชลล์เคอร์เนลอ่านบรรทัดจาก COM1 รัน `help` เพื่อดูรายการคำสั่งทั้งหมด

| คำสั่ง | คำอธิบาย |
|---|---|
| `help` | พิมพ์รายการคำสั่งของเชลล์ |
| `status` | สถานะการบูตเคอร์เนล, ตัวจับเวลา, ตัวจัดตาราง, CPU, โหมดผู้ใช้ และสรุป VFS |
| `ticks` | พิมพ์ตัวนับ tick ของตัวจับเวลา PIT |
| `ps` | พิมพ์ตารางเธรด: ดัชนี, PID, ชนิด, สถานะ, tick, ตัวนับงาน, รหัสออก, ความสามารถ, ชื่อ |
| `spawn` / `kill N` | เริ่มเธรดงานของเคอร์เนล / ฆ่าเธรดดัชนี `N` |
| `cpus` | สถานะออนไลน์ต่อ CPU, tick ตัวจับเวลาของ BSP, ลูปว่างของ AP และตัวนับ IPI TLB shootdown |
| `ls` | แสดงรายการ VFS ในหน่วยความจำ |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | สร้างไดเรกทอรี, เขียน/อ่านไฟล์, แสดงรายการ VFS ในหน่วยความจำ และจำกัดไบต์ที่เก็บ |
| `run N` | เริ่มโปรแกรมผู้ใช้ `N` ในพื้นที่ที่อยู่ของตนเอง (ดูด้านล่าง) |
| `churn N` | สร้างและเก็บ `N` โปรเซสเพื่อทดสอบการคืนตารางหน้า |
| `echo X` | พิมพ์ `X` |
| `panic` | กระตุ้น `#UD` และเส้นทาง panic ของเคอร์เนล (ใช้โดยการทดสอบการบูต) |
| `halt` | หยุดเคอร์เนลผ่านอุปกรณ์ debug-exit ของ QEMU |

### โปรแกรมเดโม `run N`

| N | เดโม | สิ่งที่ทดสอบ |
|---|---|---|
| 0 | `hello` | เข้า ring 3, การเรียก `write`, `exit` |
| 1 | `fault` | opcode ไม่ถูกต้องใน ring 3 → `USERFAULT`, โปรเซสถูกฆ่า, เชลล์อยู่รอด |
| 2 | `spin` | โปรเซส ring 3 ที่ถูกแย่งชิงได้สองตัวสะสม tick ของตัวจับเวลา |
| 3 | `file` | `open`/`read` บนไฟล์ที่สร้างไว้และที่เผยแพร่ใน VFS |
| 4 | `nocap` | หน้ากากความสามารถปฏิเสธ `open` |
| 5 | `peek` | การอ่านหน่วยความจำเคอร์เนลเฉพาะผู้ดูแลจากผู้ใช้ล้มเหลว (`CR2=0x100000`) |
| 6 | `read0` | การอ่านคอนโซลแบบไม่บล็อกคืน 0 ไบต์ |
| 7 | `fork` | fork ที่แยกสาขาพ่อ/ลูก |
| 8 | `exec` | `exec` แทนอิมเมจโปรเซสด้วย blob ที่สร้างไว้ |
| 9 | `syscall`/`sysret` | เส้นทางคำสั่ง `syscall` พร้อมสถานะ GS ต่อ CPU |
| 10 | `waitfork` | พ่อบล็อกใน `wait` และเก็บสถานะออกของลูก |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` บน VFS ที่โฮสต์ |
| 12 | `loader` | `init.elf` ELF64 สแตติกที่โหลดด้วย `argv`/`envp` |
| 13 | `cow` | `fork` copy-on-write: ลูกเห็น `C`, พ่อยังเห็น `A` |

## เอกสารอ้างอิง CLI

`bloodos <คำสั่ง> [args...]` ทำงานเป็นโปรเซสปกติบนโฮสต์

| คำสั่ง | คำอธิบาย |
|---|---|
| `bloodos version` | พิมพ์ `bloodOS <version> (<stage>)` |
| `bloodos info` | สรุปโปรเซส: เวอร์ชัน, ระยะ, toolchain, cwd, จำนวน argv/env, เวลา Unix, `kernel none` |
| `bloodos env [name]` | แสดงสภาพแวดล้อมเป็นบรรทัด `NAME=value` หรือพิมพ์ตัวแปรเดียว (ล้มเหลวด้วย `not set: <name>`) |
| `bloodos path join <base> <child> ...` | ต่อส่วนของเส้นทางโดยไม่ให้ตัวคั่นซ้ำ |
| `bloodos path dirname \| basename \| ext \| stem <value>` | แยกส่วนเส้นทาง |
| `bloodos path normalize <value>` | ยุบ `.`, `..` และตัวคั่นซ้ำ; หยุดที่ราก |
| `bloodos stat <path>` | พิมพ์ `size <n> bytes (<human>)` หรือ `missing: <path>` |
| `bloodos ls [path]` | แสดงรายการไดเรกทอรี โดยทำเครื่องหมายไดเรกทอรีด้วย `/` |
| `bloodos cat <path>` | พิมพ์ไฟล์ |
| `bloodos wc <path>` | พิมพ์ `<lines> <words> <bytes> <name>` |
| `bloodos sysinfo` | ข้อเท็จจริงของโฮสต์: OS, cwd, home, shell, tmpdir, จำนวน env, รายการ PATH, เวลา Unix, `kernel none` |
| `bloodos vfs demo` | เดโม VFS ในหน่วยความจำ: เขียน, อ่าน, แสดงรายการ, ลบ |
| `bloodos proc demo` | เดโมตารางโปรเซส: สร้าง, สถานะ, ออก, เก็บ |
| `bloodos alloc-sim` | เดโมตัวจัดสรร first-fit: แยก, คืน, ใช้ซ้ำ, รวม |
| `bloodos sched-sim [quantum] [work...]` | จำลองตัวจัดตาราง round-robin (quantum เริ่มต้น 2, ภาระ `7 4 5`) |
| `bloodos syscall-sim` | จำลองการส่งต่อการเรียกใช้ระบบด้วยหมายเลข Linux x86-64 และรูปแบบ errno |
| `bloodos ring-sim` | เดโมบัฟเฟอร์วงแหวนความจุคงที่: เติม, เขียนทับ, แอบดู, ระบาย |
| `bloodos shell [script]` | รันบรรทัดสคริปต์ด้วยไปป์ไลน์ `\|`; อ่าน stdin เมื่อไม่มีสคริปต์ |
| `bloodos grep <needle>` | กรองบรรทัดอินพุตจากไปป์ที่มี `<needle>` |
| `bloodos count` | นับบรรทัดอินพุตจากไปป์ |
| `bloodos help` | พิมพ์วิธีใช้, ตัวเลือก และตัวอย่าง |

**ตัวเลือกทั่วโลก**

| ตัวเลือก | ความหมาย |
|---|---|
| `-h`, `--help` | แสดงความช่วยเหลือ |
| `-V`, `--version` | แสดงเวอร์ชัน |
| `-o`, `--output <file>` | เขียนเอาต์พุตของคำสั่งลงไฟล์แทน stdout |
| `-c`, `--command <script>` | รันบรรทัดสคริปต์เชลล์ด้วยไปป์ไลน์ เช่น `bloodos -c 'env \| grep PATH \| count'` |

> **หมายเหตุ:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` และ `proc demo` เป็นต้นแบบ/การจำลองในพื้นที่ผู้ใช้บนหน่วยความจำปกติ ตัวจัดตาราง ตัวจัดสรร และ VFS จริงคือสิ่งที่อยู่ในอิมเมจเคอร์เนลที่บูตได้

## โครงสร้างรีโป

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

## การทดสอบและ CI

**พื้นที่ผู้ใช้**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

workflow Linux (`.github/workflows/linux.yml`) รันทั้งหมดข้างต้น, สร้างไบนารีเนทีฟ `bloodos` และรันชุดการรวมบน `ubuntu-latest`

**เคอร์เนล**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

workflow เคอร์เนล (`.github/workflows/kernel.yml`) ตรวจสอบและ lint แพ็กเกจเคอร์เนล, สร้าง `kernel.elf` และ `bloodos.iso` แล้วบูต ISO ใน QEMU ด้วย `-smp 2` สคริปต์บูตตรวจสอบเอาต์พุต ring 3, การปฏิเสธความสามารถ, การกู้คืนจากข้อผิดพลาดผู้ใช้, fork/exec, `syscall`/`sysret`, `wait`, พื้นผิว FD, การโหลด ELF64 พร้อม `argv`/`envp`, การแยก COW, การมองเห็น VFS สองทิศทาง, การคืนตารางหน้า (`churn 30`), CPU ทั้งสองออนไลน์พร้อม AP TLB-shootdown IPI และเส้นทาง panic `#UD` สุดท้าย

## แผนงาน

| ระยะ | เป้าหมาย | สถานะ |
|---|---|---|
| 0 | ยูทิลิตีพื้นที่ผู้ใช้และชั้นไลบรารี | เวอร์ชันพื้นฐาน `0.1.0`; CLI Blood ล้วนและโมดูลแกน |
| 1 | แกนพื้นที่ผู้ใช้และต้นแบบใกล้เคียงเคอร์เนล | VFS, ตารางโปรเซส, ข้อเท็จจริงของโฮสต์, ไปป์ไลน์เชลล์, การจำลองตัวจัดสรร/วงแหวน/ตัวจัดตาราง/การเรียกใช้ระบบ |
| Bring-up เคอร์เนล | เคอร์เนล x86-64 ที่บูตได้พร้อมโปรเซส, หน่วยความจำ และพื้นฐาน SMP | **บน `main` (ยังไม่เผยแพร่):** ring 3, การเรียกใช้ระบบ, fork COW, ELF64 สแตติก, VFS ที่โฮสต์, การคืนหน้า, การเริ่ม AP และ TLB shootdown IPI |
| ความเข้ากันได้กับ ABI ของ Linux | รันไบนารี Linux สแตติกที่ไม่แก้ไข | ยังไม่เริ่ม; ยังมีช่องว่างในพื้นผิวการเรียกใช้ระบบและตัวโหลด |

ระยะเต็ม เกณฑ์สิ้นสุด และอุปสรรคอยู่ใน [docs/ROADMAP.md](../../docs/ROADMAP.md) ลำดับความสำคัญปัจจุบันคือคิวการทำงานต่อ CPU ที่ป้อนโดยตัวจับเวลา LAPIC, VFS/ที่เก็บข้อมูลที่สมบูรณ์ขึ้น, การรองรับ ELF แบบไดนามิก และโควตา/การบัญชีที่แข็งแรงขึ้น

## ข้อจำกัด

**ช่องว่างของ toolchain (Blood 0.0.30)**

- ไม่มีเป้าหมาย freestanding/bare-metal; Blood มุ่งเป้าแพลตฟอร์มโฮสต์และลิงก์ runtime
- ไม่มีแอสเซมบลีอินไลน์หรืออินทรินซิกพิเศษสำหรับตารางดีสคริปเตอร์, trap, ตารางหน้า หรือจุดเข้า `syscall`
- ไม่มีโมเดลหน่วยความจำดิบแบบชั่วคราว/ไม่ปลอดภัยสำหรับ MMIO, ตารางหน้า หรือโครงสร้างดีสคริปเตอร์
- ไม่มีโหมด runtime แบบไม่จัดสรร; โครงสร้างข้อมูลเคอร์เนลจึงใช้พูลขนาดคงที่
- ไม่มี ABI การเรียกใช้ระบบดิบหรือการควบคุมจุดเข้า/เลย์เอาต์ตัวลิงก์แบบกำหนดเอง

ช่องว่างเหล่านี้คือเหตุผลที่เคอร์เนลใช้ขอบเขตฮาร์ดแวร์ขั้นต่ำในแอสเซมบลี/C (`boot/`) พร้อมรายการสัญลักษณ์ FFI ชัดเจนใน `kernel/package.blood`; Blood ยังคงเป็นชั้นนโยบายของเคอร์เนล

**ขีดจำกัดเคอร์เนลปัจจุบัน**

- **SMP:** AP ออนไลน์ รับ tick ตัวจับเวลา LAPIC ของตนเอง และให้บริการ IPI TLB shootdown แต่คิวการทำงานและตัวจัดตารางยังอยู่บน BSP เท่านั้น; ไม่มีงานผู้ใช้บน AP และยังไม่มีคิวต่อ CPU
- **ELF:** เฉพาะ `ET_EXEC` สแตติก x86-64 — ไม่มี `PT_INTERP`, การลิงก์ไดนามิก, การย้ายตำแหน่ง หรือ ASLR; `argv`/`envp` จำกัดที่ 4 รายการ × 32 ไบต์
- **ที่เก็บข้อมูลและ VFS:** หน่วยความจำชั่วคราวเท่านั้น — ไม่มีไดรเวอร์บล็อกหรือระบบไฟล์ถาวร VFS ของเชลล์เก็บ 8 รายการพร้อมเส้นทางที่รับรู้ไดเรกทอรี โควตาไบต์ และการบัญชีไบต์; ตารางไฟล์ผู้ใช้ที่โฮสต์เป็นแบบแบน (ไม่มีไดเรกทอรี) และคงที่ 12 × 8 KiB
- **หน่วยความจำและโควตา:** พูลคงที่ (สล็อต, ภูมิภาค, FD, หน้าตาราง) พร้อมหน้ากากความสามารถพื้นฐานและโควตาไบต์ VFS ของเชลล์; ไม่มีการบัญชีไบต์ต่อโปรเซส, demand paging หรือสัญญาณ
- **ข้อผิดพลาด:** ข้อผิดพลาดผู้ใช้ฆ่าโปรเซส; ข้อผิดพลาดเคอร์เนลทำให้เกิด panic และหยุด
- **ฮีปเคอร์เนล:** ฮีปของ Blood ใช้ในเคอร์เนลไม่ได้; โครงสร้างเคอร์เนลใช้พูลสแตติก
- **ABI ของ Linux:** ยังไม่implemented เคอร์เนลใช้หมายเลขการเรียกใช้ระบบของตนเอง 1–12; `syscallsim` เพียงจำลองตารางส่งต่อที่ใช้หมายเลข Linux

บันทึกช่องว่างฉบับเต็มอยู่ใน [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) และ [docs/BUGS.md](../../docs/BUGS.md)

## การมีส่วนร่วม

ยินดีต้อนรับ issue และ pull request ก่อนเปิด PR:

1. รันเกตพื้นที่ผู้ใช้ (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`)
2. สำหรับการเปลี่ยนแปลงเคอร์เนล ให้รัน check/lint ของเคอร์เนลและการทดสอบการบูต QEMU หรือยืนยันว่า workflow `Kernel` ผ่าน
3. รักษาข้อกล่าวอ้างให้ผูกกับโค้ดและการทดสอบ; หาก Blood 0.0.30 แสดงสิ่งใดไม่ได้ ให้บันทึกใน [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) แทนการหลีกเลี่ยงด้วยโค้ดที่คัดลอกหรือยืมมา
4. อย่าเพิ่มโค้ดที่คัดลอกจากเคอร์เนล Linux หรือโครงการอื่น; Linux ถูกศึกษาเป็นเอกสารอ้างอิงแบบอ่านอย่างเดียวสำหรับรูปแบบอินเทอร์เฟซเท่านั้น

## สัญญาอนุญาต

MIT สำหรับโค้ดต้นฉบับในรีโปนี้ — ดู [LICENSE](../../LICENSE) เคอร์เนล Linux ถูกศึกษาเป็นเอกสารอ้างอิงแบบอ่านอย่างเดียวเกี่ยวกับรูปแบบของชั้นการเรียกใช้ระบบ; ไม่มีการคัดลอก, พอร์ต หรือแจกจ่ายโค้ดเคอร์เนลซ้ำที่นี่ และสัญญาอนุญาตของเคอร์เนล Linux ไม่ครอบคลุมโค้ดนี้
