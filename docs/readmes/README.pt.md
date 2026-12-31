<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../../assets/logo-dark.svg">
    <source media="(prefers-color-scheme: light)" srcset="../../assets/logo-light.svg">
    <img src="../../assets/logo-dark.svg" alt="bloodOS — um projeto de sistema operacional x86-64 em fases escrito em Blood" width="560">
  </picture>
</p>

<p align="center">
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/linux.yml/badge.svg" alt="Linux CI"></a>
  <a href="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml"><img src="https://github.com/saboorsarem/bloodOS/actions/workflows/kernel.yml/badge.svg" alt="Kernel CI"></a>
  <a href="../../LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="Licença: MIT"></a>
  <a href="https://github.com/anomalyco/blood"><img src="https://img.shields.io/badge/Blood-0.0.29-e11d3a" alt="Blood 0.0.29"></a>
</p>

<p align="center">
  **Um projeto de sistema operacional em fases escrito em Blood.**<br>
  Uma CLI e camada de biblioteca em espaço de usuário em Blood puro, além de uma imagem de kernel x86-64 inicializável com processos em ring 3, fork COW, um carregador ELF64 estático, um VFS em memória e inicialização SMP.
</p>

<p align="center">
  <img src="../../assets/cover.svg" alt="Capa do bloodOS — kernel x86-64 inicializável, ring 3, fork COW, ELF64 estático, inicialização SMP" width="100%">
</p>

## Idioma

<a href="../../README.md">English</a> · <a href="README.es.md">Español</a> · <strong>Português</strong> · <a href="README.de.md">Deutsch</a> · <a href="README.fr.md">Français</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a> · <a href="README.ko.md">한국어</a> · <a href="README.ja.md">日本語</a> · <a href="README.ar.md">العربية</a> · <a href="README.ru.md">Русский</a> · <a href="README.it.md">Italiano</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a> · <a href="README.cs.md">Čeština</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.ms.md">Bahasa Melayu</a> · <a href="README.th.md">ไทย</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.he.md">עברית</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.hu.md">Magyar</a> · <a href="README.prs.md">دری</a>

<p align="center">
  <a href="https://x.com/saborsarem"><img src="../../assets/badges/x-follow-us.svg" alt="Siga-me no X"></a>
</p>

