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

static void idt_set_gate(u8 vec, void (*handler)(void)) {
    u64 addr = (u64)handler;
    idt[vec].offset_low = (u16)(addr & 0xFFFF);
    idt[vec].selector = 0x08;
    idt[vec].ist = 0;
    idt[vec].attr = 0x8E; /* present, ring 0, 64-bit interrupt gate */
    idt[vec].offset_mid = (u16)((addr >> 16) & 0xFFFF);
    idt[vec].offset_high = (u32)(addr >> 32);
    idt[vec].zero = 0;
}

void bloodos_timer_isr(void) {
    timer_ticks++;
    outb(0x20, 0x20); /* PIC EOI */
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
    idt_set_gate(32, isr_timer);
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
static u8 kernel_heap[8 * 1024 * 1024];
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
