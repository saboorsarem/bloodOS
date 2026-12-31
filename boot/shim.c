/* bloodOS freestanding shim.
 *
 * This file holds ONLY the hardware boundary and the minimal C library
 * surface the Blood runtime expects at link time. All kernel logic lives in
 * Blood under kernel/src. Nothing here implements policy, processes, files or
 * the shell.
 */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef long long i64;
typedef unsigned long usize;

static inline void outb(u16 port, u8 value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline u8 inb(u16 port) {
    u8 v;
    __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static inline void outl(u16 port, u32 value) {
    __asm__ volatile("outl %0, %1" : : "a"(value), "Nd"(port));
}

/* --- serial console (COM1) ------------------------------------------------ */

static void serial_init(void) {
    outb(0x3F8 + 1, 0x00);
    outb(0x3F8 + 3, 0x80);
    outb(0x3F8 + 0, 0x03);
    outb(0x3F8 + 1, 0x00);
    outb(0x3F8 + 3, 0x03);
    outb(0x3F8 + 2, 0xC7);
    outb(0x3F8 + 4, 0x0B);
}

static void serial_putc(char c) {
    while ((inb(0x3F8 + 5) & 0x20) == 0) { }
    outb(0x3F8, (u8)c);
}

u64 bloodos_serial_write(const u8 *ptr, u64 len) {
    for (u64 i = 0; i < len; i++) serial_putc((char)ptr[i]);
    return len;
}

u64 bloodos_serial_puts(const char *text) {
    u64 n = 0;
    while (text[n] != 0) {
        if (text[n] == '\n') serial_putc('\r');
        serial_putc(text[n]);
        n++;
    }
    return n;
}

i64 bloodos_serial_getc(void) {
    if ((inb(0x3F8 + 5) & 0x01) == 0) return -1;
    return (i64)inb(0x3F8);
}

void bloodos_qemu_exit(u64 code) {
    outl(0x501, (u32)code); /* isa-debug-exit device at 0x501 */
    for (;;) __asm__ volatile("hlt");
}

void bloodos_halt(void) {
    for (;;) __asm__ volatile("hlt");
}

/* --- timer interrupt boundary (IDT + PIC + PIT) -------------------------- */

struct idt_entry {
    u16 offset_low;
    u16 selector;
    u8 ist;
    u8 attr;
    u16 offset_mid;
    u32 offset_high;
    u32 zero;
} __attribute__((packed));

struct idt_ptr {
    u16 limit;
    u64 base;
} __attribute__((packed));

static struct idt_entry idt[256];
static volatile u64 timer_ticks = 0;

extern void isr_timer(void);
extern void isr_syscall(void);
extern u64 bloodos_exc_table[32];

static void idt_set_gate_attr(u8 vec, void (*handler)(void), u8 attr) {
    u64 addr = (u64)handler;
    idt[vec].offset_low = (u16)(addr & 0xFFFF);
    idt[vec].selector = 0x08;
    idt[vec].ist = 0;
    idt[vec].attr = attr;
    idt[vec].offset_mid = (u16)((addr >> 16) & 0xFFFF);
    idt[vec].offset_high = (u32)(addr >> 32);
    idt[vec].zero = 0;
}

static void idt_set_gate(u8 vec, void (*handler)(void)) {
    idt_set_gate_attr(vec, handler, 0x8E); /* present, ring 0, 64-bit interrupt gate */
}

/* --- ring 3 user mode: GDT/TSS, int 0x80 dispatch, fault kill ----------- */

static u64 gdt[7];
static u8 user_kernel_stack[16384] __attribute__((aligned(16)));
static u8 user_stack[16384] __attribute__((aligned(16)));

struct tss64 {
    u32 reserved0;
    u64 rsp0;
    u64 rsp1;
    u64 rsp2;
    u64 reserved1;
    u64 ist[7];
    u64 reserved2;
    u16 reserved3;
    u16 iomap_base;
} __attribute__((packed));

static struct tss64 tss;

struct gdt_ptr {
    u16 limit;
    u64 base;
} __attribute__((packed));

struct iret_frame {
    u64 rip;
    u64 cs;
    u64 rflags;
    u64 rsp;
    u64 ss;
} __attribute__((packed));

struct syscall_frame {
    u64 r15, r14, r13, r12, r11, r10, r9, r8;
    u64 rbp, rdi, rsi, rdx, rcx, rbx, rax;
    u64 vector, errcode;
    u64 rip, cs, rflags, rsp, ss;
};

u64 bloodos_user_kernel_rsp = 0;
static struct iret_frame user_frame;
static volatile int user_active = 0;
static volatile u64 user_status = 0;

extern void bloodos_user_enter(struct iret_frame *frame, u64 *save_rsp);
extern void bloodos_user_resume(void);
extern void bloodos_user_prog(void);
extern void bloodos_user_fault_prog(void);

static void user_init(void) {
    static const u64 kcode = 0x00AF9A000000FFFFULL;
    static const u64 kdata = 0x00CF92000000FFFFULL;
    static const u64 ucode = 0x00AFFA000000FFFFULL;
    static const u64 udata = 0x00CFF2000000FFFFULL;
    for (int i = 0; i < 7; i++) gdt[i] = 0;
    gdt[1] = kcode;
    gdt[2] = kdata;
    gdt[3] = ucode;
    gdt[4] = udata;
    for (usize i = 0; i < sizeof(tss); i++) ((u8 *)&tss)[i] = 0;
    u64 base = (u64)&tss;
    gdt[5] = (u64)103 | ((base & 0xFFFFFFULL) << 16) | (0x89ULL << 40) | (((base >> 24) & 0xFFULL) << 56);
    gdt[6] = base >> 32;
    tss.rsp0 = (u64)&user_kernel_stack[16384];
    tss.iomap_base = (u16)sizeof(tss);
    struct gdt_ptr gp;
    gp.limit = (u16)(sizeof(gdt) - 1);
    gp.base = (u64)&gdt[0];
    __asm__ volatile("lgdt %0" : : "m"(gp));
    u16 sel = 0x28;
    __asm__ volatile("ltr %0" : : "r"(sel));
}

u64 bloodos_syscall_handler(struct syscall_frame *f) {
    if ((f->cs & 3) != 3) return (u64)-1; /* syscalls are only accepted from ring 3 */
    switch (f->rax) {
    case 1: /* write(fd, buf, len) */
        if (f->rsi >= 0x40000000ULL || f->rdx > 4096) return (u64)-1;
        return bloodos_serial_write((const u8 *)f->rsi, f->rdx);
    case 2: /* exit(code) */
        user_status = f->rdi & 0xFF;
        user_active = 0;
        bloodos_user_resume();
        return 0;
    default:
        return (u64)-1;
    }
}

u64 bloodos_run_user(u64 mode) {
    user_frame.rip = mode ? (u64)bloodos_user_fault_prog : (u64)bloodos_user_prog;
    user_frame.cs = 0x1B;
    user_frame.rflags = 0x2; /* IF=0: ring 3 is not preempted yet */
    user_frame.rsp = ((u64)&user_stack[16384] - 16) & ~0xFULL;
    user_frame.ss = 0x23;
    user_status = 0;
    user_active = 1;
    bloodos_user_enter(&user_frame, &bloodos_user_kernel_rsp);
    return user_status;
}

/* --- CPU exception panic + kernel threads (hardware boundary) ------------- */

static void serial_put_hex(u64 v) {
    static const char hex[] = "0123456789abcdef";
    serial_putc('0');
    serial_putc('x');
    for (int i = 15; i >= 0; i--) serial_putc(hex[(v >> (i * 4)) & 0xF]);
}

static const char *exc_name(u64 vec) {
    static const char *const names[32] = {
        "divide error", "debug", "non-maskable interrupt", "breakpoint",
        "overflow", "bound range", "invalid opcode", "device not available",
        "double fault", "coprocessor segment overrun", "invalid tss", "segment not present",
        "stack-segment fault", "general protection fault", "page fault", "reserved",
        "x87 fp error", "alignment check", "machine check", "simd fp error",
        "virtualization", "control protection", "reserved", "reserved",
        "reserved", "reserved", "reserved", "reserved",
        "hypervisor injection", "vmm communication", "security", "reserved"
    };
    return vec < 32 ? names[vec] : "unknown";
}

void bloodos_exception_handler(u64 vector, u64 errcode, u64 rip, u64 cs) {
    u64 cr2 = 0;
    if (vector == 14) __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
    outb(0x20, 0x20);
    if ((cs & 3) == 3 && user_active) {
        bloodos_serial_puts("USERFAULT: ring-3 process killed");
        bloodos_serial_puts("\n");
        bloodos_serial_puts("  vector: ");
        serial_put_hex(vector);
        bloodos_serial_puts(" (");
        bloodos_serial_puts(exc_name(vector));
        bloodos_serial_puts(")");
        bloodos_serial_puts("\n");
        bloodos_serial_puts("  error:  ");
        serial_put_hex(errcode);
        bloodos_serial_puts("\n");
        bloodos_serial_puts("  rip:    ");
        serial_put_hex(rip);
        bloodos_serial_puts("\n");
        if (vector == 14) {
            bloodos_serial_puts("  cr2:    ");
            serial_put_hex(cr2);
            bloodos_serial_puts("\n");
        }
        bloodos_serial_puts("  action: returning to kernel shell");
        bloodos_serial_puts("\n");
        user_status = 139;
        user_active = 0;
        bloodos_user_resume();
    }
    const char *nl = "\n";
    bloodos_serial_puts("PANIC: unhandled CPU exception");
    bloodos_serial_puts(nl);
    bloodos_serial_puts("  vector: ");
    serial_put_hex(vector);
    bloodos_serial_puts(" (");
    bloodos_serial_puts(exc_name(vector));
    bloodos_serial_puts(")");
    bloodos_serial_puts(nl);
    bloodos_serial_puts("  error:  ");
    serial_put_hex(errcode);
    bloodos_serial_puts(nl);
    bloodos_serial_puts("  rip:    ");
    serial_put_hex(rip);
    bloodos_serial_puts(nl);
    if (vector == 14) {
        bloodos_serial_puts("  cr2:    ");
        serial_put_hex(cr2);
        bloodos_serial_puts(nl);
    }
    bloodos_serial_puts("  action: halting machine");
    bloodos_serial_puts(nl);
    bloodos_qemu_exit(0x11);
}

void bloodos_panic_trigger(void) {
    __asm__ volatile("ud2");
    for (;;) __asm__ volatile("hlt");
}

#define THREAD_MAX 6
#define THREAD_STACK 16384
#define SCHED_QUANTUM 5

struct thread {
    u64 rsp;
    u64 id;
    volatile u64 ticks;
    volatile u64 counter;
    volatile u64 state; /* 0 ready, 1 running, 2 exited */
    const char *name;
};

static struct thread threads[THREAD_MAX];
static u64 nthreads = 0;
static u64 current_thread = 0;
static u64 next_thread_id = 1;
static int sched_enabled = 0;
static u64 sched_budget = 0;
static u8 thread_stacks[THREAD_MAX][THREAD_STACK] __attribute__((aligned(16)));

extern void bloodos_context_switch(u64 *save_rsp, u64 new_rsp);
extern void bloodos_thread_trampoline(void);

void bloodos_thread_entry(u64 idx) {
    struct thread *t = &threads[idx];
    for (;;) {
        t->counter++;
        __asm__ volatile("pause");
    }
}

static void sched_pick(void) {
    u64 n = nthreads;
    u64 prev = current_thread;
    u64 cand = prev;
    for (u64 step = 1; step <= n; step++) {
        u64 i = (prev + step) % n;
        if (threads[i].state != 2) { cand = i; break; }
    }
    if (cand == prev) return;
    if (threads[prev].state == 1) threads[prev].state = 0;
    threads[cand].state = 1;
    current_thread = cand;
    bloodos_context_switch(&threads[prev].rsp, threads[cand].rsp);
}

static void threads_init(void) {
    threads[0].id = 1;
    threads[0].name = "shell";
    threads[0].state = 1;
    nthreads = 1;
    current_thread = 0;
    next_thread_id = 2;
    sched_enabled = 1;
}

u64 bloodos_spawn_worker(void) {
    __asm__ volatile("cli");
    if (nthreads >= THREAD_MAX) {
        __asm__ volatile("sti");
        return 0;
    }
    u64 idx = nthreads++;
    struct thread *t = &threads[idx];
    t->id = next_thread_id++;
    t->ticks = 0;
    t->counter = 0;
    t->state = 0;
    t->name = "worker";
    u64 *sp = (u64 *)&thread_stacks[idx][THREAD_STACK];
    *--sp = (u64)bloodos_thread_trampoline;
    *--sp = 0;         /* rbx */
    *--sp = 0;         /* rbp */
    *--sp = idx;       /* r12: thread slot for the trampoline */
    *--sp = 0;         /* r13 */
    *--sp = 0;         /* r14 */
    *--sp = 0;         /* r15 */
    t->rsp = (u64)sp;
    __asm__ volatile("sti");
    return t->id;
}

u64 bloodos_kill_thread(u64 idx) {
    __asm__ volatile("cli");
    if (idx >= nthreads || idx == current_thread || threads[idx].state == 2) {
        __asm__ volatile("sti");
        return 0;
    }
    threads[idx].state = 2;
    __asm__ volatile("sti");
    return 1;
}

u64 bloodos_thread_count(void) { return nthreads; }
u64 bloodos_thread_current(void) { return current_thread; }
u64 bloodos_thread_id(u64 idx) { return idx < nthreads ? threads[idx].id : 0; }
u64 bloodos_thread_state(u64 idx) { return idx < nthreads ? threads[idx].state : 2; }
u64 bloodos_thread_ticks(u64 idx) { return idx < nthreads ? threads[idx].ticks : 0; }
u64 bloodos_thread_counter(u64 idx) { return idx < nthreads ? threads[idx].counter : 0; }
u64 bloodos_thread_name(u64 idx) { return idx < nthreads ? (u64)threads[idx].name : (u64)"none"; }

void bloodos_timer_isr(void) {
    timer_ticks++;
    if (current_thread < nthreads) threads[current_thread].ticks++;
    outb(0x20, 0x20); /* PIC EOI */
    if (!sched_enabled) return;
    sched_budget++;
    if (sched_budget >= SCHED_QUANTUM) {
        sched_budget = 0;
        sched_pick();
    }
}

u64 bloodos_timer_ticks(void) {
    return timer_ticks;
}


static void pic_remap(void) {
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20); /* master: vector 32 */
    outb(0xA1, 0x28); /* slave: vector 40 */
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    outb(0x21, 0x01);
    outb(0xA1, 0x01);
    outb(0x21, 0x00);
    outb(0xA1, 0x00);
}

static void pit_init(void) {
    u16 divisor = 11932; /* 1193182 Hz / 100 Hz */
    outb(0x43, 0x36);
    outb(0x40, (u8)(divisor & 0xFF));
    outb(0x40, (u8)((divisor >> 8) & 0xFF));
}

static void timer_init(void) {
    for (u32 i = 0; i < 256; i++) {
        idt[i].offset_low = 0;
        idt[i].selector = 0;
        idt[i].ist = 0;
        idt[i].attr = 0;
        idt[i].offset_mid = 0;
        idt[i].offset_high = 0;
        idt[i].zero = 0;
    }
    for (u8 v = 0; v < 32; v++) idt_set_gate(v, (void (*)(void))bloodos_exc_table[v]);
    idt_set_gate(32, isr_timer);
    idt_set_gate_attr(0x80, isr_syscall, 0xEE); /* DPL3 interrupt gate: int 0x80 */
    struct idt_ptr idtr;
    idtr.limit = (u16)(sizeof(idt) - 1);
    idtr.base = (u64)&idt[0];
    __asm__ volatile("lidt %0" : : "m"(idtr));
    pic_remap();
    pit_init();
    __asm__ volatile("sti");
}

/* Called from the boot stub after the long-mode transition. */
void bloodos_boot_init(u64 multiboot_info, u64 multiboot_magic) {
    (void)multiboot_info;
    (void)multiboot_magic;
    serial_init();
    bloodos_serial_write((const u8 *)"[boot] long mode, serial online\n", 32);
    timer_init();
    threads_init();
    user_init();
}

/* --- minimal libc surface for the Blood runtime --------------------------- */

void *memcpy(void *dst, const void *src, usize n) {
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;
    for (usize i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

void *memmove(void *dst, const void *src, usize n) {
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;
    if (d < s) {
        for (usize i = 0; i < n; i++) d[i] = s[i];
    } else {
        for (usize i = n; i > 0; i--) d[i - 1] = s[i - 1];
    }
    return dst;
}

void *memset(void *dst, int c, usize n) {
    u8 *d = (u8 *)dst;
    for (usize i = 0; i < n; i++) d[i] = (u8)c;
    return dst;
}

int memcmp(const void *a, const void *b, usize n) {
    const u8 *x = (const u8 *)a;
    const u8 *y = (const u8 *)b;
    for (usize i = 0; i < n; i++) {
        if (x[i] != y[i]) return (int)x[i] - (int)y[i];
    }
    return 0;
}

void *memchr(const void *p, int c, usize n) {
    const u8 *s = (const u8 *)p;
    for (usize i = 0; i < n; i++) {
        if (s[i] == (u8)c) return (void *)(s + i);
    }
    return 0;
}

usize strlen(const char *s) {
    usize n = 0;
    while (s[n] != 0) n++;
    return n;
}

/* Bump allocator over a static arena. Kernel memory management policy lives in
 * Blood; this only satisfies the runtime's allocation surface. */
static u8 kernel_heap[8 * 1024 * 1024] __attribute__((aligned(4096)));
static usize kernel_heap_used = 0;

static void *bump_alloc(usize size, usize align) {
    if (align < 8) align = 8;
    usize base = ((usize)&kernel_heap[0] + kernel_heap_used + align - 1) & ~(align - 1);
    usize off = base - (usize)&kernel_heap[0];
    if (off + size > sizeof(kernel_heap) || off + size < off) return 0;
    kernel_heap_used = off + size;
    return (void *)base;
}

void *malloc(usize n) {
    return bump_alloc(n, 16);
}

void free(void *p) {
    (void)p;
}

int posix_memalign(void **out, usize align, usize n) {
    void *p = bump_alloc(n, align);
    if (p == 0) return 12;
    *out = p;
    return 0;
}

void *mmap(void *addr, usize len, int prot, int flags, int fd, i64 off) {
    (void)addr;
    (void)prot;
    (void)flags;
    (void)fd;
    (void)off;
    return bump_alloc(len, 4096);
}

int munmap(void *addr, usize len) {
    (void)addr;
    (void)len;
    return 0;
}

long write(int fd, const void *buf, usize n) {
    (void)fd;
    return (long)bloodos_serial_write((const u8 *)buf, (u64)n);
}

void _exit(int code) {
    (void)code;
    bloodos_halt();
}

int _setjmp(void *env) {
    (void)env;
    return 0;
}

void _longjmp(void *env, int value) {
    (void)env;
    (void)value;
    bloodos_halt();
}

long syscall(long nr, ...) {
    (void)nr;
    return -1;
}

int dprintf(int fd, const char *fmt, ...) {
    (void)fd;
    (void)fmt;
    return 0;
}

int snprintf(char *buf, usize cap, const char *fmt, ...) {
    (void)fmt;
    if (cap > 0) buf[0] = 0;
    return 0;
}

int putchar(int c) {
    serial_putc((char)c);
    return c;
}

int fflush(void *stream) {
    (void)stream;
    return 0;
}

char *dlerror(void) {
    return 0;
}

void *dlsym(void *handle, const char *name) {
    (void)handle;
    (void)name;
    return 0;
}

char *environ[1] = { 0 };

/* --- additional libc surface referenced by the Blood runtime ------------- */

static int errno_value = 0;

int *__errno_location(void) {
    return &errno_value;
}

int atexit(void (*fn)(void)) {
    (void)fn;
    return 0;
}

int bcmp(const void *a, const void *b, usize n) {
    return memcmp(a, b, n);
}

void *calloc(usize count, usize size) {
    usize total = count * size;
    void *p = bump_alloc(total, 16);
    if (p != 0) memset(p, 0, total);
    return p;
}

void *realloc(void *ptr, usize size) {
    void *p = bump_alloc(size, 16);
    if (p != 0 && ptr != 0) memcpy(p, ptr, size);
    return p;
}

int clock_gettime(int clk, void *ts) {
    (void)clk;
    if (ts != 0) memset(ts, 0, 16);
    return 0;
}

int close(int fd) {
    (void)fd;
    return 0;
}

int fcntl(int fd, int cmd, ...) {
    (void)fd;
    (void)cmd;
    return -1;
}

int fstat(int fd, void *st) {
    (void)fd;
    (void)st;
    return -1;
}

unsigned long getauxval(unsigned long type) {
    (void)type;
    return 0;
}

int getpagesize(void) {
    return 4096;
}

int getpid(void) {
    return 1;
}

int getppid(void) {
    return 0;
}

int madvise(void *addr, usize len, int advice) {
    (void)addr;
    (void)len;
    (void)advice;
    return 0;
}

int mprotect(void *addr, usize len, int prot) {
    (void)addr;
    (void)len;
    (void)prot;
    return 0;
}

int nanosleep(const void *req, void *rem) {
    (void)req;
    (void)rem;
    return 0;
}

int open(const char *path, int flags, ...) {
    (void)path;
    (void)flags;
    return -1;
}

int printf(const char *fmt, ...) {
    (void)fmt;
    return 0;
}

int pthread_atfork(void (*prepare)(void), void (*parent)(void), void (*child)(void)) {
    (void)prepare;
    (void)parent;
    (void)child;
    return 0;
}

int pthread_key_create(unsigned int *key, void (*destructor)(void *)) {
    (void)destructor;
    if (key != 0) *key = 1;
    return 0;
}

unsigned long pthread_self(void) {
    return 1;
}

int pthread_setspecific(unsigned int key, const void *value) {
    (void)key;
    (void)value;
    return 0;
}

int raise(int sig) {
    (void)sig;
    return 0;
}

long read(int fd, void *buf, usize n) {
    (void)fd;
    (void)buf;
    (void)n;
    return 0;
}

int sched_yield(void) {
    return 0;
}

int sigprocmask(int how, const void *set, void *old) {
    (void)how;
    (void)set;
    (void)old;
    return 0;
}