> **Status do projeto: experimental (`0.1.0`, ainda sem versão marcada).** `main` contém a inicialização ativa do kernel e o núcleo de espaço de usuário da Fase 1. O kernel inicializa no QEMU e passa em um teste de boot roteirizado na CI, mas **ainda não é um sistema operacional utilizável**: o escalonador executa uma única fila no BSP, o armazenamento é volátil, o carregador ELF só aceita imagens estáticas `ET_EXEC` e falhas do kernel entram em pânico. Veja [Limitações](#limitações) e [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md).

## Conteúdo

- [Visão geral](#visão-geral)
- [Capacidades atuais](#capacidades-atuais)
- [Início rápido](#início-rápido)
- [Shell do kernel](#shell-do-kernel)
- [Referência da CLI](#referência-da-cli)
- [Estrutura do repositório](#estrutura-do-repositório)
- [Testes e CI](#testes-e-ci)
- [Roteiro](#roteiro)
- [Limitações](#limitações)
- [Contribuindo](#contribuindo)
- [Licença](#licença)

## Visão geral

O bloodOS é uma tentativa de construir um sistema operacional em [Blood](https://github.com/anomalyco/blood) 0.0.29 sendo explícito sobre o que o conjunto de ferramentas pode e não pode expressar. O repositório é organizado em fases, cada uma com um critério de saída verificável:

1. **Base de espaço de usuário (`src/`)** — uma CLI `bloodos` funcional, módulos de biblioteca e 48 testes de VM. Esse código é Blood puro, não tem dependências externas e não usa FFI.
2. **Núcleo de espaço de usuário e protótipos (`src/`)** — um VFS em memória, tabela de processos, camada de fatos do host, mecanismo de shell/pipelines, além de protótipos testáveis de estruturas de dados no formato do kernel (alocador first-fit, buffer circular, escalonador round-robin, tabela de despacho de chamadas de sistema).
3. **Inicialização de um kernel inicializável (`boot/`, `kernel/`, `user/`)** — uma imagem de kernel x86-64 real que inicializa no QEMU por meio de um ISO multiboot do GRUB. A política do kernel — shell serial, despacho de comandos, VFS em memória e decisões de threads — é Blood. A fronteira de hardware (stub de boot, tabelas de descritores, stubs de exceção/timer, troca de contexto e shim de runtime) é deliberadamente um pouco de assembly/C porque o Blood 0.0.29 não tem alvo freestanding, assembly inline nem acesso volátil a memória bruta.

O projeto mantém duas coisas separadas: a **CLI `bloodos` de espaço de usuário** é um processo normal do host e informa `kernel none`; a **imagem do kernel** é um artefato separado construído a partir de `kernel/` e `boot/`.

## Capacidades atuais

### Espaço de usuário (CLI `bloodos`)

- **Blood puro, zero dependências** — `blood pkg lock` informa zero dependências verificadas; não há C, Rust, TypeScript, Node ou FFI em `src/`.
- **14 módulos de biblioteca** cobrindo caminhos, análise de argumentos, acesso ao ambiente, operações de arquivo, informações de processo, metadados de versão, VFS em memória, tabelas de processos, fatos do host, pipelines de shell, alocador, buffer circular, escalonador e simulações de despacho de chamadas de sistema.
- **48 testes de VM** executados contra as camadas determinísticas em memória do Blood, além de uma suíte de integração de shell.
- **Pipelines com script** via `bloodos -c 'env | grep PATH | count'` ou `bloodos shell`.

### Kernel x86-64 inicializável

- **Boot e shell** — ISO multiboot do GRUB → trampolim de modo longo 32→64 bits → entrada do kernel em Blood; shell serial COM1 com despacho de comandos dentro do kernel.
- **Timer e escalonador preemptivo** — PIT a 100 Hz no vetor 32 da IDT; escalonamento round-robin a cada 5 ticks entre threads do kernel e processos em ring 3.
- **Exceções e isolamento de falhas** — os vetores 0–31 da IDT imprimem vetor, nome, código de erro e RIP (além de CR2 para `#PF`) antes de parar; falhas em modo usuário matam o processo infrator (`status 139`) e devolvem o controle ao shell.
- **Processos em ring 3** — tabelas de páginas por processo com mapeamentos de kernel somente para supervisor, uma região de usuário dedicada em `0x40000000`, troca de pilha via TSS, slots de usuário preemptíveis e máscaras de capacidades por processo (`console`, `vfs`, `ticks`) com cotas fixas.
- **Chamadas de sistema** — tanto `int 0x80` quanto `syscall`/`sysret` (com `swapgs` e estado GS por CPU): `write`, `exit`, `ticks`, `read`, `open` (incluindo `O_CREAT`), `close`, `fork`, `exec`, `yield`, `wait`, `readdir`, `unlink`.
- **`fork` com cópia na escrita** — tabelas de páginas de 4 KiB sobre um pool de 16 MiB com contagem de referências; escritas em páginas compartilhadas geram trap e copiam; tabelas de páginas e páginas são recuperadas na saída (`churn 30`).
- **Carregador ELF64 estático** — `exec` carrega imagens `ET_EXEC` do VFS hospedado com `argc`, `argv` e `envp`; `user/init.S` é montado em um `init.elf` estático real em tempo de build.
- **VFS em memória e FDs de usuário** — o VFS do shell em Blood reconhece diretórios (os pais são validados ao criar/escrever), aplica uma cota de bytes configurável (`vfs quota <bytes>`) e informa bytes usados/capacidade em `vfs list`; publica arquivos em uma tabela hospedada (12 arquivos × 8 KiB) onde `open`/`read`/`write`/`readdir`/`unlink` do usuário operam, e `vfs read`/`vfs list` do shell veem os arquivos criados pelo usuário.
- **Inicialização SMP** — análise do ACPI MADT, habilitação do x2APIC, inicialização dos APs via INIT-SIPI-SIPI com `boot/ap_trampoline.S`, estado por CPU e IPIs de invalidação de TLB (vetor `0x81`); spinlocks protegem o pool de páginas, o pool de tabelas de páginas e a tabela VFS hospedada. Os APs executam seus próprios timers LAPIC e mantêm contadores de ticks por CPU independentes, mas a fila do escalonador permanece no BSP.
- **Boot verificado na CI** — o workflow `Kernel` compila o kernel e o ISO, inicializa-o no QEMU com `-smp 2` e verifica a sessão roteirizada (demos em ring 3, fork/exec/ELF, COW, superfície de FD, ida e volta do VFS, churn, SMP online/IPIs, caminho de pânico).

### Status em resumo

| | |
|---|---|
| Versão | `0.1.0` (experimental; ainda sem versão marcada) |
| CLI de espaço de usuário | Blood puro 0.0.29, zero dependências, 48 testes de VM |
| Imagem do kernel | `kernel.elf` x86-64 inicializável / ISO do GRUB; kernel em Blood + fronteira de boot mínima |
| CI do kernel | Check, lint, build, ISO, boot roteirizado no QEMU (`-smp 2`) |
| Licença | MIT (apenas código original — veja [Licença](#licença)) |

## Início rápido

### Pré-requisitos

- **Blood 0.0.29** (fixado em `package.blood` e `kernel/package.blood`)
- **Clang/LLD** (Clang 16+) para linkedição nativa e montagem do kernel
- **Para a imagem do kernel:** QEMU (`qemu-system-x86_64`) e, para o ISO, `grub-mkrescue` (`grub-pc-bin`, `xorriso`, `mtools`)

Instale o Blood 0.0.29:

```sh
curl -fsSL -o /tmp/install.sh https://raw.githubusercontent.com/anomalyco/blood/v0.0.29/tools/install/install.sh
sh /tmp/install.sh --version 0.0.29
export PATH="$HOME/.blood/bin:$PATH"
```

### Compilar e executar a CLI de espaço de usuário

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

`bloodos info` informa o estágio de build e declara explicitamente que a CLI de espaço de usuário não é um kernel:

```text
bloodOS 0.1.0 (phase-1-dev)
stage         Phase 1: pure-Blood userspace core and prototypes - not a bootable kernel
toolchain     Blood 0.0.29
...
kernel        none: Phase 1 runs as a normal process on the host OS
```

### Compilar e inicializar o kernel

```sh
bash tools/build-kernel.sh          # Blood kernel + boot stub + shim -> build/kernel/kernel.elf
bash tools/build-iso.sh             # GRUB multiboot ISO -> build/kernel/bloodos.iso
bash scripts/run-qemu.sh            # boots the ISO, drives the serial shell, checks output
```

Saída serial inicial esperada:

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

`scripts/run-qemu.sh` executa uma sessão roteirizada e falha se todos os marcadores esperados não aparecerem (verificações de hello/falha/capacidades em ring 3, fork, exec, carregador ELF, `syscall`/`sysret`, waitpid, operações de FD, fork COW, VFS bidirecional, churn, SMP online/IPIs, pânico do kernel).

## Shell do kernel

<p align="center">
  <img src="../screenshots/kernel-shell.png" alt="Shell do kernel do bloodOS no QEMU: saída de help e o prompt bloodOS> na COM1" width="100%">
</p>

<p align="center">
  <sub>Console serial do QEMU — saída de <code>help</code> e o prompt <code>bloodOS&gt;</code> na COM1.</sub>
</p>

O shell do kernel lê linhas da COM1. Execute `help` para a lista completa de comandos.

| Comando | Descrição |
|---|---|
| `help` | Imprime a lista de comandos do shell. |
| `status` | Estado de boot do kernel, timer, escalonador, CPU, modo usuário e resumo do VFS. |
| `ticks` | Imprime o contador de ticks do timer PIT. |
| `ps` | Imprime a tabela de threads: índice, PID, tipo, estado, ticks, contador de trabalho, código de saída, capacidades e nome. |
| `spawn` / `kill N` | Inicia uma thread de trabalho do kernel / mata a thread de índice `N`. |
| `cpus` | Estado online por CPU, ticks do timer do BSP, loops ociosos dos APs e contadores de IPI de invalidação de TLB. |
| `ls` | Lista o VFS em memória. |
| `vfs mkdir P` / `vfs write P TEXT` / `vfs read P` / `vfs list` / `vfs quota <bytes>` | Cria diretórios, escreve/lê arquivos, lista o VFS em memória e limita os bytes armazenados. |
| `run N` | Inicia o programa de usuário `N` em seu próprio espaço de endereçamento (veja abaixo). |
| `churn N` | Cria e coleta `N` processos para exercitar a recuperação de tabelas de páginas. |
| `echo X` | Imprime `X`. |
| `panic` | Dispara `#UD` e o caminho de pânico do kernel (usado pelo teste de boot). |
| `halt` | Para o kernel pelo dispositivo debug-exit do QEMU. |

### Programas de demonstração `run N`

| N | Demo | O que exercita |
|---|---|---|
| 0 | `hello` | Entrada em ring 3, chamada `write`, `exit`. |
| 1 | `fault` | Opcode inválido em ring 3 → `USERFAULT`, processo morto, o shell sobrevive. |
| 2 | `spin` | Dois processos preemptíveis em ring 3 acumulam ticks do timer. |
| 3 | `file` | `open`/`read` em arquivos embutidos e publicados no VFS. |
| 4 | `nocap` | A máscara de capacidades nega `open`. |
| 5 | `peek` | Leitura de usuário de memória do kernel somente para supervisor falha (`CR2=0x100000`). |
| 6 | `read0` | Leitura não bloqueante do console retorna 0 bytes. |
| 7 | `fork` | Fork com ramos separados para pai e filho. |
| 8 | `exec` | `exec` substitui a imagem do processo por um blob embutido. |
| 9 | `syscall`/`sysret` | Caminho da instrução `syscall` com estado GS por CPU. |
| 10 | `waitfork` | O pai bloqueia em `wait` e coleta o status de saída do filho. |
| 11 | `fdops` | `open(O_CREAT)`, `write`, `read`, `readdir`, `unlink` no VFS hospedado. |
| 12 | `loader` | `init.elf` ELF64 estático carregado com `argv`/`envp`. |
| 13 | `cow` | `fork` com cópia na escrita: o filho vê `C`, o pai continua vendo `A`. |

## Referência da CLI

`bloodos <comando> [args...]` executa como um processo normal no host.

| Comando | Descrição |
|---|---|
| `bloodos version` | Imprime `bloodOS <version> (<stage>)`. |
| `bloodos info` | Resumo do processo: versão, estágio, toolchain, cwd, contagens de argv/env, hora Unix, `kernel none`. |
| `bloodos env [name]` | Lista o ambiente como linhas `NAME=value`, ou imprime uma variável (falha com `not set: <name>`). |
| `bloodos path join <base> <child> ...` | Junta segmentos de caminho sem separadores duplicados. |
| `bloodos path dirname \| basename \| ext \| stem <value>` | Decomposição de caminho. |
| `bloodos path normalize <value>` | Colapsa `.`, `..` e separadores repetidos; para na raiz. |
| `bloodos stat <path>` | Imprime `size <n> bytes (<human>)` ou `missing: <path>`. |
| `bloodos ls [path]` | Lista um diretório, marcando diretórios com `/`. |
| `bloodos cat <path>` | Imprime um arquivo. |
| `bloodos wc <path>` | Imprime `<lines> <words> <bytes> <name>`. |
| `bloodos sysinfo` | Fatos do host: OS, cwd, home, shell, tmpdir, contagem de env, entradas de PATH, hora Unix, `kernel none`. |
| `bloodos vfs demo` | Demo do VFS em memória: escrever, ler, listar, remover. |
| `bloodos proc demo` | Demo da tabela de processos: criar, estado, saída, coletar. |
| `bloodos alloc-sim` | Demo do alocador first-fit: dividir, liberar, reutilizar, coalescer. |
| `bloodos sched-sim [quantum] [work...]` | Simulação do escalonador round-robin (quantum padrão 2, cargas `7 4 5`). |
| `bloodos syscall-sim` | Simulação de despacho de chamadas de sistema com números do Linux x86-64 e formatos de errno. |
| `bloodos ring-sim` | Demo de buffer circular de capacidade fixa: encher, sobrescrever, espiar, drenar. |
| `bloodos shell [script]` | Executa linhas de script com pipelines `\|`; lê stdin se nenhum script for dado. |
| `bloodos grep <needle>` | Filtra linhas de entrada canalizadas que contêm `<needle>`. |
| `bloodos count` | Conta linhas de entrada canalizadas. |
| `bloodos help` | Imprime uso, opções e exemplos. |

**Opções globais**

| Opção | Significado |
|---|---|
| `-h`, `--help` | Mostrar ajuda. |
| `-V`, `--version` | Mostrar versão. |
| `-o`, `--output <file>` | Gravar a saída do comando em um arquivo em vez de stdout. |
| `-c`, `--command <script>` | Executar linhas de script de shell com pipelines, p. ex. `bloodos -c 'env \| grep PATH \| count'`. |

> **Nota:** `sched-sim`, `alloc-sim`, `ring-sim`, `syscall-sim`, `vfs demo` e `proc demo` são protótipos/simulações de espaço de usuário sobre memória comum. O escalonador, o alocador e o VFS reais são os que estão dentro da imagem inicializável do kernel.

## Estrutura do repositório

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

## Testes e CI

**Espaço de usuário**

```sh
blood check
blood lint src/
blood test --engine vm --all-reaching
bash tests/integration.sh ./bloodos
```

O workflow Linux (`.github/workflows/linux.yml`) executa tudo acima, compila o binário nativo `bloodos` e executa a suíte de integração em `ubuntu-latest`.

**Kernel**

```sh
cd kernel && blood check && blood lint src/ && cd ..
bash tools/build-kernel.sh
bash tools/build-iso.sh
bash scripts/run-qemu.sh build/kernel/bloodos.iso
```

O workflow do kernel (`.github/workflows/kernel.yml`) verifica e passa lint no pacote do kernel, compila `kernel.elf` e `bloodos.iso`, e então inicializa o ISO no QEMU com `-smp 2`. O script de boot verifica a saída em ring 3, a negação de capacidades, a recuperação de falhas de usuário, fork/exec, `syscall`/`sysret`, `wait`, a superfície de FD, o carregamento de ELF64 com `argv`/`envp`, o isolamento COW, a visibilidade bidirecional do VFS, a recuperação de tabelas de páginas (`churn 30`), ambas as CPUs online com IPIs de invalidação de TLB dos APs e o caminho final de pânico `#UD`.

## Roteiro

| Fase | Objetivo | Estado |
|---|---|---|
| 0 | Utilitários de espaço de usuário e camada de biblioteca | Versão base `0.1.0`; CLI em Blood puro e módulos centrais |
| 1 | Núcleo de espaço de usuário e protótipos adjacentes ao kernel | VFS, tabela de processos, fatos do host, pipelines de shell, simulações de alocador/ring/escalonador/chamadas de sistema |
| Inicialização do kernel | Kernel x86-64 inicializável com processos, memória e bases SMP | **Em `main` (não lançado):** ring 3, chamadas de sistema, fork COW, ELF64 estático, VFS hospedado, recuperação de páginas, inicialização de APs e IPIs de invalidação de TLB |
| Compatibilidade com ABI do Linux | Executar binários estáticos do Linux sem modificação | Não iniciado; permanecem lacunas na superfície de chamadas de sistema e no carregador |

As fases completas, critérios de saída e bloqueios estão em [docs/ROADMAP.md](../../docs/ROADMAP.md). As prioridades atuais são filas de execução por CPU alimentadas por timers LAPIC, VFS/armazenamento mais ricos, suporte a ELF dinâmico e cotas/contabilização mais fortes.

## Limitações

**Lacunas do conjunto de ferramentas (Blood 0.0.29)**

- Sem alvo freestanding/bare-metal; o Blood visa plataformas host e linkedita um runtime.
- Sem assembly inline ou intrínsecos privilegiados para tabelas de descritores, traps, tabelas de páginas ou entrada de `syscall`.
- Sem modelo de memória bruta volátil/inseguro para MMIO, tabelas de páginas ou estruturas de descritores.
- Sem modo de runtime sem alocação; por isso as estruturas de dados do kernel usam pools de tamanho fixo.
- Sem ABI de chamadas de sistema bruta ou controle personalizado de entrada/layout do linker.

Essas lacunas são o motivo pelo qual o kernel usa uma fronteira de hardware mínima em assembly/C (`boot/`) com uma lista explícita de símbolos FFI em `kernel/package.blood`; o Blood continua sendo a camada de política do kernel.

**Limites atuais do kernel**

- **SMP:** os APs estão online, recebem seus próprios ticks do timer LAPIC e atendem IPIs de invalidação de TLB, mas a fila de execução e o escalonador continuam apenas no BSP; nenhum trabalho de usuário roda nos APs e ainda não há filas de execução por CPU.
- **ELF:** apenas `ET_EXEC` estático x86-64 — sem `PT_INTERP`, linkedição dinâmica, relocações ou ASLR; `argv`/`envp` são limitados a 4 entradas × 32 bytes.
- **Armazenamento e VFS:** apenas memória volátil — sem driver de bloco ou sistema de arquivos persistente. O VFS do shell tem 8 entradas com caminhos que reconhecem diretórios, cota de bytes e contabilização de bytes; a tabela hospedada de arquivos de usuário é plana (sem diretórios) e fixa em 12 × 8 KiB.
- **Memória e cotas:** pools fixos (slots, regiões, FDs, páginas de tabelas) com máscaras de capacidades básicas e uma cota de bytes do VFS do shell; sem contabilização de bytes por processo, paginação sob demanda ou sinais.
- **Falhas:** falhas de usuário matam o processo; falhas do kernel entram em pânico e param.
- **Heap do kernel:** o heap do Blood não é utilizável dentro do kernel; as estruturas do kernel usam pools estáticos.
- **ABI do Linux:** não implementada. O kernel usa seus próprios números de chamada de sistema 1–12; `syscallsim` apenas simula uma tabela de despacho com numeração do Linux.

O registro completo de lacunas está em [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md), [docs/BOOT.md](../../docs/BOOT.md) e [docs/BUGS.md](../../docs/BUGS.md).

## Contribuindo

Issues e pull requests são bem-vindos. Antes de abrir um PR:

1. Execute os portões de espaço de usuário (`blood check`, `blood lint src/`, `blood test --engine vm --all-reaching`, `bash tests/integration.sh ./bloodos`).
2. Para mudanças no kernel, execute o check/lint do kernel e o teste de boot no QEMU, ou confirme que o workflow `Kernel` passa.
3. Mantenha as afirmações ligadas ao código e aos testes; se o Blood 0.0.29 não puder expressar algo, documente em [GAP_ANALYSIS.md](../../GAP_ANALYSIS.md) em vez de contornar com código copiado ou emprestado.
4. Não adicione código copiado do kernel do Linux ou de outros projetos; o Linux é estudado apenas como referência somente leitura para o formato das interfaces.

## Licença

MIT para o código original neste repositório — veja [LICENSE](../../LICENSE). O kernel do Linux é estudado como referência somente leitura sobre como uma camada de chamadas de sistema é moldada; nenhum código-fonte do kernel é copiado, portado ou redistribuído aqui, e a licença do kernel do Linux não se estende a este código.
