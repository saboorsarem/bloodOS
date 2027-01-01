<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — un projet de système d'exploitation x86-64 par phases écrit en Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Licence : MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.30-e11d3a" alt="Blood 0.0.30"></a>
</p>

<p align="center">
  **Un projet de système d'exploitation par phases écrit en Blood.**<br>
  Une CLI et une couche de bibliothèque en espace utilisateur en Blood pur, ainsi qu'une image de noyau x86-64 amorçable avec processus en anneau 3, fork COW, un chargeur ELF64 statique, un VFS en mémoire et la mise en route SMP.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="Bannière bloodOS — noyau x86-64 amorçable, anneau 3, fork COW, ELF64 statique, mise en route SMP" width="100%">
</p>

## Langue

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <strong>Français</strong> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Me suivre sur X"></a>
</p>

> **État du projet : expérimental (`0.1.0`, aucune version étiquetée pour l'instant).** `main` contient la mise en route active du noyau et le cœur espace utilisateur de la phase 1. Le noyau démarre dans QEMU et réussit un test de démarrage scénarisé en CI, mais **ce n'est pas encore un système d'exploitation utilisable** : l'ordonnanceur n'a qu'une seule file sur le BSP, le stockage est volatil, le chargeur ELF ne gère que les images statiques `ET_EXEC` et les fautes du noyau provoquent un panic. Voir [Limites](#limites) et [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Sommaire

- [Vue d'ensemble](#vue-densemble)
- [Capacités actuelles](#capacités-actuelles)
- [Démarrage rapide](#démarrage-rapide)
- [Shell du noyau](#shell-du-noyau)
- [Référence CLI](#référence-cli)
- [Structure du dépôt](#structure-du-dépôt)
- [Tests et CI](#tests-et-ci)
- [Feuille de route](#feuille-de-route)
- [Limites](#limites)
- [Contribuer](#contribuer)
- [Licence](#licence)

## Vue d'ensemble

bloodOS est une tentative de construire un système d'exploitation en [Blood](https://github.com/anomalyco/blood) 0.0.30 tout en restant explicite sur ce que la chaîne d'outils peut ou ne peut pas exprimer. Le dépôt est organisé par phases, chacune avec un critère de sortie vérifiable :

1. **Socle espace utilisateur (`src/`)** — une CLI `bloodos` fonctionnelle, des modules de bibliothèque et 48 tests VM. Ce code est du Blood pur, sans dépendance externe et sans FFI.
2. **Cœur espace utilisateur et prototypes (`src/`)** — un VFS en mémoire, une table de processus, une couche de faits de l'hôte, un moteur shell/pipelines, plus des prototypes testables de structures de données inspirées du noyau (allocateur first-fit, tampon circulaire, ordonnanceur round-robin, table de dispatch des appels système).
3. **Mise en route d'un noyau amorçable (`boot/`, `kernel/`, `user/`)** — une vraie image de noyau x86-64 qui démarre sous QEMU via un ISO multiboot GRUB. La politique du noyau — shell série, dispatch des commandes, VFS en mémoire et décisions de threads — est en Blood. La frontière matérielle (stub de démarrage, tables de descripteurs, stubs d'exception/minuterie, changement de contexte et shim de runtime) est délibérément un minimum d'assembleur/C car Blood 0.0.30 n'a ni cible freestanding, ni assembleur inline, ni accès volatil à la mémoire brute.

Le projet sépare deux choses : la **CLI `bloodos` espace utilisateur** est un processus hôte normal et indique `kernel none` ; l'**image du noyau** est un artefact distinct construit depuis `kernel/` et `boot/`.

## Capacités actuelles

### Espace utilisateur (CLI `bloodos`)

- **Blood pur, zéro dépendance** — `blood pkg lock` indique zéro dépendance vérifiée ; pas de C, Rust, TypeScript, Node ni FFI dans `src/`.
- **14 modules de bibliothèque** couvrant chemins, analyse d'arguments, accès à l'environnement, opérations de fichiers, informations de processus, métadonnées de version, VFS en mémoire, tables de processus, faits de l'hôte, pipelines shell, allocateur, tampon circulaire, ordonnanceur et simulations de dispatch d'appels système.
- **48 tests VM** exécutés sur les couches déterministes en mémoire de Blood, plus une suite d'intégration shell.
- **Pipelines scénarisés** via `bloodos -c 'env | grep PATH | count'` ou `bloodos shell`.

### Noyau x86-64 amorçable

- **Démarrage et shell** — ISO multiboot GRUB → trampoline mode long 32→64 bits → entrée du noyau Blood ; shell série COM1 avec dispatch de commandes dans le noyau.
- **Minuterie et ordonnanceur préemptif** — PIT à 100 Hz sur le vecteur IDT 32 ; ordonnancement round-robin toutes les 5 ticks entre threads du noyau et processus en anneau 3.
- **Exceptions et isolation des fautes** — les vecteurs IDT 0–31 impriment vecteur, nom, code d'erreur et RIP (plus CR2 pour `#PF`) avant de s'arrêter ; les fautes en mode utilisateur tuent le processus fautif (`status 139`) et rendent la main au shell.
- **Processus en anneau 3** — tables de pages par processus avec mappings noyau réservés au superviseur, région utilisateur dédiée à `0x40000000`, changement de pile via TSS, emplacements utilisateur préemptibles et masques de capacités par processus (`console`, `vfs`, `ticks`) avec quotas fixes.
- **Appels système** — à la fois `int 0x80` et `syscall`/`sysret` (avec `swapgs` et état GS par CPU) : `write`, `exit`, `ticks`, `read`, `open` (y compris `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **`fork` copy-on-write** — tables de pages de 4 Kio sur un pool de 16 Mio avec comptage de références ; les écritures dans les pages partagées déclenchent un trap et copient ; tables de pages et pages sont récupérées à la sortie (`churn 30`).
- **Chargeur ELF64 statique** — `exec` charge les images `ET_EXEC` depuis le VFS hébergé avec `argc`, `argv` et `envp` ; `user/init.S` est assemblé en un vrai `init.elf` statique à la compilation.
- **VFS en mémoire et FDs utilisateur** — le VFS du shell Blood gère les répertoires (les parents sont validés à la création/écriture), applique un quota d'octets configurable (`vfs quota <bytes>`) et indique octets utilisés/capacité dans `vfs list` ; il publie les fichiers dans une table hébergée (12 fichiers × 8 Kio) où opèrent `open`/`read`/`write`/`readdir`/`unlink` utilisateur, et `vfs read`/`vfs list` du shell voient les fichiers créés par l'utilisateur.
- **Mise en route SMP** — analyse ACPI MADT, activation x2APIC, démarrage des AP via INIT-SIPI-SIPI avec `boot/ap_trampoline.S`, état par CPU et IPI de TLB shootdown (vecteur `0x81`) ; des spinlocks protègent le pool de pages, le pool de tables de pages et la table VFS hébergée. Les AP exécutent leurs propres minuteries LAPIC et tiennent des compteurs de ticks par CPU indépendants, mais la file d'ordonnancement reste sur le BSP.
- **Démarrage vérifié en CI** — le workflow `Kernel` compile le noyau et l'ISO, le démarre dans QEMU avec `-smp 2` et vérifie la session scénarisée (démos anneau 3, fork/exec/ELF, COW, surface FD, aller-retour VFS, churn, SMP en ligne/IPI, chemin de panic).

### État en un coup d'œil

| | |
|---|---|
| Version | `0.1.0` (expérimental ; aucune version étiquetée) |
| CLI espace utilisateur | Blood pur 0.0.30, zéro dépendance, 48 tests VM |
| Image du noyau | `kernel.elf` x86-64 amorçable / ISO GRUB ; noyau Blood + frontière de démarrage minimale |
| CI du noyau | Check, lint, build, ISO, démarrage QEMU scénarisé (`-smp 2`) |
| Licence | MIT (code original uniquement — voir [Licence](#licence)) |

## Démarrage rapide

### Prérequis

- **Blood 0.0.30** (épinglé dans `package.blood` et `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) pour l'édition de liens native et l'assemblage du noyau
- **Pour l'image du noyau :** QEMU (`qemu-system-x86_64`) et, pour l'ISO, `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Installer Blood 0.0.30 :

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.30/tools/install/install.sh
sh /tmp/install.sh --version 0.0.30
export PATH="$HOME/.blood/bin:$PATH"
```

### Compiler et exécuter la CLI espace utilisateur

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

`bloodos info` indique l'étape de build et précise explicitement que la CLI espace utilisateur n'est pas un noyau :

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.30
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Compiler et démarrer le noyau

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Sortie série initiale attendue :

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

`scripts/run-qemu.sh` exécute une session scénarisée et échoue si tous les marqueurs attendus n'apparaissent pas (vérifications hello/faute/capacités en anneau 3, fork, exec, chargeur ELF, `syscall`/`sysret`, waitpid, opérations FD, fork COW, VFS bidirectionnel, churn, SMP en ligne/IPI, panic du noyau).

## Shell du noyau

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="Shell du noyau bloodOS dans QEMU : sortie de help et invite bloodOS> sur COM1" width="100%">
</p>

<p align="center">
  <sub>Console série QEMU — sortie de <code>help</code> et invite <code>bloodOS&gt;</code> sur COM1.</sub>
</p>

Le shell du noyau lit des lignes depuis COM1. Exécutez `help` pour la liste complète des commandes.

| Commande | Description |
|---|---|
| `help` | Imprime la liste des commandes du shell. |
| `status` | État de démarrage du noyau, minuterie, ordonnanceur, CPU, mode utilisateur et résumé du VFS. |
| `ticks` | Imprime le compteur de ticks de la minuterie PIT. |
| `ps` | Imprime la table des threads : index, PID, type, état, ticks, compteur de travail, code de sortie, capacités, nom. |
| `spawn` / `kill N` | Lance un thread de travail du noyau / tue le thread d'index `N`. |
| `cpus` | État en ligne par CPU, ticks de la minuterie du BSP, boucles inactives des AP et compteurs d'IPI de TLB shootdown. |
| `ls` | Liste le VFS en mémoire. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Crée des répertoires, écrit/lit des fichiers, liste le VFS en mémoire et plafonne les octets stockés. |
| `run N` | Lance le programme utilisateur `N` dans son propre espace d'adressage (voir ci-dessous). |
| `churn N` | Crée et récolte `N` processus pour solliciter la récupération des tables de pages. |
| `echo X` | Imprime `X`. |
| `panic` | Déclenche `#UD` et le chemin de panic du noyau (utilisé par le test de démarrage). |
| `halt` | Arrête le noyau via le périphérique debug-exit de QEMU. |

### Programmes de démonstration `run N`

| N | Démo | Ce qu'elle exerce |
|---|---|---|
| 0 | `hello` | Entrée en anneau 3, appel `write`, `exit`. |
| 1 | `fault` | Opcode invalide en anneau 3 → `USERFAULT`, processus tué, le shell survit. |
| 2 | `spin` | Deux processus préemptibles en anneau 3 accumulent des ticks de minuterie. |
| 3 | `file` | `open`/`read` sur des fichiers intégrés et publiés dans le VFS. |
| 4 | `nocap` | Le masque de capacités refuse `open`. |
| 5 | `peek` | Une lecture utilisateur de mémoire noyau réservée au superviseur échoue (`CR2=0x100000`). |
| 6 | `read0` | Une lecture console non bloquante renvoie 0 octet. |
| 7 | `fork` | Fork avec branches parent/enfant séparées. |
| 8 | `exec` | `exec` remplace l'image du processus par un blob intégré. |
| 9 | `syscall`/`sysret` | Chemin d'instruction `syscall` avec état GS par CPU. |
| 10 | `waitfork` | Le parent se bloque dans `wait` et récolte le code de sortie de l'enfant. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` sur le VFS hébergé. |
| 12 | `loader` | `init.elf` ELF64 statique chargé avec `argv`/`envp`. |
| 13 | `cow` | `fork` copy-on-write : l'enfant voit `C`, le parent voit toujours `A`. |

## Référence CLI

`bloodos <commande> [args...]` s'exécute comme un processus normal sur l'hôte.

| Commande | Description |
|---|---|
| `bloodos version` | Imprime `bloodOS <version> (<stage>)`. |
| `bloodos info` | Résumé du processus : version, étape, chaîne d'outils, cwd, nombres argv/env, heure Unix, `kernel none`. |
| `bloodos env [name]` | Liste l'environnement en lignes `NAME=value`, ou imprime une variable (échoue avec `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Joint des segments de chemin sans séparateurs doublés. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Décomposition de chemin. |
| `bloodos path normalize <value>` | Réduit `.`, `..` et séparateurs répétés ; s'arrête à la racine. |
| `bloodos stat <path>` | Imprime `size <n> bytes (<human>)` ou `missing: <path>`. |
| `bloodos ls [path]` | Liste un répertoire, en marquant les répertoires par `/`. |
| `bloodos cat <path>` | Imprime un fichier. |
| `bloodos wc <path>` | Imprime `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Faits de l'hôte : OS, cwd, home, shell, tmpdir, nombre d'env, entrées PATH, heure Unix, `kernel none`. |
| `bloodos vfs demo` | Démo du VFS en mémoire : écrire, lire, lister, supprimer. |
| `bloodos proc demo` | Démo de la table de processus : créer, état, sortie, récolter. |
| `bloodos alloc-sim` | Démo de l'allocateur first-fit : découper, libérer, réutiliser, fusionner. |
| `bloodos sched-sim [quantum] [work...]` | Simulation de l'ordonnanceur round-robin (quantum par défaut 2, charges `7 4 5`). |
| `bloodos syscall-sim` | Simulation de dispatch d'appels système avec numéros Linux x86-64 et formes d'errno. |
| `bloodos ring-sim` | Démo de tampon circulaire à capacité fixe : remplir, écraser, consulter, vider. |
| `bloodos shell [script]` | Exécute des lignes de script avec pipelines `\|` ; lit stdin sans script. |
| `bloodos grep <needle>` | Filtre les lignes d'entrée canalisées contenant `<needle>`. |
| `bloodos count` | Compte les lignes d'entrée canalisées. |
| `bloodos help` | Imprime usage, options et exemples. |

**Options globales**

| Option | Signification |
|---|---|
| `-h`, `--help` | Afficher l'aide. |
| `-V`, `--version` | Afficher la version. |
| `-o`, `--output <file>` | Écrire la sortie de la commande dans un fichier au lieu de stdout. |
| `-c`, `--command <script>` | Exécuter des lignes de script shell avec pipelines, p. ex. `bloodos -c 'env \| grep PATH \| count'`. |

> **Remarque :** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` et `proc demo` sont des prototypes/simulations espace utilisateur sur mémoire ordinaire. Le vrai ordonnanceur, l'allocateur et le VFS sont ceux de l'image de noyau amorçable.

## Structure du dépôt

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

## Tests et CI

**Espace utilisateur**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

Le workflow Linux (`.github/workflows/linux.yml`) exécute tout ce qui précède, compile le binaire natif `bloodos` et lance la suite d'intégration sur `ubuntu-latest`.

**Noyau**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

Le workflow du noyau (`.github/workflows/kernel.yml`) vérifie et linte le paquet du noyau, compile `kernel.elf` et `bloodos.iso`, puis démarre l'ISO dans QEMU avec `-smp 2`. Le script de démarrage vérifie la sortie anneau 3, le refus de capacité, la récupération des fautes utilisateur, fork/exec, `syscall`/`sysret`, `wait`, la surface FD, le chargement ELF64 avec `argv`/`envp`, l'isolation COW, la visibilité bidirectionnelle du VFS, la récupération des tables de pages (`churn 30`), les deux CPU en ligne avec IPI de TLB shootdown des AP et le chemin final de panic `#UD`.

## Feuille de route

| Phase | Objectif | État |
|---|---|---|
| 0 | Utilitaires espace utilisateur et couche de bibliothèque | Version de base `0.1.0` ; CLI Blood pur et modules centraux |
| 1 | Cœur espace utilisateur et prototypes proches du noyau | VFS, table de processus, faits de l'hôte, pipelines shell, simulations allocateur/ring/ordonnanceur/appels système |
| Mise en route du noyau | Noyau x86-64 amorçable avec processus, mémoire et bases SMP | **Sur `main` (non publié) :** anneau 3, appels système, fork COW, ELF64 statique, VFS hébergé, récupération de pages, démarrage des AP et IPI de TLB shootdown |
| Compatibilité ABI Linux | Exécuter des binaires Linux statiques non modifiés | Non commencé ; des lacunes subsistent dans la surface d'appels système et le chargeur |

Les phases complètes, critères de sortie et blocages sont dans [docs/ROADMAP.md](../../docs/ROADMAP.md). Les priorités actuelles sont des files d'exécution par CPU alimentées par minuteries LAPIC, un VFS/stockage plus riche, le support ELF dynamique et des quotas/comptabilité renforcés.

## Limites

**Lacunes de la chaîne d'outils (Blood 0.0.30)**

- Pas de cible freestanding/bare-metal ; Blood cible les plateformes hôtes et lie un runtime.
- Pas d'assembleur inline ni d'intrinsèques privilégiées pour tables de descripteurs, traps, tables de pages ou entrée `syscall`.
- Pas de modèle mémoire brute volatile/unsafe pour MMIO, tables de pages ou structures de descripteurs.
- Pas de mode runtime sans allocation ; les structures du noyau utilisent donc des pools de taille fixe.
- Pas d'ABI d'appels système brute ni de contrôle personnalisé de l'entrée/du layout de l'éditeur de liens.

Ces lacunes expliquent pourquoi le noyau utilise une frontière matérielle minimale en assembleur/C (`boot/`) avec une liste explicite de symboles FFI dans `kernel/package.blood` ; Blood reste la couche de politique du noyau.

**Limites actuelles du noyau**

- **SMP :** les AP sont en ligne, reçoivent leurs propres ticks de minuterie LAPIC et traitent les IPI de TLB shootdown, mais la file d'exécution et l'ordonnanceur restent sur le BSP ; aucun travail utilisateur ne tourne sur les AP et les files d'exécution par CPU ne sont pas encore implémentées.
- **ELF :** uniquement `ET_EXEC` statique x86-64 — pas de `PT_INTERP`, d'édition de liens dynamique, de relocations ni d'ASLR ; `argv`/`envp` sont limités à 4 entrées × 32 octets.
- **Stockage et VFS :** mémoire volatile uniquement — pas de pilote de bloc ni de système de fichiers persistant. Le VFS du shell contient 8 entrées avec chemins conscients des répertoires, quota d'octets et comptabilité ; la table hébergée des fichiers utilisateur est plate (sans répertoires) et fixée à 12 × 8 Kio.
- **Mémoire et quotas :** pools fixes (emplacements, régions, FDs, pages de tables) avec masques de capacités basiques et quota d'octets du VFS du shell ; pas de comptabilité par processus, de pagination à la demande ni de signaux.
- **Fautes :** les fautes utilisateur tuent le processus ; les fautes du noyau provoquent un panic et l'arrêt.
- **Tas du noyau :** le tas de Blood n'est pas utilisable dans le noyau ; les structures du noyau utilisent des pools statiques.
- **ABI Linux :** non implémentée. Le noyau utilise ses propres numéros d'appel système 1–12 ; `syscallsim` ne fait que simuler une table de dispatch à numérotation Linux.

Le registre complet des lacunes est dans [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) et [docs/BUGS.md](../../docs/BUGS.md).

## Contribuer

Les issues et pull requests sont bienvenues. Avant d'ouvrir une PR :

1. Exécutez les portes espace utilisateur (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Pour les changements de noyau, exécutez le check/lint du noyau et le test de démarrage QEMU, ou confirmez que le workflow `Kernel` passe.
3. Gardez les affirmations liées au code et aux tests ; si Blood 0.0.30 ne peut pas exprimer quelque chose, documentez-le dans [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) plutôt que de le contourner avec du code copié ou emprunté.
4. N'ajoutez pas de code copié du noyau Linux ou d'autres projets ; Linux n'est étudié que comme référence en lecture seule pour la forme des interfaces.

## Licence

MIT pour le code original de ce dépôt — voir [LICENSE](../../LICENSE). Le noyau Linux est étudié comme référence en lecture seule sur la façon dont une couche d'appels système est façonnée ; aucun code source du noyau n'est copié, porté ou redistribué ici, et la licence du noyau Linux ne s'étend pas à ce code.
