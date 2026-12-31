<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — Blood में लिखा गया चरणबद्ध x86-64 ऑपरेटिंग सिस्टम प्रोजेक्ट" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="लाइसेंस: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **Blood में लिखा गया एक चरणबद्ध ऑपरेटिंग सिस्टम प्रोजेक्ट।**<br>
  शुद्ध Blood में उपयोगकर्ता-स्थान CLI और लाइब्रेरी परत, साथ ही ring 3 प्रक्रियाओं, COW fork, स्थिर ELF64 लोडर, इन-मेमोरी VFS और SMP ब्रिंग-अप वाली बूट करने योग्य x86-64 कर्नेल इमेज।
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="bloodOS कवर — बूट करने योग्य x86-64 कर्नेल, ring 3, COW fork, स्थिर ELF64, SMP ब्रिंग-अप" width="100%">
</p>

## भाषा

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <strong>हिन्दी</strong> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="X पर मुझे फ़ॉलो करें"></a>
</p>

> **प्रोजेक्ट स्थिति: प्रायोगिक (`0.1.0`, अभी कोई टैग किया गया रिलीज़ नहीं)।** `main` में सक्रिय कर्नेल ब्रिंग-अप और चरण 1 का उपयोगकर्ता-स्थान कोर है। कर्नेल QEMU में बूट होता है और CI में स्क्रिप्टेड बूट टेस्ट पास करता है, लेकिन **यह अभी उपयोग योग्य ऑपरेटिंग सिस्टम नहीं है**: शेड्यूलर BSP पर एक ही रन क्यू चलाता है, स्टोरेज वाष्पशील है, ELF लोडर केवल स्थिर `ET_EXEC` इमेज संभालता है, और कर्नेल की गलतियाँ panic करती हैं। [सीमाएँ](#सीमाएँ) और [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) देखें।

## विषय-सूची

- [अवलोकन](#अवलोकन)
- [वर्तमान क्षमताएँ](#वर्तमान-क्षमताएँ)
- [त्वरित शुरुआत](#त्वरित-शुरुआत)
- [कर्नेल शेल](#कर्नेल-शेल)
- [CLI संदर्भ](#cli-संदर्भ)
- [रिपॉज़िटरी संरचना](#रिपॉज़िटरी-संरचना)
- [परीक्षण और CI](#परीक्षण-और-ci)
- [रोडमैप](#रोडमैप)
- [सीमाएँ](#सीमाएँ)
- [योगदान](#योगदान)
- [लाइसेंस](#लाइसेंस)

## अवलोकन

bloodOS, [Blood](https://github.com/anomalyco/blood) 0.0.29 में ऑपरेटिंग सिस्टम बनाने का प्रयास है और यह स्पष्ट रखता है कि टूलचेन क्या व्यक्त कर सकता है और क्या नहीं। रिपॉज़िटरी चरणों में व्यवस्थित है, हर चरण का सत्यापन योग्य निकास मानदंड है:

1. **उपयोगकर्ता-स्थान आधार (`src/`)** — कार्यशील `bloodos` CLI, लाइब्रेरी मॉड्यूल और 48 VM टेस्ट। यह कोड शुद्ध Blood है, कोई बाहरी निर्भरता नहीं और कोई FFI नहीं।
2. **उपयोगकर्ता-स्थान कोर और प्रोटोटाइप (`src/`)** — इन-मेमोरी VFS, प्रक्रिया तालिका, होस्ट-तथ्य परत, शेल/पाइपलाइन इंजन, और परीक्षण योग्य कर्नेल-आकार डेटा संरचना प्रोटोटाइप (first-fit एलोकेटर, रिंग बफ़र, राउंड-रॉबिन शेड्यूलर, सिस्टम-कॉल डिस्पैच तालिका)।
3. **बूट करने योग्य कर्नेल का ब्रिंग-अप (`boot/`, `kernel/`, `user/`)** — वास्तविक x86-64 कर्नेल इमेज जो GRUB multiboot ISO के ज़रिए QEMU में बूट होती है। कर्नेल नीति — सीरियल शेल, कमांड डिस्पैच, इन-मेमोरी VFS और थ्रेड निर्णय — Blood है। हार्डवेयर सीमा (बूट स्टब, डिस्क्रिप्टर तालिकाएँ, अपवाद/टाइमर स्टब, कॉन्टेक्स्ट स्विच और रनटाइम शिम) जानबूझकर न्यूनतम असेंबली/C है क्योंकि Blood 0.0.29 में freestanding टारगेट, इनलाइन असेंबली या वाष्पशील कच्ची मेमोरी पहुँच नहीं है।

प्रोजेक्ट दो चीज़ों को अलग रखता है: **उपयोगकर्ता-स्थान `bloodos` CLI** एक सामान्य होस्ट प्रक्रिया है और `kernel none` रिपोर्ट करती है; **कर्नेल इमेज** `kernel/` और `boot/` से बना एक अलग आर्टिफैक्ट है।

## वर्तमान क्षमताएँ

### उपयोगकर्ता-स्थान (`bloodos` CLI)

- **शुद्ध Blood, शून्य निर्भरता** — `blood pkg lock` शून्य सत्यापित निर्भरताएँ रिपोर्ट करता है; `src/` में C, Rust, TypeScript, Node या FFI नहीं।
- **14 लाइब्रेरी मॉड्यूल** — पथ, तर्क पार्सिंग, पर्यावरण पहुँच, फ़ाइल ऑपरेशन, प्रक्रिया जानकारी, संस्करण मेटाडेटा, इन-मेमोरी VFS, प्रक्रिया तालिकाएँ, होस्ट तथ्य, शेल पाइपलाइन, एलोकेटर, रिंग बफ़र, शेड्यूलर और सिस्टम-कॉल डिस्पैच सिमुलेशन।
- **48 VM टेस्ट** — Blood की नियतात्मक इन-मेमोरी परतों पर, साथ में शेल इंटीग्रेशन सूट।
- **स्क्रिप्टेड पाइपलाइन** — `bloodos -c 'env | grep PATH | count'` या `bloodos shell` के ज़रिए।

### बूट करने योग्य x86-64 कर्नेल

- **बूट और शेल** — GRUB multiboot ISO → 32→64-बिट लॉन्ग-मोड ट्रैम्पोलिन → Blood कर्नेल प्रवेश; COM1 सीरियल शेल और कर्नेल-भीतर कमांड डिस्पैच।
- **टाइमर और प्रीएम्प्टिव शेड्यूलर** — IDT वेक्टर 32 पर 100 Hz PIT; हर 5 टिक पर कर्नेल थ्रेड और ring 3 प्रक्रियाओं के बीच राउंड-रॉबिन शेड्यूलिंग।
- **अपवाद और त्रुटि अलगाव** — IDT वेक्टर 0–31 रुकने से पहले वेक्टर, नाम, त्रुटि कोड और RIP (और `#PF` के लिए CR2) प्रिंट करते हैं; उपयोगकर्ता-मोड त्रुटियाँ दोषी प्रक्रिया को मार देती हैं (`status 139`) और नियंत्रण शेल को लौटाती हैं।
- **Ring 3 प्रक्रियाएँ** — प्रति-प्रक्रिया पेज तालिकाएँ, केवल सुपरवाइज़र के लिए कर्नेल मैपिंग, `0x40000000` पर समर्पित उपयोगकर्ता क्षेत्र, TSS स्टैक स्विचिंग, प्रीएम्प्टिबल उपयोगकर्ता स्लॉट और प्रति-प्रक्रिया क्षमता मास्क (`console`, `vfs`, `ticks`) स्थिर कोटा के साथ।
- **सिस्टम कॉल** — `int 0x80` और `syscall`/`sysret` (प्रति-CPU GS स्थिति के लिए `swapgs` सहित) दोनों: `write`, `exit`, `ticks`, `read`, `open` (`O_CREAT` सहित), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`।
- **कॉपी-ऑन-राइट `fork`** — रेफ़रेंस-काउंटेड 16 MiB पेज पूल पर 4 KiB पेज तालिकाएँ; साझा पेजों में लिखने पर ट्रैप होता है और कॉपी होती है; बाहर निकलने पर पेज तालिकाएँ और पेज वापस लिए जाते हैं (`churn 30`)।
- **स्थिर ELF64 लोडर** — `exec` होस्टेड VFS से `ET_EXEC` इमेज को `argc`, `argv` और `envp` के साथ लोड करता है; `user/init.S` बिल्ड समय पर वास्तविक स्थिर `init.elf` में असेंबल होता है।
- **इन-मेमोरी VFS और उपयोगकर्ता FD** — Blood शेल का VFS डायरेक्टरी-जागरूक है (बनाने/लिखने पर पैरेंट सत्यापित), कॉन्फ़िगर करने योग्य बाइट कोटा (`vfs quota <bytes>`) लागू करता है और `vfs list` में प्रयुक्त/क्षमता बाइट बताता है; यह फ़ाइलों को होस्टेड तालिका (12 फ़ाइलें × 8 KiB) में प्रकाशित करता है जहाँ उपयोगकर्ता के `open`/`read`/`write`/`readdir`/`unlink` काम करते हैं, और शेल के `vfs read`/`vfs list` उपयोगकर्ता-निर्मित फ़ाइलें देखते हैं।
- **SMP ब्रिंग-अप** — ACPI MADT पार्सिंग, x2APIC सक्षम करना, `boot/ap_trampoline.S` से INIT-SIPI-SIPI AP स्टार्ट, प्रति-CPU स्थिति और TLB शूटडाउन IPI (वेक्टर `0x81`); स्पिनलॉक पेज पूल, पेज-तालिका पूल और होस्टेड VFS तालिका की रक्षा करते हैं। AP अपने LAPIC टाइमर चलाते हैं और स्वतंत्र प्रति-CPU टिक गिनती रखते हैं, लेकिन शेड्यूलर रन क्यू BSP पर ही रहता है।
- **CI-सत्यापित बूट** — `Kernel` वर्कफ़्लो कर्नेल और ISO बनाता है, `-smp 2` के साथ QEMU में बूट करता है और स्क्रिप्टेड सत्र का दावा करता है (ring 3 डेमो, fork/exec/ELF, COW, FD सतह, VFS राउंड-ट्रिप, churn, SMP ऑनलाइन/IPI, panic पथ)।

### एक नज़र में स्थिति

| | |
|---|---|
| संस्करण | `0.1.0` (प्रायोगिक; अभी कोई टैग किया रिलीज़ नहीं) |
| उपयोगकर्ता-स्थान CLI | शुद्ध Blood 0.0.29, शून्य निर्भरता, 48 VM टेस्ट |
| कर्नेल इमेज | बूट करने योग्य x86-64 `kernel.elf` / GRUB ISO; Blood कर्नेल + न्यूनतम बूट सीमा |
| कर्नेल CI | Check, lint, बिल्ड, ISO, स्क्रिप्टेड QEMU बूट (`-smp 2`) |
| लाइसेंस | MIT (केवल मूल कोड — [लाइसेंस](#लाइसेंस) देखें) |

## त्वरित शुरुआत

### पूर्वापेक्षाएँ

- **Blood 0.0.29** (`package.blood` और `kernel/package.blood` में पिन किया गया)
- **Clang/LLD** (Clang 16+) — नेटिव लिंकिंग और कर्नेल असेंबली के लिए
- **कर्नेल इमेज के लिए:** QEMU (`qemu-system-x86_64`) और ISO के लिए `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Blood 0.0.29 इंस्टॉल करें:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### उपयोगकर्ता-स्थान CLI बनाएँ और चलाएँ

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

`bloodos info` बिल्ड चरण बताता है और स्पष्ट रूप से कहता है कि उपयोगकर्ता-स्थान CLI कर्नेल नहीं है:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### कर्नेल बनाएँ और बूट करें

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

अपेक्षित प्रारंभिक सीरियल आउटपुट:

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

`scripts/run-qemu.sh` स्क्रिप्टेड सत्र चलाता है और तब तक विफल रहता है जब तक सभी अपेक्षित मार्कर न दिखें (ring 3 hello/त्रुटि/क्षमता जाँच, fork, exec, ELF लोडर, `syscall`/`sysret`, waitpid, FD ऑपरेशन, COW fork, द्विदिश VFS, churn, SMP ऑनलाइन/IPI, कर्नेल panic)।

## कर्नेल शेल

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="QEMU में bloodOS कर्नेल शेल: help आउटपुट और COM1 पर bloodOS> प्रॉम्प्ट" width="100%">
</p>

<p align="center">
  <sub>QEMU सीरियल कंसोल — <code>help</code> आउटपुट और COM1 पर <code>bloodOS&gt;</code> प्रॉम्प्ट।</sub>
</p>

कर्नेल शेल COM1 से पंक्तियाँ पढ़ता है। पूरी कमांड सूची के लिए `help` चलाएँ।

| कमांड | विवरण |
|---|---|
| `help` | शेल कमांड सूची प्रिंट करता है। |
| `status` | कर्नेल बूट स्थिति, टाइमर, शेड्यूलर, CPU, उपयोगकर्ता-मोड और VFS सारांश। |
| `ticks` | PIT टाइमर टिक काउंटर प्रिंट करता है। |
| `ps` | थ्रेड तालिका प्रिंट करता है: इंडेक्स, PID, प्रकार, स्थिति, टिक, कार्य काउंटर, निकास कोड, क्षमताएँ, नाम। |
| `spawn` / `kill N` | कर्नेल वर्कर थ्रेड शुरू करता है / इंडेक्स `N` का थ्रेड मारता है। |
| `cpus` | प्रति-CPU ऑनलाइन स्थिति, BSP टाइमर टिक, AP निष्क्रिय लूप और TLB-शूटडाउन IPI गिनती। |
| `ls` | इन-मेमोरी VFS सूचीबद्ध करता है। |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | डायरेक्टरी बनाना, फ़ाइल लिखना/पढ़ना, इन-मेमोरी VFS सूचीबद्ध करना और संग्रहीत बाइट सीमित करना। |
| `run N` | उपयोगकर्ता प्रोग्राम `N` को उसके अपने पता स्थान में शुरू करता है (नीचे देखें)। |
| `churn N` | पेज-तालिका पुनर्प्राप्ति परीक्षण के लिए `N` प्रक्रियाएँ बनाता और समाप्त करता है। |
| `echo X` | `X` प्रिंट करता है। |
| `panic` | `#UD` और कर्नेल panic पथ ट्रिगर करता है (बूट टेस्ट द्वारा उपयोग)। |
| `halt` | QEMU debug-exit डिवाइस से कर्नेल रोकता है। |

### `run N` डेमो प्रोग्राम

| N | डेमो | क्या परखता है |
|---|---|---|
| 0 | `hello` | Ring 3 प्रवेश, `write` सिस्टम कॉल, `exit`। |
| 1 | `fault` | Ring 3 में अवैध opcode → `USERFAULT`, प्रक्रिया मारी गई, शेल जीवित। |
| 2 | `spin` | दो प्रीएम्प्टिबल ring 3 प्रक्रियाएँ टाइमर टिक जमा करती हैं। |
| 3 | `file` | अंतर्निहित और VFS-प्रकाशित फ़ाइलों पर `open`/`read`। |
| 4 | `nocap` | क्षमता मास्क `open` अस्वीकार करता है। |
| 5 | `peek` | सुपरवाइज़र-केवल कर्नेल मेमोरी की उपयोगकर्ता पठन विफल (`CR2=0x100000`)। |
| 6 | `read0` | गैर-ब्लॉकिंग कंसोल पठन 0 बाइट लौटाता है। |
| 7 | `fork` | अलग माता/संतान शाखाओं वाला fork। |
| 8 | `exec` | `exec` प्रक्रिया इमेज को अंतर्निहित blob से बदलता है। |
| 9 | `syscall`/`sysret` | प्रति-CPU GS स्थिति के साथ `syscall` निर्देश पथ। |
| 10 | `waitfork` | माता `wait` में ब्लॉक होती है और संतान का निकास स्थिति लेती है। |
| 11 | `fdops` | होस्टेड VFS पर `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink`। |
| 12 | `loader` | `argv`/`envp` के साथ लोड की गई स्थिर ELF64 `init.elf`। |
| 13 | `cow` | कॉपी-ऑन-राइट `fork`: संतान `C` देखती है, माता अब भी `A`। |

## CLI संदर्भ

`bloodos <कमांड> [args...]` होस्ट पर सामान्य प्रक्रिया के रूप में चलता है।

| कमांड | विवरण |
|---|---|
| `bloodos version` | `bloodOS <version> (<stage>)` प्रिंट करता है। |
| `bloodos info` | प्रक्रिया सारांश: संस्करण, चरण, टूलचेन, cwd, argv/env गिनती, Unix समय, `kernel none`। |
| `bloodos env [name]` | पर्यावरण को `NAME=value` पंक्तियों के रूप में सूचीबद्ध करता है, या एक चर प्रिंट करता है (विफलता: `not set: <name>`)। |
| `bloodos path join <base> <child> ...` | दोहरे विभाजक के बिना पथ खंड जोड़ता है। |
| `bloodos path dirname \| basename \| ext \| stem <value>` | पथ अपघटन। |
| `bloodos path normalize <value>` | `.`, `..` और दोहराए विभाजक समेटता है; रूट पर रुकता है। |
| `bloodos stat <path>` | `size <n> bytes (<human>)` या `missing: <path>` प्रिंट करता है। |
| `bloodos ls [path]` | डायरेक्टरी सूचीबद्ध करता है, डायरेक्टरी को `/` से चिह्नित करता है। |
| `bloodos cat <path>` | फ़ाइल प्रिंट करता है। |
| `bloodos wc <path>` | `<lines> <words> <bytes> <name>` प्रिंट करता है। |
| `bloodos sysinfo` | होस्ट तथ्य: OS, cwd, home, shell, tmpdir, env गिनती, PATH प्रविष्टियाँ, Unix समय, `kernel none`। |
| `bloodos vfs demo` | इन-मेमोरी VFS डेमो: लिखें, पढ़ें, सूचीबद्ध करें, हटाएँ। |
| `bloodos proc demo` | प्रक्रिया तालिका डेमो: बनाएँ, स्थिति, निकास, समाप्त करें। |
| `bloodos alloc-sim` | first-fit एलोकेटर डेमो: विभाजन, मुक्ति, पुन: उपयोग, विलय। |
| `bloodos sched-sim [quantum] [work...]` | राउंड-रॉबिन शेड्यूलर सिमुलेशन (डिफ़ॉल्ट quantum 2, कार्यभार `7 4 5`)। |
| `bloodos syscall-sim` | Linux x86-64 नंबर और errno आकृतियों के साथ सिस्टम-कॉल डिस्पैच सिमुलेशन। |
| `bloodos ring-sim` | स्थिर क्षमता रिंग बफ़र डेमो: भरें, अधिलेखन, झलक, निकासी। |
| `bloodos shell [script]` | `\|` पाइपलाइन वाली स्क्रिप्ट पंक्तियाँ चलाता है; स्क्रिप्ट न होने पर stdin पढ़ता है। |
| `bloodos grep <needle>` | `<needle>` वाली पाइप इनपुट पंक्तियाँ छानता है। |
| `bloodos count` | पाइप इनपुट पंक्तियाँ गिनता है। |
| `bloodos help` | उपयोग, विकल्प और उदाहरण प्रिंट करता है। |

**वैश्विक विकल्प**

| विकल्प | अर्थ |
|---|---|
| `-h`, `--help` | सहायता दिखाएँ। |
| `-V`, `--version` | संस्करण दिखाएँ। |
| `-o`, `--output <file>` | कमांड आउटपुट stdout के बजाय फ़ाइल में लिखें। |
| `-c`, `--command <script>` | पाइपलाइन वाली शेल स्क्रिप्ट पंक्तियाँ चलाएँ, जैसे `bloodos -c 'env \| grep PATH \| count'`। |

> **नोट:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` और `proc demo` सामान्य मेमोरी पर उपयोगकर्ता-स्थान प्रोटोटाइप/सिमुलेशन हैं। असली शेड्यूलर, एलोकेटर और VFS बूट करने योग्य कर्नेल इमेज के भीतर हैं।

## रिपॉज़िटरी संरचना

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

## परीक्षण और CI

**उपयोगकर्ता-स्थान**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Linux वर्कफ़्लो (`.github/workflows/linux.yml`) उपरोक्त सभी चलाता है, नेटिव `bloodos` बाइनरी बनाता है और `ubuntu-latest` पर इंटीग्रेशन सूट चलाता है।

**कर्नेल**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

कर्नेल वर्कफ़्लो (`.github/workflows/kernel.yml`) कर्नेल पैकेज की जाँच और lint करता है, `kernel.elf` और `bloodos.iso` बनाता है, फिर ISO को `-smp 2` के साथ QEMU में बूट करता है। बूट स्क्रिप्ट ring 3 आउटपुट, क्षमता अस्वीकृति, उपयोगकर्ता त्रुटि पुनर्प्राप्ति, fork/exec, `syscall`/`sysret`, `wait`, FD सतह, `argv`/`envp` सहित ELF64 लोडिंग, COW अलगाव, द्विदिश VFS दृश्यता, पेज-तालिका पुनर्प्राप्ति (`churn 30`), AP TLB-शूटडाउन IPI के साथ दोनों CPU ऑनलाइन, और अंतिम `#UD` panic पथ का दावा करता है।

## रोडमैप

| चरण | लक्ष्य | स्थिति |
|---|---|---|
| 0 | उपयोगकर्ता-स्थान उपयोगिताएँ और लाइब्रेरी परत | आधार संस्करण `0.1.0`; शुद्ध Blood CLI और कोर मॉड्यूल |
| 1 | उपयोगकर्ता-स्थान कोर और कर्नेल-निकट प्रोटोटाइप | VFS, प्रक्रिया तालिका, होस्ट तथ्य, शेल पाइपलाइन, एलोकेटर/रिंग/शेड्यूलर/सिस्टम-कॉल सिमुलेशन |
| कर्नेल ब्रिंग-अप | प्रक्रियाओं, मेमोरी और SMP आधार वाला बूट करने योग्य x86-64 कर्नेल | **`main` पर (अप्रकाशित):** ring 3, सिस्टम कॉल, COW fork, स्थिर ELF64, होस्टेड VFS, पेज पुनर्प्राप्ति, AP स्टार्ट और TLB शूटडाउन IPI |
| Linux ABI संगतता | अनुमोदित स्थिर Linux बाइनरी चलाना | शुरू नहीं हुआ; सिस्टम-कॉल सतह और लोडर में अंतराल शेष हैं |

पूरे चरण, निकास मानदंड और अवरोध [docs/ROADMAP.md](../../docs/ROADMAP.md) में हैं। वर्तमान प्राथमिकताएँ LAPIC टाइमर से पोषित प्रति-CPU रन क्यू, समृद्ध VFS/स्टोरेज, गतिशील ELF समर्थन और मज़बूत कोटा/लेखांकन हैं।

## सीमाएँ

**टूलचेन अंतराल (Blood 0.0.29)**

- कोई freestanding/बेयर-मेटल टारगेट नहीं; Blood होस्ट प्लेटफ़ॉर्म को लक्षित करता है और रनटाइम लिंक करता है।
- डिस्क्रिप्टर तालिकाओं, ट्रैप, पेज तालिकाओं या `syscall` प्रवेश के लिए इनलाइन असेंबली या विशेष इंट्रिन्सिक नहीं।
- MMIO, पेज तालिकाओं या डिस्क्रिप्टर संरचनाओं के लिए वाष्पशील/असुरक्षित कच्ची मेमोरी मॉडल नहीं।
- आवंटन-मुक्त रनटाइम मोड नहीं; इसलिए कर्नेल डेटा संरचनाएँ स्थिर आकार के पूल का उपयोग करती हैं।
- कच्चा सिस्टम-कॉल ABI या कस्टम प्रवेश/लिंकर लेआउट नियंत्रण नहीं।

इन्हीं अंतरालों के कारण कर्नेल `kernel/package.blood` में स्पष्ट FFI प्रतीक सूची के साथ न्यूनतम असेंबली/C हार्डवेयर सीमा (`boot/`) का उपयोग करता है; Blood कर्नेल नीति परत बना रहता है।

**वर्तमान कर्नेल सीमाएँ**

- **SMP:** AP ऑनलाइन हैं, अपने LAPIC टाइमर टिक प्राप्त करते हैं और TLB शूटडाउन IPI सेवा करते हैं, लेकिन रन क्यू और शेड्यूलर अब भी केवल BSP पर हैं; AP पर कोई उपयोगकर्ता कार्य नहीं चलता और प्रति-CPU रन क्यू अभी लागू नहीं हैं।
- **ELF:** केवल स्थिर `ET_EXEC` x86-64 — `PT_INTERP`, गतिशील लिंकिंग, रीलोकेशन या ASLR नहीं; `argv`/`envp` 4 प्रविष्टियाँ × 32 बाइट तक सीमित।
- **स्टोरेज और VFS:** केवल वाष्पशील मेमोरी — कोई ब्लॉक ड्राइवर या स्थायी फ़ाइल सिस्टम नहीं। शेल VFS में डायरेक्टरी-जागरूक पथ, बाइट कोटा और बाइट लेखांकन वाली 8 प्रविष्टियाँ हैं; होस्टेड उपयोगकर्ता फ़ाइल तालिका सपाट (डायरेक्टरी रहित) और 12 × 8 KiB पर स्थिर है।
- **मेमोरी और कोटा:** स्थिर पूल (स्लॉट, क्षेत्र, FD, पेज-तालिका पेज) बुनियादी क्षमता मास्क और शेल VFS बाइट कोटा के साथ; प्रति-प्रक्रिया बाइट लेखांकन, माँग-पेजिंग या सिग्नल नहीं।
- **त्रुटियाँ:** उपयोगकर्ता त्रुटियाँ प्रक्रिया को मारती हैं; कर्नेल त्रुटियाँ panic करके रुकती हैं।
- **कर्नेल हीप:** Blood हीप कर्नेल में उपयोग योग्य नहीं है; कर्नेल संरचनाएँ स्थिर पूल का उपयोग करती हैं।
- **Linux ABI:** लागू नहीं। कर्नेल अपने सिस्टम-कॉल नंबर 1–12 उपयोग करता है; `syscallsim` केवल Linux-नंबर वाली डिस्पैच तालिका का सिमुलेशन करता है।

पूरा अंतराल रिकॉर्ड [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) और [docs/BUGS.md](../../docs/BUGS.md) में है।

## योगदान

इश्यू और पुल रिक्वेस्ट का स्वागत है। PR खोलने से पहले:

1. उपयोगकर्ता-स्थान गेट चलाएँ (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`)।
2. कर्नेल बदलावों के लिए कर्नेल check/lint और QEMU बूट टेस्ट चलाएँ, या पुष्टि करें कि `Kernel` वर्कफ़्लो पास होता है।
3. दावों को कोड और टेस्ट से जोड़े रखें; यदि Blood 0.0.29 कुछ व्यक्त नहीं कर सकता, तो उसे कॉपी या उधार लिए कोड से टालने के बजाय [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) में दर्ज करें।
4. Linux कर्नेल या अन्य प्रोजेक्ट से कॉपी किया कोड न जोड़ें; Linux केवल इंटरफ़ेस आकृति के लिए रीड-ओनली संदर्भ के रूप में पढ़ा जाता है।

## लाइसेंस

इस रिपॉज़िटरी के मूल कोड के लिए MIT — [LICENSE](../../LICENSE) देखें। Linux कर्नेल को केवल रीड-ओनली संदर्भ के रूप में पढ़ा जाता है कि सिस्टम-कॉल परत कैसी बनती है; यहाँ कोई कर्नेल स्रोत कोड कॉपी, पोर्ट या पुनर्वितरित नहीं किया गया है, और Linux कर्नेल का लाइसेंस इस कोड तक विस्तारित नहीं होता।
