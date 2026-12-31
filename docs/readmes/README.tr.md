<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — Blood ile yazılmış aşamalı bir x86-64 işletim sistemi projesi" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Lisans: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **Blood ile yazılmış aşamalı bir işletim sistemi projesi.**<br>
  Saf Blood ile kullanıcı alanı CLI ve kütüphane katmanı; ayrıca ring 3 süreçleri, COW fork, statik ELF64 yükleyici, bellek içi VFS ve SMP bring-up içeren önyüklenebilir x86-64 çekirdek imajı.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="bloodOS kapağı — önyüklenebilir x86-64 çekirdek, ring 3, COW fork, statik ELF64, SMP bring-up" width="100%">
</p>

## Dil

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <strong>Türkçe</strong> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="X'te beni takip et"></a>
</p>

> **Proje durumu: deneysel (`0.1.0`, henüz etiketli sürüm yok).** `main`, etkin çekirdek bring-up çalışmasını ve Faz 1 kullanıcı alanı çekirdeğini taşır. Çekirdek QEMU'da önyüklenir ve CI'da betikli bir önyükleme testini geçer, ancak **henüz kullanılabilir bir işletim sistemi değildir**: zamanlayıcı BSP'de tek bir çalıştırma kuyruğu çalıştırır, depolama uçucudur, ELF yükleyici yalnızca statik `ET_EXEC` imajlarını işler ve çekirdek hataları panic'e yol açar. Bkz. [Sınırlamalar](#sınırlamalar) ve [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## İçindekiler

- [Genel bakış](#genel-bakış)
- [Mevcut yetenekler](#mevcut-yetenekler)
- [Hızlı başlangıç](#hızlı-başlangıç)
- [Çekirdek kabuğu](#çekirdek-kabuğu)
- [CLI başvurusu](#cli-başvurusu)
- [Depo yapısı](#depo-yapısı)
- [Testler ve CI](#testler-ve-ci)
- [Yol haritası](#yol-haritası)
- [Sınırlamalar](#sınırlamalar)
- [Katkıda bulunma](#katkıda-bulunma)
- [Lisans](#lisans)

## Genel bakış

bloodOS, [Blood](https://github.com/anomalyco/blood) 0.0.29 ile bir işletim sistemi inşa etme girişimidir ve araç zincirinin neleri ifade edebilip edemeyeceğini açıkça belirtir. Depo, her biri doğrulanabilir bir çıkış kriterine sahip fazlara ayrılmıştır:

1. **Kullanıcı alanı temeli (`src/`)** — çalışan bir `bloodos` CLI, kütüphane modülleri ve 48 VM testi. Bu kod saf Blood'dur, dış bağımlılığı yoktur ve FFI kullanmaz.
2. **Kullanıcı alanı çekirdeği ve prototipler (`src/`)** — bellek içi VFS, süreç tablosu, ana makine olgu katmanı, kabuk/boru hattı motoru ve test edilebilir çekirdek biçimli veri yapısı prototipleri (first-fit ayırıcı, halka tampon, round-robin zamanlayıcı, sistem çağrısı dağıtım tablosu).
3. **Önyüklenebilir çekirdek bring-up'ı (`boot/`, `kernel/`, `user/`)** — QEMU altında GRUB multiboot ISO'su ile önyüklenen gerçek bir x86-64 çekirdek imajı. Çekirdek politikası — seri kabuk, komut dağıtımı, bellek içi VFS ve iş parçacığı kararları — Blood'dur. Donanım sınırı (önyükleme stub'ı, tanımlayıcı tabloları, istisna/zamanlayıcı stub'ları, bağlam değiştirme ve çalışma zamanı shim'i) kasıtlı olarak minimum düzeyde assembly/C'dir çünkü Blood 0.0.29'de freestanding hedef, satır içi assembly veya uçucu ham bellek erişimi yoktur.

Proje iki şeyi ayrı tutar: **kullanıcı alanı `bloodos` CLI** normal bir ana makine sürecidir ve `kernel none` bildirir; **çekirdek imajı** `kernel/` ve `boot/` dizinlerinden oluşturulan ayrı bir üründür.

## Mevcut yetenekler

### Kullanıcı alanı (`bloodos` CLI)

- **Saf Blood, sıfır bağımlılık** — `blood pkg lock` sıfır doğrulanmış bağımlılık bildirir; `src/` içinde C, Rust, TypeScript, Node veya FFI yoktur.
- **14 kütüphane modülü** — yollar, argüman ayrıştırma, ortam erişimi, dosya işlemleri, süreç bilgisi, sürüm meta verisi, bellek içi VFS, süreç tabloları, ana makine olguları, kabuk boru hatları, ayırıcı, halka tampon, zamanlayıcı ve sistem çağrısı dağıtım simülasyonları.
- **48 VM testi** — Blood'un deterministik bellek katmanlarına karşı, ayrıca bir kabuk entegrasyon paketi.
- **Betikli boru hatları** — `bloodos -c 'env | grep PATH | count'` veya `bloodos shell` ile.

### Önyüklenebilir x86-64 çekirdeği

- **Önyükleme ve kabuk** — GRUB multiboot ISO → 32→64 bit uzun mod trampolini → Blood çekirdek girişi; COM1 seri kabuk ve çekirdek içi komut dağıtımı.
- **Zamanlayıcı ve kesintili zamanlayıcı** — IDT vektör 32'de 100 Hz PIT; her 5 tick'te çekirdek iş parçacıkları ile ring 3 süreçleri arasında round-robin zamanlama.
- **İstisnalar ve hata izolasyonu** — IDT vektörleri 0–31 durmadan önce vektör, ad, hata kodu ve RIP (ve `#PF` için CR2) yazdırır; kullanıcı modu hataları suçlu süreci öldürür (`status 139`) ve denetimi kabuğa geri verir.
- **Ring 3 süreçleri** — süreç başına sayfa tabloları ve yalnızca süpervizör için çekirdek eşlemeleri, `0x40000000` adresinde özel kullanıcı bölgesi, TSS yığın değiştirme, kesintilenebilir kullanıcı yuvaları ve sabit kotalarla süreç başına yetenek maskeleri (`console`, `vfs`, `ticks`).
- **Sistem çağrıları** — hem `int 0x80` hem de `syscall`/`sysret` (CPU başına GS durumu için `swapgs` ile): `write`, `exit`, `ticks`, `read`, `open` (`O_CREAT` dahil), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **Yazmada kopyalama `fork`** — referans sayımlı 16 MiB sayfa havuzu üzerinde 4 KiB sayfa tabloları; paylaşılan sayfalara yazma tuzak oluşturur ve kopyalar; çıkışta sayfa tabloları ve sayfalar geri kazanılır (`churn 30`).
- **Statik ELF64 yükleyici** — `exec`, barındırılan VFS'den `ET_EXEC` imajlarını `argc`, `argv` ve `envp` ile yükler; `user/init.S` derleme zamanında gerçek bir statik `init.elf` olarak birleştirilir.
- **Bellek içi VFS ve kullanıcı FD'leri** — Blood kabuğunun VFS'si dizin farkındadır (oluşturma/yazmada üst dizinler doğrulanır), yapılandırılabilir bayt kotası uygular (`vfs quota <bytes>`) ve `vfs list` içinde kullanılan/kapasite baytlarını bildirir; dosyaları barındırılan tabloya (12 dosya × 8 KiB) yayımlar, kullanıcı `open`/`read`/`write`/`readdir`/`unlink` burada çalışır ve kabuğun `vfs read`/`vfs list` komutları kullanıcı tarafından oluşturulan dosyaları görür.
- **SMP bring-up** — ACPI MADT ayrıştırma, x2APIC etkinleştirme, `boot/ap_trampoline.S` ile INIT-SIPI-SIPI AP başlatma, CPU başına durum ve TLB shootdown IPI'leri (vektör `0x81`); spinlock'lar sayfa havuzunu, sayfa tablosu havuzunu ve barındırılan VFS tablosunu korur. AP'ler kendi LAPIC zamanlayıcılarını çalıştırır ve bağımsız CPU başına tick sayaçları tutar, ancak zamanlayıcı çalıştırma kuyruğu BSP'de kalır.
- **CI ile doğrulanmış önyükleme** — `Kernel` iş akışı çekirdeği ve ISO'yu derler, `-smp 2` ile QEMU'da önyükler ve betikli oturumu doğrular (ring 3 demoları, fork/exec/ELF, COW, FD yüzeyi, VFS gidiş-dönüşü, churn, SMP çevrimiçi/IPI'ler, panic yolu).

### Bir bakışta durum

| | |
|---|---|
| Sürüm | `0.1.0` (deneysel; henüz etiketli sürüm yok) |
| Kullanıcı alanı CLI | Saf Blood 0.0.29, sıfır bağımlılık, 48 VM testi |
| Çekirdek imajı | Önyüklenebilir x86-64 `kernel.elf` / GRUB ISO; Blood çekirdeği + minimum önyükleme sınırı |
| Çekirdek CI | Check, lint, derleme, ISO, betikli QEMU önyüklemesi (`-smp 2`) |
| Lisans | MIT (yalnızca özgün kod — bkz. [Lisans](#lisans)) |

## Hızlı başlangıç

### Ön koşullar

- **Blood 0.0.29** (`package.blood` ve `kernel/package.blood` içinde sabitlenmiş)
- **Clang/LLD** (Clang 16+) — yerel bağlama ve çekirdek birleştirmesi için
- **Çekirdek imajı için:** QEMU (`qemu-system-x86_64`) ve ISO için `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Blood 0.0.29'i yükleyin:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### Kullanıcı alanı CLI'yı derleyin ve çalıştırın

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

`bloodos info` derleme aşamasını bildirir ve kullanıcı alanı CLI'nın çekirdek olmadığını açıkça söyler:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Çekirdeği derleyin ve önyükleyin

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Beklenen başlangıç seri çıktısı:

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

`scripts/run-qemu.sh` betikli bir oturum çalıştırır ve beklenen tüm işaretler görünmezse başarısız olur (ring 3 hello/hata/yetenek kontrolleri, fork, exec, ELF yükleyici, `syscall`/`sysret`, waitpid, FD işlemleri, COW fork, çift yönlü VFS, churn, SMP çevrimiçi/IPI'ler, çekirdek panic).

## Çekirdek kabuğu

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="QEMU'da bloodOS çekirdek kabuğu: help çıktısı ve COM1'de bloodOS> istemi" width="100%">
</p>

<p align="center">
  <sub>QEMU seri konsolu — <code>help</code> çıktısı ve COM1'de <code>bloodOS&gt;</code> istemi.</sub>
</p>

Çekirdek kabuğu satırları COM1'den okur. Tam komut listesi için `help` çalıştırın.

| Komut | Açıklama |
|---|---|
| `help` | Kabuk komut listesini yazdırır. |
| `status` | Çekirdek önyükleme durumu, zamanlayıcı, zamanlayıcı, CPU, kullanıcı modu ve VFS özeti. |
| `ticks` | PIT zamanlayıcı tick sayacını yazdırır. |
| `ps` | İş parçacığı tablosunu yazdırır: dizin, PID, tür, durum, tick'ler, iş sayacı, çıkış kodu, yetenekler, ad. |
| `spawn` / `kill N` | Bir çekirdek çalışan iş parçacığı başlatır / `N` dizinli iş parçacığını öldürür. |
| `cpus` | CPU başına çevrimiçi durum, BSP zamanlayıcı tick'leri, AP boşta döngüleri ve TLB-shootdown IPI sayıları. |
| `ls` | Bellek içi VFS'yi listeler. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Dizin oluşturur, dosya yazar/okur, bellek içi VFS'yi listeler ve depolanan baytları sınırlar. |
| `run N` | Kullanıcı programı `N`'yi kendi adres alanında başlatır (aşağıya bakın). |
| `churn N` | Sayfa tablosu geri kazanımını sınamak için `N` süreç oluşturur ve toplar. |
| `echo X` | `X` yazdırır. |
| `panic` | `#UD` ve çekirdek panic yolunu tetikler (önyükleme testi tarafından kullanılır). |
| `halt` | Çekirdeği QEMU debug-exit aygıtı üzerinden durdurur. |

### `run N` demo programları

| N | Demo | Neyi sınar |
|---|---|---|
| 0 | `hello` | Ring 3 girişi, `write` sistem çağrısı, `exit`. |
| 1 | `fault` | Ring 3'te geçersiz işlem kodu → `USERFAULT`, süreç öldürülür, kabuk yaşar. |
| 2 | `spin` | Kesintilenebilir iki ring 3 süreci zamanlayıcı tick'lerini biriktirir. |
| 3 | `file` | Yerleşik ve VFS'de yayımlanan dosyalarda `open`/`read`. |
| 4 | `nocap` | Yetenek maskesi `open`'ı reddeder. |
| 5 | `peek` | Kullanıcının yalnızca süpervizör çekirdek belleğini okuması hata verir (`CR2=0x100000`). |
| 6 | `read0` | Engelleyici olmayan konsol okuması 0 bayt döndürür. |
| 7 | `fork` | Ayrı ebeveyn/çocuk dallarıyla fork. |
| 8 | `exec` | `exec`, süreç imajını yerleşik bir blob ile değiştirir. |
| 9 | `syscall`/`sysret` | CPU başına GS durumuyla `syscall` komut yolu. |
| 10 | `waitfork` | Ebeveyn `wait` içinde engellenir ve çocuğun çıkış durumunu toplar. |
| 11 | `fdops` | Barındırılan VFS'de `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink`. |
| 12 | `loader` | `argv`/`envp` ile yüklenen statik ELF64 `init.elf`. |
| 13 | `cow` | Yazmada kopyalama `fork`: çocuk `C` görür, ebeveyn hâlâ `A` görür. |

## CLI başvurusu

`bloodos <komut> [args...]` ana makinede normal bir süreç olarak çalışır.

| Komut | Açıklama |
|---|---|
| `bloodos version` | `bloodOS <version> (<stage>)` yazdırır. |
| `bloodos info` | Süreç özeti: sürüm, aşama, araç zinciri, cwd, argv/env sayıları, Unix zamanı, `kernel none`. |
| `bloodos env [name]` | Ortamı `NAME=value` satırları olarak listeler veya bir değişkeni yazdırır (`not set: <name>` ile başarısız olur). |
| `bloodos path join <base> <child> ...` | Yol parçalarını çift ayırıcı olmadan birleştirir. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Yol ayrıştırma. |
| `bloodos path normalize <value>` | `.`, `..` ve yinelenen ayırıcıları daraltır; kökte durur. |
| `bloodos stat <path>` | `size <n> bytes (<human>)` veya `missing: <path>` yazdırır. |
| `bloodos ls [path]` | Bir dizini listeler, dizinleri `/` ile işaretler. |
| `bloodos cat <path>` | Bir dosyayı yazdırır. |
| `bloodos wc <path>` | `<lines> <words> <bytes> <name>` yazdırır. |
| `bloodos sysinfo` | Ana makine olguları: OS, cwd, home, shell, tmpdir, env sayısı, PATH girdileri, Unix zamanı, `kernel none`. |
| `bloodos vfs demo` | Bellek içi VFS demosu: yaz, oku, listele, kaldır. |
| `bloodos proc demo` | Süreç tablosu demosu: başlat, durum, çıkış, topla. |
| `bloodos alloc-sim` | First-fit ayırıcı demosu: böl, serbest bırak, yeniden kullan, birleştir. |
| `bloodos sched-sim [quantum] [work...]` | Round-robin zamanlayıcı simülasyonu (varsayılan quantum 2, yükler `7 4 5`). |
| `bloodos syscall-sim` | Linux x86-64 numaraları ve errno biçimleriyle sistem çağrısı dağıtım simülasyonu. |
| `bloodos ring-sim` | Sabit kapasiteli halka tampon demosu: doldur, üzerine yaz, gözat, boşalt. |
| `bloodos shell [script]` | `\|` boru hatlarıyla betik satırlarını çalıştırır; betik verilmezse stdin okur. |
| `bloodos grep <needle>` | `<needle>` içeren boru girdisi satırlarını süzer. |
| `bloodos count` | Boru girdisi satırlarını sayar. |
| `bloodos help` | Kullanımı, seçenekleri ve örnekleri yazdırır. |

**Genel seçenekler**

| Seçenek | Anlamı |
|---|---|
| `-h`, `--help` | Yardımı göster. |
| `-V`, `--version` | Sürümü göster. |
| `-o`, `--output <file>` | Komut çıktısını stdout yerine dosyaya yaz. |
| `-c`, `--command <script>` | Boru hatlarıyla kabuk betiği satırlarını çalıştır, ör. `bloodos -c 'env \| grep PATH \| count'`. |

> **Not:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` ve `proc demo` sıradan bellek üzerinde kullanıcı alanı prototipleri/simülasyonlarıdır. Gerçek zamanlayıcı, ayırıcı ve VFS, önyüklenebilir çekirdek imajının içindedir.

## Depo yapısı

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

## Testler ve CI

**Kullanıcı alanı**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Linux iş akışı (`.github/workflows/linux.yml`) yukarıdakilerin tümünü çalıştırır, yerel `bloodos` ikilisini derler ve entegrasyon paketini `ubuntu-latest` üzerinde çalıştırır.

**Çekirdek**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

Çekirdek iş akışı (`.github/workflows/kernel.yml`) çekirdek paketini denetler ve lint'ler, `kernel.elf` ve `bloodos.iso` dosyalarını derler, ardından ISO'yu `-smp 2` ile QEMU'da önyükler. Önyükleme betiği ring 3 çıktısını, yetenek reddini, kullanıcı hatası kurtarmayı, fork/exec, `syscall`/`sysret`, `wait`, FD yüzeyini, `argv`/`envp` ile ELF64 yüklemeyi, COW izolasyonunu, çift yönlü VFS görünürlüğünü, sayfa tablosu geri kazanımını (`churn 30`), AP TLB-shootdown IPI'leriyle iki CPU'nun çevrimiçi olmasını ve son `#UD` panic yolunu doğrular.

## Yol haritası

| Faz | Amaç | Durum |
|---|---|---|
| 0 | Kullanıcı alanı araçları ve kütüphane katmanı | Temel sürüm `0.1.0`; saf Blood CLI ve çekirdek modüller |
| 1 | Kullanıcı alanı çekirdeği ve çekirdeğe yakın prototipler | VFS, süreç tablosu, ana makine olguları, kabuk boru hatları, ayırıcı/halka/zamanlayıcı/sistem çağrısı simülasyonları |
| Çekirdek bring-up | Süreçler, bellek ve SMP temelleriyle önyüklenebilir x86-64 çekirdeği | **`main` üzerinde (yayımlanmadı):** ring 3, sistem çağrıları, COW fork, statik ELF64, barındırılan VFS, sayfa geri kazanımı, AP başlatma ve TLB shootdown IPI'leri |
| Linux ABI uyumluluğu | Değiştirilmemiş statik Linux ikililerini çalıştırma | Başlanmadı; sistem çağrısı yüzeyi ve yükleyici boşlukları sürüyor |

Tam fazlar, çıkış kriterleri ve engeller [docs/ROADMAP.md](../../docs/ROADMAP.md) içindedir. Güncel öncelikler LAPIC zamanlayıcılarıyla beslenen CPU başına çalıştırma kuyrukları, daha zengin VFS/depolama, dinamik ELF desteği ve daha güçlü kota/muhasebedir.

## Sınırlamalar

**Araç zinciri boşlukları (Blood 0.0.29)**

- Freestanding/çıplak metal hedef yok; Blood ana makine platformlarını hedefler ve bir çalışma zamanı bağlar.
- Tanımlayıcı tabloları, tuzaklar, sayfa tabloları veya `syscall` girişi için satır içi assembly veya ayrıcalıklı intrinsics yok.
- MMIO, sayfa tabloları veya tanımlayıcı yapıları için uçucu/güvensiz ham bellek modeli yok.
- Tahsissiz çalışma zamanı modu yok; bu yüzden çekirdek veri yapıları sabit boyutlu havuzlar kullanır.
- Ham sistem çağrısı ABI'si veya özel giriş/bağlayıcı düzeni denetimi yok.

Bu boşluklar, çekirdeğin `kernel/package.blood` içinde açık FFI sembol listesiyle minimum assembly/C donanım sınırı (`boot/`) kullanmasının nedenidir; Blood çekirdek politikası katmanı olarak kalır.

**Güncel çekirdek sınırları**

- **SMP:** AP'ler çevrimiçi, kendi LAPIC zamanlayıcı tick'lerini alır ve TLB shootdown IPI'lerini işler, ancak çalıştırma kuyruğu ve zamanlayıcı hâlâ yalnızca BSP'dedir; AP'lerde kullanıcı işi çalışmaz ve CPU başına çalıştırma kuyrukları henüz uygulanmadı.
- **ELF:** yalnızca statik `ET_EXEC` x86-64 — `PT_INTERP`, dinamik bağlama, yeniden konumlandırma veya ASLR yok; `argv`/`envp` 4 girdi × 32 bayt ile sınırlı.
- **Depolama ve VFS:** yalnızca uçucu bellek — blok sürücüsü veya kalıcı dosya sistemi yok. Kabuk VFS'si dizin farkındalıklı yollar, bayt kotası ve bayt muhasebesiyle 8 girdi tutar; barındırılan kullanıcı dosya tablosu düzdür (dizin yok) ve 12 × 8 KiB'de sabittir.
- **Bellek ve kotalar:** temel yetenek maskeleri ve kabuk VFS bayt kotasıyla sabit havuzlar (yuvalar, bölgeler, FD'ler, sayfa tablosu sayfaları); süreç başına bayt muhasebesi, talep üzerine sayfalama veya sinyaller yok.
- **Hatalar:** kullanıcı hataları süreci öldürür; çekirdek hataları panic'e gider ve durur.
- **Çekirdek yığını:** Blood yığını çekirdek içinde kullanılamaz; çekirdek yapıları statik havuzlar kullanır.
- **Linux ABI:** uygulanmadı. Çekirdek kendi sistem çağrısı numaralarını 1–12 kullanır; `syscallsim` yalnızca Linux numaralı bir dağıtım tablosunu simüle eder.

Tam boşluk kaydı [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) ve [docs/BUGS.md](../../docs/BUGS.md) içindedir.

## Katkıda bulunma

Issue ve pull request'ler memnuniyetle karşılanır. PR açmadan önce:

1. Kullanıcı alanı kapılarını çalıştırın (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Çekirdek değişiklikleri için çekirdek check/lint ve QEMU önyükleme testini çalıştırın veya `Kernel` iş akışının geçtiğini doğrulayın.
3. İddiaları kod ve testlere bağlı tutun; Blood 0.0.29 bir şeyi ifade edemiyorsa, kopyalanmış veya ödünç alınmış kodla etrafından dolaşmak yerine [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) içinde belgeleyin.
4. Linux çekirdeğinden veya diğer projelerden kopyalanmış kod eklemeyin; Linux yalnızca arayüz biçimi için salt okunur referans olarak incelenir.

## Lisans

Bu depodaki özgün kod için MIT — bkz. [LICENSE](../../LICENSE). Linux çekirdeği, sistem çağrısı katmanının nasıl şekillendiğine dair salt okunur bir referans olarak incelenir; burada hiçbir çekirdek kaynak kodu kopyalanmaz, taşınmaz veya yeniden dağıtılmaz ve Linux çekirdeğinin lisansı bu kodu kapsamaz.
