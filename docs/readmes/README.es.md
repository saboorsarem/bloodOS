<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — un proyecto de sistema operativo x86-64 por fases en Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Licencia: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **Un proyecto de sistema operativo por fases escrito en Blood.**<br>
  Una CLI y capa de biblioteca de espacio de usuario en Blood puro, además de una imagen de kernel x86-64 arrancable con procesos en anillo 3, fork COW, un cargador ELF64 estático, un VFS en memoria y puesta en marcha SMP.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="Portada de bloodOS — kernel x86-64 arrancable, anillo 3, fork COW, ELF64 estático, puesta en marcha SMP" width="100%">
</p>

## Idioma

<a href="../../README.md">English</a> · <strong>Español</strong> · <a href="README.pt.md">Português</a> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Sígueme en X"></a>
</p>

> **Estado del proyecto: experimental (`0.1.0`, aún sin versión etiquetada).** `main` contiene la puesta en marcha activa del kernel y el núcleo de espacio de usuario de la Fase 1. El kernel arranca en QEMU y supera una prueba de arranque guionizada en CI, pero **aún no es un sistema operativo utilizable**: el planificador ejecuta una sola cola en el BSP, el almacenamiento es volátil, el cargador ELF solo admite imágenes estáticas `ET_EXEC` y los fallos del kernel entran en pánico. Véase [Limitaciones](#limitaciones) y [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Contenido

- [Descripción general](#descripción-general)
- [Capacidades actuales](#capacidades-actuales)
- [Inicio rápido](#inicio-rápido)
- [Shell del kernel](#shell-del-kernel)
- [Referencia de la CLI](#referencia-de-la-cli)
- [Estructura del repositorio](#estructura-del-repositorio)
- [Pruebas y CI](#pruebas-y-ci)
- [Hoja de ruta](#hoja-de-ruta)
- [Limitaciones](#limitaciones)
- [Contribuir](#contribuir)
- [Licencia](#licencia)

## Descripción general

bloodOS es un intento de construir un sistema operativo en [Blood](https://github.com/anomalyco/blood) 0.0.29 siendo explícito sobre lo que el conjunto de herramientas puede y no puede expresar. El repositorio está organizado en fases, cada una con un criterio de salida comprobable:

1. **Base de espacio de usuario (`src/`)** — una CLI `bloodos` funcional, módulos de biblioteca y 48 pruebas de VM. Este código es Blood puro, no tiene dependencias externas y no usa FFI.
2. **Núcleo de espacio de usuario y prototipos (`src/`)** — un VFS en memoria, tabla de procesos, capa de hechos del host, motor de shell/tuberías, además de prototipos comprobables de estructuras de datos con forma de kernel (asignador first-fit, búfer circular, planificador round-robin, tabla de despacho de llamadas al sistema).
3. **Puesta en marcha de un kernel arrancable (`boot/`, `kernel/`, `user/`)** — una imagen de kernel x86-64 real que arranca bajo QEMU mediante un ISO multiboot de GRUB. La política del kernel — shell serie, despacho de comandos, VFS en memoria y decisiones de hilos — es Blood. La frontera de hardware (stub de arranque, tablas de descriptores, stubs de excepciones/temporizador, cambio de contexto y shim de runtime) es deliberadamente un poco de ensamblador/C porque Blood 0.0.29 no tiene objetivo freestanding, ensamblador en línea ni acceso volátil a memoria cruda.

El proyecto mantiene dos cosas separadas: la **CLI `bloodos` de espacio de usuario** es un proceso normal del host e informa `kernel none`; la **imagen del kernel** es un artefacto separado construido desde `kernel/` y `boot/`.

## Capacidades actuales

### Espacio de usuario (CLI `bloodos`)

- **Blood puro, cero dependencias** — `blood pkg lock` informa cero dependencias verificadas; no hay C, Rust, TypeScript, Node ni FFI en `src/`.
- **14 módulos de biblioteca** que cubren rutas, análisis de argumentos, acceso al entorno, operaciones de archivos, información de procesos, metadatos de versión, VFS en memoria, tablas de procesos, hechos del host, tuberías de shell, asignador, búfer circular, planificador y simulaciones de despacho de llamadas al sistema.
- **48 pruebas de VM** ejecutadas contra las capas deterministas en memoria de Blood, además de una suite de integración de shell.
- **Tuberías con scripts** mediante `bloodos -c 'env | grep PATH | count'` o `bloodos shell`.

### Kernel x86-64 arrancable

- **Arranque y shell** — ISO multiboot de GRUB → trampolín de modo largo 32→64 bits → entrada del kernel en Blood; shell serie COM1 con despacho de comandos dentro del kernel.
- **Temporizador y planificador apropiativo** — PIT a 100 Hz en el vector 32 de la IDT; planificación round-robin cada 5 ticks entre hilos del kernel y procesos en anillo 3.
- **Excepciones y aislamiento de fallos** — los vectores 0–31 de la IDT imprimen vector, nombre, código de error y RIP (además de CR2 para `#PF`) antes de detenerse; los fallos en modo usuario matan el proceso infractor (`status 139`) y devuelven el control al shell.
- **Procesos en anillo 3** — tablas de páginas por proceso con mapeos de kernel solo para supervisor, una región de usuario dedicada en `0x40000000`, cambio de pila por TSS, ranuras de usuario apropiativas y máscaras de capacidades por proceso (`console`, `vfs`, `ticks`) con cuotas fijas.
- **Llamadas al sistema** — tanto `int 0x80` como `syscall`/`sysret` (con `swapgs` y estado GS por CPU): `write`, `exit`, `ticks`, `read`, `open` (incluido `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **`fork` con copia al escribir** — tablas de páginas de 4 KiB sobre un pool de 16 MiB con conteo de referencias; las escrituras en páginas compartidas provocan una trampa y copian; las tablas de páginas y las páginas se recuperan al salir (`churn 30`).
- **Cargador ELF64 estático** — `exec` carga imágenes `ET_EXEC` desde el VFS alojado con `argc`, `argv` y `envp`; `user/init.S` se ensambla en un `init.elf` estático real en tiempo de compilación.
- **VFS en memoria y descriptores de usuario** — el VFS del shell en Blood conoce directorios (los padres se validan al crear/escribir), aplica una cuota de bytes configurable (`vfs quota <bytes>`) e informa bytes usados/capacidad en `vfs list`; publica archivos en una tabla alojada (12 archivos × 8 KiB) donde operan `open`/`read`/`write`/`readdir`/`unlink` del usuario, y `vfs read`/`vfs list` del shell ven los archivos creados por el usuario.
- **Puesta en marcha SMP** — análisis de ACPI MADT, habilitación de x2APIC, arranque de AP mediante INIT-SIPI-SIPI con `boot/ap_trampoline.S`, estado por CPU e IPIs de invalidación de TLB (vector `0x81`); spinlocks protegen el pool de páginas, el pool de tablas de páginas y la tabla VFS alojada. Los AP ejecutan sus propios temporizadores LAPIC y mantienen contadores de ticks por CPU independientes, pero la cola del planificador sigue en el BSP.
- **Arranque verificado en CI** — el flujo de trabajo `Kernel` compila el kernel y el ISO, lo arranca en QEMU con `-smp 2` y verifica la sesión guionizada (demos en anillo 3, fork/exec/ELF, COW, superficie de FD, ida y vuelta del VFS, churn, SMP en línea/IPIs, ruta de pánico).

### Estado de un vistazo

| | |
|---|---|
| Versión | `0.1.0` (experimental; aún sin versión etiquetada) |
| CLI de espacio de usuario | Blood puro 0.0.29, cero dependencias, 48 pruebas de VM |
| Imagen del kernel | `kernel.elf` x86-64 arrancable / ISO de GRUB; kernel en Blood + frontera de arranque mínima |
| CI del kernel | Check, lint, compilación, ISO, arranque guionizado en QEMU (`-smp 2`) |
| Licencia | MIT (solo código original — véase [Licencia](#licencia)) |

## Inicio rápido

### Requisitos previos

- **Blood 0.0.29** (fijado en `package.blood` y `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) para enlazado nativo y ensamblado del kernel
- **Para la imagen del kernel:** QEMU (`qemu-system-x86_64`) y, para el ISO, `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Instalar Blood 0.0.29:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### Compilar y ejecutar la CLI de espacio de usuario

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

`bloodos info` informa la etapa de compilación y declara explícitamente que la CLI de espacio de usuario no es un kernel:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Compilar y arrancar el kernel

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Salida serie inicial esperada:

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

`scripts/run-qemu.sh` ejecuta una sesión guionizada y falla si no aparecen todas las marcas esperadas (comprobaciones de hola/fallo/capacidades en anillo 3, fork, exec, cargador ELF, `syscall`/`sysret`, waitpid, operaciones de FD, fork COW, VFS bidireccional, churn, SMP en línea/IPIs, pánico del kernel).

## Shell del kernel

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="Shell del kernel de bloodOS en QEMU: salida de help y el indicador bloodOS> en COM1" width="100%">
</p>

<p align="center">
  <sub>Consola serie de QEMU — salida de <code>help</code> y el indicador <code>bloodOS&gt;</code> en COM1.</sub>
</p>

El shell del kernel lee líneas de COM1. Ejecute `help` para ver la lista completa de comandos.

| Comando | Descripción |
|---|---|
| `help` | Imprime la lista de comandos del shell. |
| `status` | Estado de arranque del kernel, temporizador, planificador, CPU, modo usuario y resumen del VFS. |
| `ticks` | Imprime el contador de ticks del temporizador PIT. |
| `ps` | Imprime la tabla de hilos: índice, PID, tipo, estado, ticks, contador de trabajo, código de salida, capacidades y nombre. |
| `spawn` / `kill N` | Inicia un hilo de trabajo del kernel / mata el hilo con índice `N`. |
| `cpus` | Estado en línea por CPU, ticks del temporizador del BSP, bucles inactivos de los AP y contadores de IPI de invalidación de TLB. |
| `ls` | Lista el VFS en memoria. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Crea directorios, escribe/lee archivos, lista el VFS en memoria y limita los bytes almacenados. |
| `run N` | Inicia el programa de usuario `N` en su propio espacio de direcciones (véase abajo). |
| `churn N` | Crea y recolecta `N` procesos para ejercitar la recuperación de tablas de páginas. |
| `echo X` | Imprime `X`. |
| `panic` | Provoca `#UD` y la ruta de pánico del kernel (usada por la prueba de arranque). |
| `halt` | Detiene el kernel mediante el dispositivo debug-exit de QEMU. |

### Programas de demostración `run N`

| N | Demo | Qué ejercita |
|---|---|---|
| 0 | `hello` | Entrada en anillo 3, llamada `write`, `exit`. |
| 1 | `fault` | Opcode inválido en anillo 3 → `USERFAULT`, proceso eliminado, el shell sobrevive. |
| 2 | `spin` | Dos procesos apropiativos en anillo 3 acumulan ticks del temporizador. |
| 3 | `file` | `open`/`read` en archivos integrados y publicados en el VFS. |
| 4 | `nocap` | La máscara de capacidades deniega `open`. |
| 5 | `peek` | La lectura de usuario de memoria del kernel solo para supervisor falla (`CR2=0x100000`). |
| 6 | `read0` | La lectura no bloqueante de consola devuelve 0 bytes. |
| 7 | `fork` | Fork con ramas separadas para padre e hijo. |
| 8 | `exec` | `exec` reemplaza la imagen del proceso con un blob integrado. |
| 9 | `syscall`/`sysret` | Ruta de la instrucción `syscall` con estado GS por CPU. |
| 10 | `waitfork` | El padre se bloquea en `wait` y recolecta el estado de salida del hijo. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` en el VFS alojado. |
| 12 | `loader` | `init.elf` ELF64 estático cargado con `argv`/`envp`. |
| 13 | `cow` | `fork` con copia al escribir: el hijo ve `C`, el padre sigue viendo `A`. |

## Referencia de la CLI

`bloodos <comando> [args...]` se ejecuta como un proceso normal en el host.

| Comando | Descripción |
|---|---|
| `bloodos version` | Imprime `bloodOS <version> (<stage>)`. |
| `bloodos info` | Resumen del proceso: versión, etapa, conjunto de herramientas, cwd, recuentos de argv/env, hora Unix, `kernel none`. |
| `bloodos env [name]` | Lista el entorno como líneas `NAME=value`, o imprime una variable (falla con `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Une segmentos de ruta sin separadores duplicados. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Descomposición de rutas. |
| `bloodos path normalize <value>` | Colapsa `.`, `..` y separadores repetidos; se detiene en la raíz. |
| `bloodos stat <path>` | Imprime `size <n> bytes (<human>)` o `missing: <path>`. |
| `bloodos ls [path]` | Lista un directorio, marcando los directorios con `/`. |
| `bloodos cat <path>` | Imprime un archivo. |
| `bloodos wc <path>` | Imprime `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Hechos del host: OS, cwd, home, shell, tmpdir, recuento de env, entradas de PATH, hora Unix, `kernel none`. |
| `bloodos vfs demo` | Demo del VFS en memoria: escribir, leer, listar, eliminar. |
| `bloodos proc demo` | Demo de la tabla de procesos: crear, estado, salida, recolectar. |
| `bloodos alloc-sim` | Demo del asignador first-fit: dividir, liberar, reutilizar, fusionar. |
| `bloodos sched-sim [quantum] [work...]` | Simulación del planificador round-robin (quantum predeterminado 2, cargas `7 4 5`). |
| `bloodos syscall-sim` | Simulación de despacho de llamadas al sistema con números de Linux x86-64 y formas de errno. |
| `bloodos ring-sim` | Demo de búfer circular de capacidad fija: llenar, sobrescribir, asomar, drenar. |
| `bloodos shell [script]` | Ejecuta líneas de script con tuberías `\|`; lee stdin si no se da script. |
| `bloodos grep <needle>` | Filtra líneas de entrada canalizadas que contienen `<needle>`. |
| `bloodos count` | Cuenta líneas de entrada canalizadas. |
| `bloodos help` | Imprime uso, opciones y ejemplos. |

**Opciones globales**

| Opción | Significado |
|---|---|
| `-h`, `--help` | Mostrar ayuda. |
| `-V`, `--version` | Mostrar versión. |
| `-o`, `--output <file>` | Escribir la salida del comando en un archivo en lugar de stdout. |
| `-c`, `--command <script>` | Ejecutar líneas de script de shell con tuberías, p. ej. `bloodos -c 'env \| grep PATH \| count'`. |

> **Nota:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` y `proc demo` son prototipos/simulaciones de espacio de usuario sobre memoria ordinaria. El planificador, el asignador y el VFS reales son los que están dentro de la imagen arrancable del kernel.

## Estructura del repositorio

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

## Pruebas y CI

**Espacio de usuario**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

El flujo de trabajo de Linux (`.github/workflows/linux.yml`) ejecuta todo lo anterior, compila el binario nativo `bloodos` y ejecuta la suite de integración en `ubuntu-latest`.

**Kernel**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

El flujo de trabajo del kernel (`.github/workflows/kernel.yml`) comprueba y pasa lint al paquete del kernel, compila `kernel.elf` y `bloodos.iso`, y luego arranca el ISO en QEMU con `-smp 2`. El script de arranque verifica la salida en anillo 3, la denegación de capacidades, la recuperación de fallos de usuario, fork/exec, `syscall`/`sysret`, `wait`, la superficie de FD, la carga de ELF64 con `argv`/`envp`, el aislamiento COW, la visibilidad bidireccional del VFS, la recuperación de tablas de páginas (`churn 30`), ambas CPU en línea con IPIs de invalidación de TLB de los AP y la ruta final de pánico `#UD`.

## Hoja de ruta

| Fase | Objetivo | Estado |
|---|---|---|
| 0 | Utilidades de espacio de usuario y capa de biblioteca | Versión base `0.1.0`; CLI en Blood puro y módulos centrales |
| 1 | Núcleo de espacio de usuario y prototipos adyacentes al kernel | VFS, tabla de procesos, hechos del host, tuberías de shell, simulaciones de asignador/ring/planificador/llamadas al sistema |
| Puesta en marcha del kernel | Kernel x86-64 arrancable con procesos, memoria y bases SMP | **En `main` (sin publicar):** anillo 3, llamadas al sistema, fork COW, ELF64 estático, VFS alojado, recuperación de páginas, arranque de AP e IPIs de invalidación de TLB |
| Compatibilidad con la ABI de Linux | Ejecutar binarios estáticos de Linux sin modificar | No iniciado; quedan brechas en la superficie de llamadas al sistema y el cargador |

Las fases completas, los criterios de salida y los bloqueos están en [docs/ROADMAP.md](../../docs/ROADMAP.md). Las prioridades actuales son colas de ejecución por CPU alimentadas por temporizadores LAPIC, un VFS/almacenamiento más rico, soporte ELF dinámico y cuotas/contabilidad más sólidas.

## Limitaciones

**Brechas del conjunto de herramientas (Blood 0.0.29)**

- Sin objetivo freestanding/bare-metal; Blood apunta a plataformas host y enlaza un runtime.
- Sin ensamblador en línea ni intrínsecos privilegiados para tablas de descriptores, trampas, tablas de páginas o entrada de `syscall`.
- Sin modelo de memoria cruda volátil/insegura para MMIO, tablas de páginas o estructuras de descriptores.
- Sin modo de runtime sin asignación; por ello las estructuras de datos del kernel usan pools de tamaño fijo.
- Sin ABI de llamadas al sistema cruda ni control personalizado de entrada/diseño del enlazador.

Estas brechas son la razón por la que el kernel usa una frontera de hardware mínima en ensamblador/C (`boot/`) con una lista explícita de símbolos FFI en `kernel/package.blood`; Blood sigue siendo la capa de política del kernel.

**Límites actuales del kernel**

- **SMP:** los AP están en línea, reciben sus propios ticks del temporizador LAPIC y atienden IPIs de invalidación de TLB, pero la cola de ejecución y el planificador siguen siendo solo del BSP; ningún trabajo de usuario se ejecuta en los AP y aún no hay colas de ejecución por CPU.
- **ELF:** solo `ET_EXEC` estático x86-64 — sin `PT_INTERP`, enlazado dinámico, reubicaciones ni ASLR; `argv`/`envp` están limitados a 4 entradas × 32 bytes.
- **Almacenamiento y VFS:** solo memoria volátil — sin controlador de bloques ni sistema de archivos persistente. El VFS del shell tiene 8 entradas con rutas que conocen directorios, cuota de bytes y contabilidad de bytes; la tabla alojada de archivos de usuario es plana (sin directorios) y fija en 12 × 8 KiB.
- **Memoria y cuotas:** pools fijos (ranuras, regiones, FD, páginas de tablas) con máscaras de capacidades básicas y una cuota de bytes del VFS del shell; sin contabilidad de bytes por proceso, paginación bajo demanda ni señales.
- **Fallos:** los fallos de usuario matan el proceso; los fallos del kernel entran en pánico y se detienen.
- **Heap del kernel:** el heap de Blood no es utilizable dentro del kernel; las estructuras del kernel usan pools estáticos.
- **ABI de Linux:** no implementada. El kernel usa sus propios números de llamada al sistema 1–12; `syscallsim` solo simula una tabla de despacho con numeración de Linux.

El registro completo de brechas está en [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) y [docs/BUGS.md](../../docs/BUGS.md).

## Contribuir

Se aceptan issues y pull requests. Antes de abrir un PR:

1. Ejecute las compuertas de espacio de usuario (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Para cambios en el kernel, ejecute el check/lint del kernel y la prueba de arranque en QEMU, o confirme que el flujo de trabajo `Kernel` pasa.
3. Mantenga las afirmaciones ligadas al código y las pruebas; si Blood 0.0.29 no puede expresar algo, documéntelo en [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) en lugar de sortearlo con código copiado o prestado.
4. No añada código copiado del kernel de Linux ni de otros proyectos; Linux se estudia solo como referencia de solo lectura para la forma de las interfaces.

## Licencia

MIT para el código original de este repositorio — véase [LICENSE](../../LICENSE). El kernel de Linux se estudia como referencia de solo lectura sobre cómo se moldea una capa de llamadas al sistema; aquí no se copia, porta ni redistribuye código fuente del kernel, y la licencia del kernel de Linux no se extiende a este código.
