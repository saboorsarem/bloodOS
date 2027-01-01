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
typedef int i32;
typedef unsigned long usize;

static void mem_zero(void *p, usize n);
static void mem_copy(void *dst, const void *src, usize n);
static void serial_put_hex(u64 v);

/* minimal spinlock for data shared with a future second CPU (single CPU today) */
typedef struct { volatile u64 locked; } spinlock_t;
#define SPIN_INIT { 0 }
static u64 irq_save(void) {
    u64 f;
    __asm__ volatile("pushfq; pop %0; cli" : "=r"(f));
    return f;
}
static void irq_restore(u64 f) {
    __asm__ volatile("push %0; popfq" : : "r"(f));
}
static void spin_lock_irqsave(spinlock_t *l, u64 *flags) {
    *flags = irq_save();
    while (__atomic_exchange_n(&l->locked, 1, __ATOMIC_ACQUIRE) != 0) {
        while (__atomic_load_n(&l->locked, __ATOMIC_RELAXED) != 0) __asm__ volatile("pause");
    }
}
static void spin_unlock_irqrestore(spinlock_t *l, u64 flags) {
    __atomic_store_n(&l->locked, 0, __ATOMIC_RELEASE);
    irq_restore(flags);
}
static spinlock_t page_lock = SPIN_INIT;
static spinlock_t ptable_lock = SPIN_INIT;
static spinlock_t hfile_lock = SPIN_INIT;

#include "initrd.h"

struct elf64_ehdr {
    u8 ident[16];
    u16 type;
    u16 machine;
    u32 version;
    u64 entry;
    u64 phoff;
    u64 shoff;
    u32 flags;
    u16 ehsize;
    u16 phentsize;
    u16 phnum;
    u16 shentsize;
    u16 shnum;
    u16 shstrndx;
} __attribute__((packed));

struct elf64_phdr {
    u32 type;
    u32 flags;
    u64 offset;
    u64 vaddr;
    u64 paddr;
    u64 filesz;
    u64 memsz;
    u64 align;
} __attribute__((packed));

/* per-CPU state reached through the GS base inside the syscall entry stub */
struct cpu_local {
    u64 kstack_top;
    u64 user_rsp;
    u64 index;
    u64 current; /* thread slot currently running on this CPU */
};
#define MAX_CPUS 8
static struct cpu_local cpus[MAX_CPUS];

static inline void outb(u16 port, u8 value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline void outw(u16 port, u16 value) {
    __asm__ volatile("outw %0, %1" : : "a"(value), "Nd"(port));
}

static inline u16 inw(u16 port) {
    u16 v;
    __asm__ volatile("inw %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static inline u8 inb(u16 port) {
    u8 v;
    __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static inline void outl(u16 port, u32 value) {
    __asm__ volatile("outl %0, %1" : : "a"(value), "Nd"(port));
}

static void serial_putc(char c);
u64 bloodos_serial_write(const u8 *ptr, u64 len);
u64 bloodos_serial_puts(const char *text);

static inline u32 inl(u16 port) {
    u32 v;
    __asm__ volatile("inl %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

static u32 pci_read32(u8 bus, u8 dev, u8 fn, u8 off) {
    outl(0xCF8, 0x80000000u | ((u32)bus << 16) | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return inl(0xCFC);
}

/* --- linear framebuffer console ------------------------------------------- */
/* The framebuffer facts come from the multiboot info the bootloader hands us;
 * when the loader did not set one up (QEMU -kernel boots) we ask the Bochs VBE
 * interface of the standard VGA adapter for a 32-bpp linear mode. */

extern u64 fb_pd_table[1024];

static u64 fb_base = 0;
static u32 fb_pitch = 0, fb_w = 0, fb_h = 0;
static u32 fb_cols = 0, fb_rows = 0, fb_cx = 0, fb_cy = 0;

static const u32 fb_fg = 0x00E8E8E8;
static const u32 fb_bg = 0x00101418;

static const u8 fb_font[95][7] = {
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, }, /* 32 */
    { 0x10, 0x10, 0x10, 0x10, 0x10, 0x00, 0x10, }, /* 33 */
    { 0x28, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, }, /* 34 */
    { 0x28, 0x28, 0x7C, 0x28, 0x7C, 0x28, 0x28, }, /* 35 */
    { 0x10, 0x3C, 0x50, 0x38, 0x14, 0x78, 0x10, }, /* 36 */
    { 0x64, 0x64, 0x08, 0x10, 0x20, 0x4C, 0x4C, }, /* 37 */
    { 0x30, 0x48, 0x50, 0x20, 0x54, 0x48, 0x34, }, /* 38 */
    { 0x10, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, }, /* 39 */
    { 0x08, 0x10, 0x20, 0x20, 0x20, 0x10, 0x08, }, /* 40 */
    { 0x20, 0x10, 0x08, 0x08, 0x08, 0x10, 0x20, }, /* 41 */
    { 0x00, 0x54, 0x38, 0x7C, 0x38, 0x54, 0x00, }, /* 42 */
    { 0x00, 0x10, 0x10, 0x7C, 0x10, 0x10, 0x00, }, /* 43 */
    { 0x00, 0x00, 0x00, 0x00, 0x18, 0x10, 0x20, }, /* 44 */
    { 0x00, 0x00, 0x00, 0x7C, 0x00, 0x00, 0x00, }, /* 45 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x30, }, /* 46 */
    { 0x04, 0x08, 0x08, 0x10, 0x20, 0x20, 0x40, }, /* 47 */
    { 0x38, 0x44, 0x4C, 0x54, 0x64, 0x44, 0x38, }, /* 48 */
    { 0x10, 0x30, 0x10, 0x10, 0x10, 0x10, 0x38, }, /* 49 */
    { 0x38, 0x44, 0x04, 0x08, 0x10, 0x20, 0x7C, }, /* 50 */
    { 0x7C, 0x08, 0x10, 0x08, 0x04, 0x44, 0x38, }, /* 51 */
    { 0x08, 0x18, 0x28, 0x48, 0x7C, 0x08, 0x08, }, /* 52 */
    { 0x7C, 0x40, 0x78, 0x04, 0x04, 0x44, 0x38, }, /* 53 */
    { 0x18, 0x20, 0x40, 0x78, 0x44, 0x44, 0x38, }, /* 54 */
    { 0x7C, 0x04, 0x08, 0x10, 0x20, 0x20, 0x20, }, /* 55 */
    { 0x38, 0x44, 0x44, 0x38, 0x44, 0x44, 0x38, }, /* 56 */
    { 0x38, 0x44, 0x44, 0x3C, 0x04, 0x08, 0x30, }, /* 57 */
    { 0x00, 0x30, 0x30, 0x00, 0x30, 0x30, 0x00, }, /* 58 */
    { 0x00, 0x30, 0x30, 0x00, 0x30, 0x10, 0x20, }, /* 59 */
    { 0x08, 0x10, 0x20, 0x40, 0x20, 0x10, 0x08, }, /* 60 */
    { 0x00, 0x00, 0x7C, 0x00, 0x7C, 0x00, 0x00, }, /* 61 */
    { 0x20, 0x10, 0x08, 0x04, 0x08, 0x10, 0x20, }, /* 62 */
    { 0x38, 0x44, 0x04, 0x08, 0x10, 0x00, 0x10, }, /* 63 */
    { 0x38, 0x44, 0x5C, 0x54, 0x5C, 0x40, 0x38, }, /* 64 */
    { 0x38, 0x44, 0x44, 0x7C, 0x44, 0x44, 0x44, }, /* 65 */
    { 0x78, 0x44, 0x44, 0x78, 0x44, 0x44, 0x78, }, /* 66 */
    { 0x38, 0x44, 0x40, 0x40, 0x40, 0x44, 0x38, }, /* 67 */
    { 0x70, 0x48, 0x44, 0x44, 0x44, 0x48, 0x70, }, /* 68 */
    { 0x7C, 0x40, 0x40, 0x78, 0x40, 0x40, 0x7C, }, /* 69 */
    { 0x7C, 0x40, 0x40, 0x78, 0x40, 0x40, 0x40, }, /* 70 */
    { 0x38, 0x44, 0x40, 0x5C, 0x44, 0x44, 0x38, }, /* 71 */
    { 0x44, 0x44, 0x44, 0x7C, 0x44, 0x44, 0x44, }, /* 72 */
    { 0x38, 0x10, 0x10, 0x10, 0x10, 0x10, 0x38, }, /* 73 */
    { 0x1C, 0x08, 0x08, 0x08, 0x08, 0x48, 0x30, }, /* 74 */
    { 0x44, 0x48, 0x50, 0x60, 0x50, 0x48, 0x44, }, /* 75 */
    { 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x7C, }, /* 76 */
    { 0x44, 0x6C, 0x54, 0x54, 0x44, 0x44, 0x44, }, /* 77 */
    { 0x44, 0x64, 0x54, 0x54, 0x4C, 0x44, 0x44, }, /* 78 */
    { 0x38, 0x44, 0x44, 0x44, 0x44, 0x44, 0x38, }, /* 79 */
    { 0x78, 0x44, 0x44, 0x78, 0x40, 0x40, 0x40, }, /* 80 */
    { 0x38, 0x44, 0x44, 0x44, 0x54, 0x48, 0x34, }, /* 81 */
    { 0x78, 0x44, 0x44, 0x78, 0x50, 0x48, 0x44, }, /* 82 */
    { 0x3C, 0x40, 0x40, 0x38, 0x04, 0x04, 0x78, }, /* 83 */
    { 0x7C, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, }, /* 84 */
    { 0x44, 0x44, 0x44, 0x44, 0x44, 0x44, 0x38, }, /* 85 */
    { 0x44, 0x44, 0x44, 0x44, 0x44, 0x28, 0x10, }, /* 86 */
    { 0x44, 0x44, 0x44, 0x54, 0x54, 0x54, 0x28, }, /* 87 */
    { 0x44, 0x44, 0x28, 0x10, 0x28, 0x44, 0x44, }, /* 88 */
    { 0x44, 0x44, 0x28, 0x10, 0x10, 0x10, 0x10, }, /* 89 */
    { 0x7C, 0x04, 0x08, 0x10, 0x20, 0x40, 0x7C, }, /* 90 */
    { 0x38, 0x20, 0x20, 0x20, 0x20, 0x20, 0x38, }, /* 91 */
    { 0x40, 0x20, 0x20, 0x10, 0x08, 0x08, 0x04, }, /* 92 */
    { 0x38, 0x08, 0x08, 0x08, 0x08, 0x08, 0x38, }, /* 93 */
    { 0x10, 0x28, 0x44, 0x00, 0x00, 0x00, 0x00, }, /* 94 */
    { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7C, }, /* 95 */
    { 0x20, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, }, /* 96 */
    { 0x00, 0x00, 0x38, 0x04, 0x3C, 0x44, 0x3C, }, /* 97 */
    { 0x40, 0x40, 0x78, 0x44, 0x44, 0x44, 0x78, }, /* 98 */
    { 0x00, 0x00, 0x38, 0x40, 0x40, 0x44, 0x38, }, /* 99 */
    { 0x04, 0x04, 0x3C, 0x44, 0x44, 0x44, 0x3C, }, /* 100 */
    { 0x00, 0x00, 0x38, 0x44, 0x7C, 0x40, 0x38, }, /* 101 */
    { 0x18, 0x24, 0x20, 0x70, 0x20, 0x20, 0x20, }, /* 102 */
    { 0x00, 0x3C, 0x44, 0x44, 0x3C, 0x04, 0x38, }, /* 103 */
    { 0x40, 0x40, 0x78, 0x44, 0x44, 0x44, 0x44, }, /* 104 */
    { 0x10, 0x00, 0x30, 0x10, 0x10, 0x10, 0x38, }, /* 105 */
    { 0x08, 0x00, 0x18, 0x08, 0x08, 0x48, 0x30, }, /* 106 */
    { 0x40, 0x40, 0x48, 0x50, 0x60, 0x50, 0x48, }, /* 107 */
    { 0x30, 0x10, 0x10, 0x10, 0x10, 0x10, 0x38, }, /* 108 */
    { 0x00, 0x00, 0x68, 0x54, 0x54, 0x54, 0x54, }, /* 109 */
    { 0x00, 0x00, 0x78, 0x44, 0x44, 0x44, 0x44, }, /* 110 */
    { 0x00, 0x00, 0x38, 0x44, 0x44, 0x44, 0x38, }, /* 111 */
    { 0x00, 0x78, 0x44, 0x44, 0x78, 0x40, 0x40, }, /* 112 */
    { 0x00, 0x3C, 0x44, 0x44, 0x3C, 0x04, 0x04, }, /* 113 */
    { 0x00, 0x00, 0x58, 0x64, 0x40, 0x40, 0x40, }, /* 114 */
    { 0x00, 0x00, 0x3C, 0x40, 0x38, 0x04, 0x78, }, /* 115 */
    { 0x20, 0x20, 0x70, 0x20, 0x20, 0x24, 0x18, }, /* 116 */
    { 0x00, 0x00, 0x44, 0x44, 0x44, 0x4C, 0x34, }, /* 117 */
    { 0x00, 0x00, 0x44, 0x44, 0x44, 0x28, 0x10, }, /* 118 */
    { 0x00, 0x00, 0x44, 0x54, 0x54, 0x54, 0x28, }, /* 119 */
    { 0x00, 0x00, 0x44, 0x28, 0x10, 0x28, 0x44, }, /* 120 */
    { 0x00, 0x44, 0x44, 0x44, 0x3C, 0x04, 0x38, }, /* 121 */
    { 0x00, 0x00, 0x7C, 0x08, 0x10, 0x20, 0x7C, }, /* 122 */
    { 0x08, 0x10, 0x10, 0x20, 0x10, 0x10, 0x08, }, /* 123 */
    { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, }, /* 124 */
    { 0x20, 0x10, 0x10, 0x08, 0x10, 0x10, 0x20, }, /* 125 */
    { 0x00, 0x00, 0x20, 0x54, 0x08, 0x00, 0x00, }, /* 126 */
};

static void fb_fill(u32 x, u32 y, u32 w, u32 h, u32 color) {
    for (u32 yy = y; yy < y + h && yy < fb_h; yy++) {
        volatile u32 *row = (volatile u32 *)(fb_base + (u64)yy * fb_pitch);
        for (u32 xx = x; xx < x + w && xx < fb_w; xx++) row[xx] = color;
    }
}

static void fb_scroll(void) {
    u32 line = 8 * fb_pitch;
    u64 total = (u64)fb_rows * line;
    volatile u8 *dst = (volatile u8 *)fb_base;
    for (u64 i = 0; i < total; i++) dst[i] = dst[i + line];
    fb_fill(0, (fb_rows - 1) * 8, fb_cols * 8, 8, fb_bg);
}

static void fb_putc(char ch) {
    if (fb_base == 0) return;
    if (ch == '\r') { fb_cx = 0; return; }
    if (ch == '\n') {
        fb_cx = 0;
        fb_cy++;
        if (fb_cy >= fb_rows) { fb_cy = fb_rows - 1; fb_scroll(); }
        return;
    }
    if (ch < 32 || ch > 126) return;
    const u8 *glyph = fb_font[ch - 32];
    u32 ox = fb_cx * 8, oy = fb_cy * 8;
    fb_fill(ox, oy, 8, 8, fb_bg);
    for (u32 row = 0; row < 7; row++) {
        u8 bits = glyph[row];
        for (u32 col = 0; col < 5; col++) {
            if ((bits & (0x80 >> (col + 1))) != 0) fb_fill(ox + col, oy + row, 1, 1, fb_fg);
        }
    }
    fb_cx++;
    if (fb_cx >= fb_cols) {
        fb_cx = 0;
        fb_cy++;
        if (fb_cy >= fb_rows) { fb_cy = fb_rows - 1; fb_scroll(); }
    }
}

/* --- framebuffer primitives with a back buffer ---------------------------- */
static u32 fb_back[1024 * 768] __attribute__((aligned(16)));
static u32 fb_back_w = 0, fb_back_h = 0;

static void fb_px(u32 x, u32 y, u32 color) {
    if (x >= fb_w || y >= fb_h) return;
    if (fb_back_w == fb_w && fb_h == fb_back_h) {
        fb_back[y * fb_w + x] = color;
    } else {
        volatile u32 *row = (volatile u32 *)(fb_base + (u64)y * fb_pitch);
        row[x] = color;
    }
}

static void fb_rect(u32 x, u32 y, u32 w, u32 h, u32 color) {
    for (u32 yy = y; yy < y + h; yy++) {
        u32 xx = x;
        while (xx < x + w) {
            fb_px(xx, yy, color);
            xx++;
        }
    }
}

static void fb_line(u32 x0, u32 y0, u32 x1, u32 y1, u32 color) {
    int dx = (x1 > x0) ? (int)(x1 - x0) : -(int)(x0 - x1);
    int dy = (y1 > y0) ? (int)(y1 - y0) : (int)(y0 - y1);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    u32 x = x0, y = y0;
    for (;;) {
        fb_px(x, y, color);
        if (x == x1 && y == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x = (u32)((int)x + sx); }
        if (e2 < dx) { err += dx; y = (u32)((int)y + sy); }
    }
}

/* Scale a string with the built-in 5x7 font: scale 1 is the console size. */
static void fb_text(u32 x, u32 y, const char *text, u32 scale, u32 color) {
    for (u32 n = 0; text[n] != 0; n++) {
        char ch = text[n];
        if (ch < 32 || ch > 126) continue;
        const u8 *glyph = fb_font[ch - 32];
        for (u32 row = 0; row < 7; row++) {
            u8 bits = glyph[row];
            for (u32 col = 0; col < 5; col++) {
                if ((bits & (0x80 >> (col + 1))) != 0) {
                    fb_rect(x + col * scale, y + row * scale, scale, scale, color);
                }
            }
        }
        x += 6 * scale;
    }
}

static void fb_flip(void) {
    if (fb_back_w == 0) return;
    for (u32 y = 0; y < fb_h; y++) {
        volatile u32 *row = (volatile u32 *)(fb_base + (u64)y * fb_pitch);
        const u32 *src = fb_back + y * fb_w;
        for (u32 x = 0; x < fb_w; x++) row[x] = src[x];
    }
}

/* Draw a demo frame: window chrome from rectangles, a line and scaled text. */
u64 bloodos_fb_demo(void) {
    if (fb_base == 0) return 0;
    if (fb_w == 1024 && fb_h == 768) {
        fb_back_w = fb_w;
        fb_back_h = fb_h;
    }
    fb_rect(0, 0, fb_w, fb_h, 0x00101418);
    fb_rect(80, 60, 560, 340, 0x00202830);
    fb_rect(80, 60, 560, 36, 0x00B01018);
    fb_rect(80, 60, 560, 340, 0x00404850);
    fb_rect(82, 98, 556, 300, 0x00202830);
    fb_line(100, 380, 620, 120, 0x00E8E8E8);
    fb_text(104, 70, "bloodOS", 3, 0x00FFFFFF);
    fb_text(100, 130, "framebuffer demo", 2, 0x00E8E8E8);
    fb_flip();
    return 1;
}

/* Map 2 MiB pages of a device MMIO range into the identity map. The kernel and
 * every user address space carry pdpt[2] and pdpt[3] pointing at fb_pd_table,
 * so anything in the 2-4 GiB window (framebuffer, NVMe BAR0) stays reachable. */
static int mmio_map(u64 base, u64 size) {
    u64 idx = base >> 30;
    if (idx < 2 || idx > 3) return 0;
    u64 *pd = fb_pd_table + (idx - 2) * 512;
    for (u64 a = base & ~0x1FFFFFULL; a < base + size; a += 0x200000) {
        pd[(a >> 21) & 511] = a | 0x83; /* present | writable | huge */
    }
    return 1;
}

static int fb_init(u64 base, u32 pitch, u32 w, u32 h, u32 bpp) {
    if (base == 0 || w == 0 || h == 0 || bpp != 32) return 0;
    if (!mmio_map(base, (u64)pitch * h)) return 0;
    fb_base = base;
    fb_pitch = pitch;
    fb_w = w;
    fb_h = h;
    fb_cols = w / 8;
    fb_rows = h / 8;
    if (fb_cols == 0 || fb_rows == 0) { fb_base = 0; return 0; }
    fb_cx = 0;
    fb_cy = 0;
    fb_fill(0, 0, fb_cols * 8, fb_rows * 8, fb_bg);
    return 1;
}

/* Bochs/QEMU stdvga linear framebuffer, used when the loader gave us none. */
static int fb_vbe_setup(void) {
    outw(0x1CE, 0x04); outw(0x1CF, 0x00);      /* disable while reprogramming */
    outw(0x1CE, 0x01); outw(0x1CF, 1024);      /* x resolution */
    outw(0x1CE, 0x02); outw(0x1CF, 768);       /* y resolution */
    outw(0x1CE, 0x03); outw(0x1CF, 32);        /* bits per pixel */
    outw(0x1CE, 0x06); outw(0x1CF, 1024);      /* virtual width */
    outw(0x1CE, 0x07); outw(0x1CF, 768);       /* virtual height */
    outw(0x1CE, 0x04); outw(0x1CF, 0x41);      /* enabled | linear framebuffer */
    u32 vga = 0xFFFFFFFFu;
    for (u32 d = 0; d < 32; d++) {
        if (pci_read32(0, (u8)d, 0, 0) == 0xFFFFFFFFu) continue;
        if ((pci_read32(0, (u8)d, 0, 8) >> 8) == 0x030000u) { vga = d; break; }
    }
    u64 addr = (vga == 0xFFFFFFFFu) ? 0 : (u64)(pci_read32(0, (u8)vga, 0, 0x10) & ~0xFu);
    if (addr == 0) return 0;
    return fb_init(addr, 1024 * 4, 1024, 768, 32);
}

static void fb_boot(u64 multiboot_info, u64 multiboot_magic) {
    if (multiboot_magic == 0x2BADB002ULL && multiboot_info != 0) {
        volatile u32 *info = (volatile u32 *)multiboot_info;
        if ((info[0] & (1u << 12)) != 0) {
            u64 addr = *(volatile u64 *)(multiboot_info + 88);
            u32 pitch = *(volatile u32 *)(multiboot_info + 96);
            u32 w = *(volatile u32 *)(multiboot_info + 100);
            u32 h = *(volatile u32 *)(multiboot_info + 104);
            u32 bpp = *(volatile u8 *)(multiboot_info + 108);
            u32 type = *(volatile u8 *)(multiboot_info + 109);
            if (type == 1 && fb_init(addr, pitch, w, h, bpp)) return;
        }
    }
    fb_vbe_setup();
}

static void fb_report(void) {
    const char *hex = "0123456789abcdef";
    if (fb_base == 0) {
        bloodos_serial_write((const u8 *)"[fb] no linear framebuffer\n", 28);
        return;
    }
    bloodos_serial_write((const u8 *)"[fb] linear framebuffer ", 24);
    for (int i = 15; i >= 0; i--) serial_putc(hex[(fb_base >> (i * 4)) & 0xF]);
    serial_putc(' ');
    for (int i = 3; i >= 0; i--) serial_putc(hex[(fb_w >> (i * 4)) & 0xF]);
    serial_putc('x');
    for (int i = 3; i >= 0; i--) serial_putc(hex[(fb_h >> (i * 4)) & 0xF]);
    serial_putc(' ');
    for (int i = 7; i >= 0; i--) serial_putc(hex[(fb_pitch >> (i * 4)) & 0xF]);
    serial_putc('\n');
}

/* --- NVMe controller (single queue pair, polled) -------------------------- */
/* PCIe registers live behind the 64-bit BAR0 in the 3-4 GiB MMIO window that
 * pdpt[3] maps; queues and one bounce buffer are 4 KiB static arrays so their
 * physical addresses are their own (the kernel runs identity mapped). */

static volatile u32 *nvme_regs = 0;
static u8 nvme_asq[4096] __attribute__((aligned(4096)));
static u8 nvme_acq[4096] __attribute__((aligned(4096)));
static u8 nvme_iosq[2][4096] __attribute__((aligned(4096)));
static u8 nvme_iocq[2][4096] __attribute__((aligned(4096)));
static u8 nvme_buf[4096] __attribute__((aligned(4096)));
static u16 nvme_asq_tail = 0, nvme_acq_head = 0, nvme_acq_phase = 1;
static u16 nvme_iosq_tail[2] = {0, 0}, nvme_iocq_head[2] = {0, 0}, nvme_iocq_phase[2] = {1, 1};
static u32 nvme_stride = 4;
static int nvme_online = 0;
static u64 nvme_nsze = 0;
static u32 nvme_nsid = 1;
static u32 nvme_next_q = 0;       /* rotates sectors over the two IO queue pairs */
#define NVME_IO_QUEUES 2

static int nvme_cmd(u16 qid, u32 opcode, u32 nsid, u64 prp1, u32 cdw10, u32 cdw11, u32 cdw12, u32 *result);

static int nvme_add_io_queue(u32 qid) {
    if (nvme_cmd(0, 0x05, 0, (u64)nvme_iocq[qid - 1], (63u << 16) | qid, 1u | 2u, 0, 0) != 1) return 0;  /* PC | IEN */
    if (nvme_cmd(0, 0x01, 0, (u64)nvme_iosq[qid - 1], (63u << 16) | qid, 1u | (qid << 16), 0, 0) != 1) return 0;
    return 1;
}

static u8 pci_read8(u8 bus, u8 dev, u8 fn, u8 off) {
    outl(0xCF8, 0x80000000u | ((u32)bus << 16) | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return (u8)((inl(0xCFC) >> ((off & 3) * 8)) & 0xFF);
}

static u16 pci_read16(u8 bus, u8 dev, u8 fn, u8 off) {
    outl(0xCF8, 0x80000000u | ((u32)bus << 16) | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    return (u16)((inl(0xCFC) >> ((off & 2) * 8)) & 0xFFFF);
}

static void pci_write32(u8 bus, u8 dev, u8 fn, u8 off, u32 value) {
    outl(0xCF8, 0x80000000u | ((u32)bus << 16) | ((u32)dev << 11) | ((u32)fn << 8) | (off & 0xFC));
    outl(0xCFC, value);
}

static void nvme_doorbell(u16 qid, u16 value, int cq) {
    u64 off = 0x1000 + (u64)(qid * 2 + (cq ? 1 : 0)) * nvme_stride;
    *(volatile u32 *)((u8 *)nvme_regs + off) = value;
}

static int nvme_cmd(u16 qid, u32 opcode, u32 nsid, u64 prp1, u32 cdw10, u32 cdw11, u32 cdw12, u32 *result) {
    u32 q = (qid == 0) ? 0 : (qid - 1);
    volatile u32 *sq = (qid == 0) ? (volatile u32 *)nvme_asq : (volatile u32 *)nvme_iosq[q];
    volatile u32 *cq = (qid == 0) ? (volatile u32 *)nvme_acq : (volatile u32 *)nvme_iocq[q];
    u16 *tail = (qid == 0) ? &nvme_asq_tail : &nvme_iosq_tail[q];
    u16 *head = (qid == 0) ? &nvme_acq_head : &nvme_iocq_head[q];
    u16 *phase = (qid == 0) ? &nvme_acq_phase : &nvme_iocq_phase[q];
    volatile u32 *e = sq + (u32)(*tail) * 16;
    for (u32 i = 0; i < 16; i++) e[i] = 0;
    e[0] = opcode;
    e[1] = nsid;
    e[6] = (u32)(prp1 & 0xFFFFFFFFull);   /* PRP1 is dwords 6-7 */
    e[7] = (u32)(prp1 >> 32);
    e[10] = cdw10;
    e[11] = cdw11;
    e[12] = cdw12;
    *tail = (u16)((*tail + 1) % 64);
    __sync_synchronize();
    nvme_doorbell(qid, *tail, 0);
    for (u64 spin = 0; spin < 40000000ull; spin++) {
        volatile u32 *c = cq + (u32)(*head) * 4;
        u32 dw3 = c[3];
        if (((dw3 >> 16) & 1u) == (u32)(*phase)) {
            u32 status = (dw3 >> 17) & 0x7FFFu;
            if (result) *result = c[0];
            *head = (u16)((*head + 1) % 64);
            if (*head == 0) *phase ^= 1;
            nvme_doorbell(qid, *head, 1);
            return (int)status + 1;   /* 1 = success, else status code + 1 */
        }
    }
    return 0;   /* timed out */
}

/* One sector through the IO queue pair: opcode 0x02 reads, 0x01 writes. The
 * block layer below uses this whenever an NVMe controller came up. */
static int nvme_sector(int write, u64 lba, const u8 *in, u8 *out) {
    if (!nvme_online || lba > 0xFFFFFFFFull) return 0;
    for (u64 i = 0; i < 512; i++) nvme_buf[i] = write ? in[i] : 0;
    __sync_synchronize();
    u32 qid = 1 + (nvme_next_q++ % NVME_IO_QUEUES);
    if (nvme_cmd((u16)qid, write ? 0x01u : 0x02u, nvme_nsid, (u64)nvme_buf, (u32)lba, (u32)(lba >> 32), 0, 0) != 1) return 0;
    if (!write) for (u64 i = 0; i < 512; i++) out[i] = nvme_buf[i];
    return 1;
}

static void nvme_hex32(u32 v);
static volatile u64 nvme_irq_count = 0;
static u8 nvme_msix_cap = 0;
static u8 nvme_msix_dev = 0;

void bloodos_nvme_isr(void) { nvme_irq_count++; }

u64 bloodos_nvme_irqs(void) { return nvme_irq_count; }

static u32 cpuid_apic_id(void) {
    u32 a = 1, b = 0, c = 0, d = 0;
    __asm__ volatile("cpuid" : "+a"(a), "=b"(b), "=c"(c), "=d"(d));
    return (b >> 24) & 0xFFu;
}

/* Walk the PCI capability list for MSI-X and point its first table entry at
 * vector 0x83 on this CPU. The enable bit is set once the IDT gate exists. */
static int nvme_msix_prepare(u8 dev) {
    u16 status = pci_read16(0, dev, 0, 0x06);
    if ((status & 0x10u) == 0) return 0;
    u8 cap = (u8)(pci_read8(0, dev, 0, 0x34) & 0xFCu);
    for (u32 i = 0; i < 48u && cap >= 0x40u; i++) {
        u8 id = pci_read8(0, dev, 0, cap);
        if (id == 0x11u) {
            u32 table = pci_read32(0, dev, 0, (u8)(cap + 4));
            u32 bir = table & 7u;
            u32 off = table & ~7u;
            u32 bar_lo = pci_read32(0, dev, 0, (u8)(0x10 + 4 * bir));
            u64 bar = (u64)(bar_lo & ~0xFu);
            if (((bar_lo >> 1) & 3u) == 2u) bar |= (u64)pci_read32(0, dev, 0, (u8)(0x10 + 4 * bir + 4)) << 32;
            if (!mmio_map(bar, 1u << 21)) return 0;
            volatile u32 *tbl = (volatile u32 *)(bar + off);
            for (u32 e = 0; e < 4u; e++) {
                tbl[e * 4 + 0] = 0xFEE00000u | (cpuid_apic_id() << 12);
                tbl[e * 4 + 1] = 0;
                tbl[e * 4 + 2] = 0x83u;      /* vector 0x83 */
                tbl[e * 4 + 3] = 0;          /* unmasked */
            }
            nvme_msix_cap = cap;
            nvme_msix_dev = dev;
            return 1;
        }
        cap = (u8)(pci_read8(0, dev, 0, (u8)(cap + 1)) & 0xFCu);
    }
    return 0;
}

static void nvme_msix_enable(void) {
    if (nvme_msix_cap == 0) return;
    u16 ctrl = pci_read16(0, nvme_msix_dev, 0, (u8)(nvme_msix_cap + 2));
    ctrl = (u16)((ctrl | 0x8000u) & ~0x4000u);   /* enable, function mask off */
    u32 reg = pci_read32(0, nvme_msix_dev, 0, (u8)(nvme_msix_cap + 2));
    u32 shift = ((nvme_msix_cap + 2) & 2) * 8;
    reg = (reg & ~(0xFFFFu << shift)) | ((u32)ctrl << shift);
    pci_write32(0, nvme_msix_dev, 0, (u8)(nvme_msix_cap + 2), reg);
    u16 rb = pci_read16(0, nvme_msix_dev, 0, (u8)(nvme_msix_cap + 2));
    if ((rb & 0x8000u) != 0) {
        bloodos_serial_puts("[nvme] msi-x enabled, vector 0x83\n");
    } else {
        bloodos_serial_puts("[nvme] msi-x enable failed\n");
    }
}

static void nvme_puts(const char *text) { bloodos_serial_puts(text); }

static void nvme_dec(u64 v) {
    char buf[24];
    int n = 0;
    if (v == 0) { serial_putc('0'); return; }
    while (v != 0 && n < 24) { buf[n++] = (char)('0' + (v % 10)); v /= 10; }
    while (n > 0) serial_putc(buf[--n]);
}

static void nvme_hex32(u32 v) {
    const char *hex = "0123456789abcdef";
    for (int i = 7; i >= 0; i--) serial_putc(hex[(v >> (i * 4)) & 0xF]);
}

static void nvme_boot(void) {
    u32 dev = 0xFFFFFFFFu;
    for (u32 d = 0; d < 32; d++) {
        if (pci_read32(0, (u8)d, 0, 0) == 0xFFFFFFFFu) continue;
        if ((pci_read32(0, (u8)d, 0, 8) >> 8) == 0x010802u) { dev = d; break; }
    }
    if (dev == 0xFFFFFFFFu) {
        nvme_puts("[nvme] no controller\n");
        return;
    }
    pci_write32(0, (u8)dev, 0, 4, pci_read32(0, (u8)dev, 0, 4) | 0x6u);
    u64 bar = (u64)(pci_read32(0, (u8)dev, 0, 0x10) & ~0xFu) | ((u64)pci_read32(0, (u8)dev, 0, 0x14) << 32);
    mmio_map(bar, 1u << 21);
    nvme_regs = (volatile u32 *)bar;
    u32 cap_hi = nvme_regs[1];
    nvme_stride = 4u << (cap_hi & 0xFu);

    nvme_regs[0x14 / 4] &= ~1u;                       /* CC.EN = 0 */
    for (u64 i = 0; i < 20000000ull && (nvme_regs[0x1C / 4] & 1u) != 0; i++) { }
    if ((nvme_regs[0x1C / 4] & 1u) != 0) { nvme_puts("[nvme] controller did not stop\n"); return; }

    nvme_regs[0x24 / 4] = (63u << 16) | 63u;          /* AQA: 64 admin entries each */
    nvme_regs[0x28 / 4] = (u32)(u64)nvme_asq;
    nvme_regs[0x2C / 4] = (u32)((u64)nvme_asq >> 32);
    nvme_regs[0x30 / 4] = (u32)(u64)nvme_acq;
    nvme_regs[0x34 / 4] = (u32)((u64)nvme_acq >> 32);
    nvme_regs[0x14 / 4] = 1u | (6u << 16) | (4u << 20); /* EN, IOSQES=64, IOCQES=16 */
    for (u64 i = 0; i < 20000000ull && (nvme_regs[0x1C / 4] & 1u) == 0; i++) { }
    if ((nvme_regs[0x1C / 4] & 1u) == 0) { nvme_puts("[nvme] controller did not become ready\n"); return; }

    if (nvme_cmd(0, 0x06, 0, (u64)nvme_buf, 1u, 0, 0, 0) != 1) { nvme_puts("[nvme] identify failed\n"); return; }
    for (u32 q = 1; q <= NVME_IO_QUEUES; q++) {
        if (!nvme_add_io_queue(q)) {
            nvme_puts("[nvme] io queue setup failed\n");
            return;
        }
    }

    nvme_puts("[nvme] controller online, bar ");
    nvme_hex32((u32)bar);
    nvme_puts("\n");

    /* Active Namespace ID list (CNS=2): pick the first active namespace. */
    if (nvme_cmd(0, 0x06, 0, (u64)nvme_buf, 2u, 0, 0, 0) == 1) {
        u32 ids[8];
        u32 found = 0;
        for (u32 i = 0; i < 1024u && found < 8u; i++) {
            u32 id = *(volatile u32 *)(nvme_buf + i * 4);
            if (id != 0) ids[found++] = id;
        }
        if (found > 0) nvme_nsid = ids[0];
        nvme_puts("[nvme] active namespaces:");
        for (u32 i = 0; i < found; i++) {
            nvme_puts(" ");
            nvme_dec(ids[i]);
        }
        nvme_puts("\n");
    }

    /* Identify the chosen namespace: NSZE (bytes 0-7) is zero when it is idle. */
    if (nvme_cmd(0, 0x06, nvme_nsid, (u64)nvme_buf, 0, 0, 0, 0) == 1) {
        u64 nsze = *(volatile u64 *)nvme_buf;
        nvme_nsze = nsze;
        nvme_puts("[nvme] namespace ");
        nvme_dec(nvme_nsid);
        nvme_puts(" active, sectors ");
        nvme_dec(nsze);
        nvme_puts("\n");
    }
    if (nvme_msix_prepare((u8)dev)) {
        nvme_puts("[nvme] msi-x vector 0x83 prepared\n");
    }

    if (nvme_cmd(1, 0x02, nvme_nsid, (u64)nvme_buf, 1u, 0, 0, 0) != 1) {
        nvme_puts("[nvme] read failed\n");
        return;
    }
    nvme_online = 1;
    nvme_puts("[nvme] read lba 1: ");
    if (nvme_buf[0] == 'B' && nvme_buf[1] == 'O' && nvme_buf[2] == 'F' && nvme_buf[3] == 'S') {
        nvme_puts("BOFS ok");
    } else {
        nvme_puts("no BOFS magic");
    }
    nvme_puts(", interrupts ");
    nvme_dec(nvme_irq_count);
    nvme_puts("\n");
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

static void fb_putc(char ch);

static void serial_putc(char c) {
    while ((inb(0x3F8 + 5) & 0x20) == 0) { }
    outb(0x3F8, (u8)c);
    fb_putc(c);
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

/* --- PS/2 keyboard (port 0x60/0x64, IRQ1 -> vector 0x21) ------------------ */
static volatile u8 kbd_buf[64];
static volatile u64 kbd_head = 0, kbd_tail = 0;
static volatile u64 kbd_keys = 0; /* scancodes seen */

static const char kbd_map[0x3A] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\',
    'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' '
};

/* scancode set 1, US layout, with the shifted symbols */
static const char kbd_map_up[0x3A] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~', 0, '|',
    'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0, '*', 0, ' '
};

static int kbd_shifted = 0;
static int kbd_ext = 0;

static void kbd_push(char ch) {
    u64 next = (kbd_head + 1) % 64;
    if (next != kbd_tail) { kbd_buf[kbd_head] = (u8)ch; kbd_head = next; }
}

void bloodos_keyboard_isr(void) {
    u8 sc = inb(0x60);
    kbd_keys++;
    if (sc == 0xE0) {
        kbd_ext = 1;
    } else if (kbd_ext) {
        kbd_ext = 0;
        u8 code = sc & 0x7F;
        if ((sc & 0x80) == 0) {
            if (code == 0x1C) kbd_push('\n');      /* keypad enter */
            else if (code == 0x35) kbd_push('/');   /* keypad slash */
            else if (code == 0x37) kbd_push('*');   /* keypad asterisk */
            else if (code == 0x4B) kbd_push('\b'); /* cursor left: backspace */
            else if (code == 0x4D) kbd_push(' ');   /* cursor right: space */
        }
    } else if ((sc & 0x80) != 0) {
        u8 code = sc & 0x7F;
        if (code == 0x2A || code == 0x36) kbd_shifted = 0;
    } else if (sc == 0x2A || sc == 0x36) {
        kbd_shifted = 1;
    } else if (sc < 0x3A) {
        char ch = kbd_shifted ? kbd_map_up[sc] : kbd_map[sc];
        if (ch != 0) kbd_push(ch);
    }
    outb(0x20, 0x20); /* master PIC EOI */
}

u64 bloodos_kbd_keys(void) { return kbd_keys; }

/* --- xHCI USB HID keyboard (polled) --------------------------------------- */
/* Finds the xHCI controller on PCI, brings it up with one command ring, one
 * event ring and a device context array, enumerates the first keyboard in
 * boot protocol and decodes its 8-byte reports into the same key ring the PS/2
 * driver feeds. Nothing here is interrupt driven: bloodos_serial_getc() polls. */

typedef struct {
    u32 slot;
    u32 root_port;
    u32 route;
    u32 speed;
    u32 dci;
    u32 ep0_idx;
    u32 ep0_cycle;
    u8 *ep0_ring;
    u8 *ctx;
} xhci_dev_t;

static volatile u8 *xhci_cap = 0;
static volatile u8 *xhci_op = 0;
static volatile u8 *xhci_rt = 0;
static u32 xhci_dboff = 0;
static u32 xhci_ports = 0;   /* root ports reported by HCSPARAMS1 */
static u32 xhci_cs = 32;     /* context size: 32 or 64 bytes (HCCPARAMS1.CSZ) */
static u32 xhci_cmd_cycle = 1, xhci_cmd_idx = 0;
static u32 xhci_evt_cycle = 1, xhci_evt_idx = 0;
static u32 xhci_kbd_cycle = 1, xhci_kbd_idx = 0;
static u32 xhci_last_dw3 = 0;
static u8 xhci_kbd_prev[6];
static int xhci_kbd_online = 0;
static int xhci_kbd_reports = 0;
static xhci_dev_t xhci_kbd_dev;
static xhci_dev_t xhci_hub_dev;
static int xhci_hub_online = 0;
static u32 xhci_hub_ports = 0;
static u32 xhci_hub_root = 0;

static u8 xhci_cmd_ring[4096] __attribute__((aligned(4096)));
static u8 xhci_evt_ring[4096] __attribute__((aligned(4096)));
static u8 xhci_erst[64] __attribute__((aligned(64)));
static u8 xhci_dcbaa[4096] __attribute__((aligned(4096)));
static u8 xhci_kbd_ctx[1024] __attribute__((aligned(64)));
static u8 xhci_hub_ctx[1024] __attribute__((aligned(64)));
static u8 xhci_in_ctx[1024] __attribute__((aligned(64)));
static u8 xhci_ep0_ring[4096] __attribute__((aligned(4096)));
static u8 xhci_hub_ep0_ring[4096] __attribute__((aligned(4096)));
static u8 xhci_kbd_ring[4096] __attribute__((aligned(4096)));
static u8 xhci_buf[4096] __attribute__((aligned(64)));
static u8 xhci_kbd_buf[64] __attribute__((aligned(64)));

#define XR32(base, off) (*(volatile u32 *)((u8 *)(base) + (off)))
#define XW32(base, off, v) (*(volatile u32 *)((u8 *)(base) + (off)) = (v))
#define XW64(base, off, v) (*(volatile u64 *)((u8 *)(base) + (off)) = (v))

static void xhci_zbuf(u8 *p, u32 n) { for (u32 i = 0; i < n; i++) p[i] = 0; }

/* HID boot-protocol usage -> ASCII, unshifted and shifted */
static char hid_char(u8 usage, int shift) {
    if (usage >= 0x04 && usage <= 0x1D) {
        char c = (char)('a' + (usage - 0x04));
        return shift ? (char)(c - 32) : c;
    }
    static const char plain[] = "1234567890";
    static const char shifted[] = "!@#$%^&*()";
    if (usage >= 0x1E && usage <= 0x27) return shift ? shifted[usage - 0x1E] : plain[usage - 0x1E];
    if (usage == 0x28) return '\n';
    if (usage == 0x29) return 27;
    if (usage == 0x2A) return '\b';
    if (usage == 0x2B) return '\t';
    if (usage == 0x2C) return ' ';
    switch (usage) {
        case 0x2D: return shift ? '_' : '-';
        case 0x2E: return shift ? '+' : '=';
        case 0x2F: return shift ? '{' : '[';
        case 0x30: return shift ? '}' : ']';
        case 0x31: return shift ? '|' : '\\';
        case 0x32: return shift ? '~' : '#';
        case 0x33: return shift ? ':' : ';';
        case 0x34: return shift ? '"' : 39;
        case 0x35: return shift ? '~' : 96;
        case 0x36: return shift ? '<' : ',';
        case 0x37: return shift ? '>' : '.';
        case 0x38: return shift ? '?' : '/';
    }
    return 0;
}

static void xhci_kbd_decode(void) {
    int shift = (xhci_kbd_buf[0] & 0x22) != 0;
    if (xhci_kbd_reports == 0) {
        bloodos_serial_puts("[usb] HID report received\n");
    }
    xhci_kbd_reports++;
    for (u32 i = 0; i < 6; i++) {
        u8 usage = xhci_kbd_buf[2 + i];
        if (usage == 0) continue;
        int seen = 0;
        for (u32 j = 0; j < 6; j++) {
            if (xhci_kbd_prev[j] == usage) seen = 1;
        }
        if (!seen) {
            char ch = hid_char(usage, shift);
            if (ch != 0) kbd_push(ch);
            kbd_keys++;
        }
    }
    for (u32 i = 0; i < 6; i++) xhci_kbd_prev[i] = xhci_kbd_buf[2 + i];
}

/* Event ring: returns the next event, advancing the dequeue pointer. */
static int xhci_event(u32 *type, u32 *dw0, u32 *dw2, u32 *dw3) {
    for (u32 spins = 0; spins < 400000u; spins++) {
        volatile u32 *e = (volatile u32 *)(xhci_evt_ring + xhci_evt_idx * 16);
        u32 d3 = e[3];
        if ((d3 & 1u) == xhci_evt_cycle) {
            *type = (d3 >> 10) & 0x3Fu;
            *dw0 = e[0];
            *dw2 = e[2];
            *dw3 = d3;
            xhci_evt_idx++;
            if (xhci_evt_idx >= 256) { xhci_evt_idx = 0; xhci_evt_cycle ^= 1; }
            XW64(xhci_rt, 0x20 + 0x18, (u64)(xhci_evt_ring + xhci_evt_idx * 16) | 8ull);
            return 1;
        }
    }
    return 0;
}

static void xhci_kbd_arm(void);

/* Wait for one event of the wanted type, servicing keyboard transfers that
 * show up in the meantime. `slot` of 0 accepts any slot. */
static int xhci_event_wait(u32 want, u32 slot, u32 *dw0, u32 *dw2, u32 *dw3) {
    for (u32 tries = 0; tries < 32; tries++) {
        u32 ty = 0, d0 = 0, d2 = 0, d3 = 0;
        if (!xhci_event(&ty, &d0, &d2, &d3)) return 0;
        if (ty == want && (slot == 0 || ((d3 >> 24) & 0xFFu) == slot)) {
            *dw0 = d0;
            *dw2 = d2;
            *dw3 = d3;
            return 1;
        }
        if (ty == 32 && xhci_kbd_online && ((d3 >> 24) & 0xFFu) == xhci_kbd_dev.slot &&
            ((d3 >> 16) & 0x1Fu) == xhci_kbd_dev.dci) {
            xhci_kbd_decode();
            xhci_kbd_arm();
        }
    }
    return 0;
}

static int xhci_cmd(u32 d0, u32 d1, u32 d2, u32 type, u32 slot, u32 *completion) {
    volatile u32 *t = (volatile u32 *)(xhci_cmd_ring + xhci_cmd_idx * 16);
    t[0] = d0;
    t[1] = d1;
    t[2] = d2;
    t[3] = (type << 10) | ((slot & 0xFFu) << 24) | xhci_cmd_cycle;
    __sync_synchronize();
    xhci_cmd_idx++;
    if (xhci_cmd_idx >= 256) { xhci_cmd_idx = 0; xhci_cmd_cycle ^= 1; }
    XW32(xhci_cap, xhci_dboff, 0);
    u32 dw0 = 0, dw2 = 0, dw3 = 0;
    if (!xhci_event_wait(33u, 0, &dw0, &dw2, &dw3)) return 0;
    if (completion) *completion = (dw2 >> 24) & 0xFFu;
    xhci_last_dw3 = dw3;
    return 1;
}

static void xhci_kbd_arm(void) {
    if (xhci_kbd_idx >= 254u) {
        volatile u32 *l = (volatile u32 *)(xhci_kbd_ring + 254 * 16);
        l[0] = (u32)((u64)xhci_kbd_ring & 0xFFFFFFFFull);
        l[1] = (u32)((u64)xhci_kbd_ring >> 32);
        l[2] = 0;
        l[3] = (6u << 10) | (1u << 1) | xhci_kbd_cycle;   /* Link TRB, toggle cycle */
        xhci_kbd_idx = 0;
        xhci_kbd_cycle ^= 1;
    }
    volatile u32 *t = (volatile u32 *)(xhci_kbd_ring + xhci_kbd_idx * 16);
    t[0] = (u32)((u64)xhci_kbd_buf & 0xFFFFFFFFull);
    t[1] = (u32)((u64)xhci_kbd_buf >> 32);
    t[2] = 8;
    t[3] = (1u << 10) | (1u << 5) | xhci_kbd_cycle;
    __sync_synchronize();
    XW32(xhci_cap, xhci_dboff + 4 * xhci_kbd_dev.slot, xhci_kbd_dev.dci);
    xhci_kbd_idx++;
}

static void xhci_ep0_push(xhci_dev_t *d, u32 d0, u32 d1, u32 d2, u32 dw3) {
    if (d->ep0_idx >= 254u) {
        volatile u32 *l = (volatile u32 *)(d->ep0_ring + 254 * 16);
        l[0] = (u32)((u64)d->ep0_ring & 0xFFFFFFFFull);
        l[1] = (u32)((u64)d->ep0_ring >> 32);
        l[2] = 0;
        l[3] = (6u << 10) | (1u << 1) | d->ep0_cycle;
        d->ep0_idx = 0;
        d->ep0_cycle ^= 1;
    }
    volatile u32 *t = (volatile u32 *)(d->ep0_ring + d->ep0_idx * 16);
    t[0] = d0;
    t[1] = d1;
    t[2] = d2;
    t[3] = dw3 | d->ep0_cycle;
    d->ep0_idx++;
}

static int xhci_control(xhci_dev_t *d, u8 reqtype, u8 req, u16 val, u16 idx, u16 len, void *buf, int dir_in) {
    u32 w0 = (u32)reqtype | ((u32)req << 8) | ((u32)val << 16);
    u32 w1 = (u32)idx | ((u32)len << 16);
    u32 trt = (len == 0) ? 0u : (dir_in ? 2u : 3u);
    xhci_ep0_push(d, w0, w1, 8, (2u << 10) | (trt << 16) | (1u << 6));
    if (len != 0) {
        xhci_ep0_push(d, (u32)((u64)buf & 0xFFFFFFFFull), (u32)((u64)buf >> 32), len,
                      (3u << 10) | (dir_in ? (1u << 16) : 0u));
    }
    u32 status_dir = (len == 0 || !dir_in) ? (1u << 16) : 0u;
    xhci_ep0_push(d, 0, 0, 0, (4u << 10) | status_dir | (1u << 5));
    __sync_synchronize();
    XW32(xhci_cap, xhci_dboff + 4 * d->slot, 1u);
    for (u32 tries = 0; tries < 4; tries++) {
        u32 dw0 = 0, dw2 = 0, dw3 = 0;
        if (!xhci_event_wait(32u, d->slot, &dw0, &dw2, &dw3)) return 0;
        u32 code = (dw2 >> 24) & 0xFFu;
        if (code == 1u || code == 13u) return 1;
    }
    return 0;
}

static int xhci_address_device(xhci_dev_t *d) {
    xhci_zbuf(xhci_in_ctx, 1024);
    XW32(xhci_in_ctx, 4, 3u);
    volatile u32 *slot = (volatile u32 *)(xhci_in_ctx + xhci_cs);
    slot[0] = (d->route & 0xFFFFFu) | (d->speed << 20) | (1u << 27);
    slot[1] = d->root_port << 16;
    volatile u32 *ep0 = (volatile u32 *)(xhci_in_ctx + xhci_cs * 2);
    u32 mps0 = (d->speed == 3u) ? 64u : 8u;   /* high speed defaults to 64 */
    ep0[1] = (3u << 1) | (4u << 3) | (mps0 << 16);
    ep0[2] = (u32)((u64)d->ep0_ring | 1ull);
    ep0[3] = (u32)((u64)d->ep0_ring >> 32);
    ep0[4] = 8;
    return xhci_cmd((u32)((u64)xhci_in_ctx & 0xFFFFFFFFull), (u32)((u64)xhci_in_ctx >> 32), 0, 11u, d->slot, 0);
}

static int xhci_update_ep0(xhci_dev_t *d, u32 mps) {
    xhci_zbuf(xhci_in_ctx, 1024);
    XW32(xhci_in_ctx, 4, 3u);
    volatile u32 *slot = (volatile u32 *)(xhci_in_ctx + xhci_cs);
    slot[0] = (d->route & 0xFFFFFu) | (d->speed << 20) | (1u << 27);
    slot[1] = d->root_port << 16;
    volatile u32 *ep0 = (volatile u32 *)(xhci_in_ctx + xhci_cs * 2);
    ep0[1] = (3u << 1) | (4u << 3) | (mps << 16);
    ep0[2] = (u32)((u64)d->ep0_ring | 1ull);
    ep0[3] = (u32)((u64)d->ep0_ring >> 32);
    ep0[4] = 8;
    return xhci_cmd((u32)((u64)xhci_in_ctx & 0xFFFFFFFFull), (u32)((u64)xhci_in_ctx >> 32), 0, 13u, d->slot, 0);
}

static int xhci_event_poll(u32 *type, u32 *dw0, u32 *dw2, u32 *dw3) {
    volatile u32 *e = (volatile u32 *)(xhci_evt_ring + xhci_evt_idx * 16);
    u32 d3 = e[3];
    if ((d3 & 1u) != xhci_evt_cycle) return 0;
    *type = (d3 >> 10) & 0x3Fu;
    *dw0 = e[0];
    *dw2 = e[2];
    *dw3 = d3;
    xhci_evt_idx++;
    if (xhci_evt_idx >= 256) { xhci_evt_idx = 0; xhci_evt_cycle ^= 1; }
    XW64(xhci_rt, 0x20 + 0x18, (u64)(xhci_evt_ring + xhci_evt_idx * 16) | 8ull);
    return 1;
}

static int xhci_controller_init(u32 *max_ports) {
    u32 caplen = (u32)xhci_cap[0];
    u32 hcsp1 = XR32(xhci_cap, 4);
    u32 slots = hcsp1 & 0xFFu;
    u32 ports = (hcsp1 >> 24) & 0xFFu;
    /* Contexts stay 32 bytes: QEMU models the input/output context with 32-byte
     * strides even when HCCPARAMS1.CSZ says 64 (and CSZ=0 devices agree). */
    xhci_cs = 32u;
    xhci_dboff = XR32(xhci_cap, 0x14);
    u32 rtoff = XR32(xhci_cap, 0x18);
    xhci_op = xhci_cap + caplen;
    xhci_rt = xhci_cap + rtoff;

    XW32(xhci_op, 0x00, XR32(xhci_op, 0x00) & ~1u);      /* stop */
    for (u32 i = 0; i < 200000u; i++) {
        if ((XR32(xhci_op, 0x04) & 1u) != 0) break;
    }
    if ((XR32(xhci_op, 0x04) & 1u) == 0) return 0;
    XW32(xhci_op, 0x00, XR32(xhci_op, 0x00) | 2u);       /* reset */
    for (u32 i = 0; i < 2000000u; i++) {
        if ((XR32(xhci_op, 0x00) & 2u) == 0) break;
    }
    for (u32 i = 0; i < 2000000u; i++) {
        if ((XR32(xhci_op, 0x04) & 0x800u) == 0) break;
    }
    xhci_zbuf(xhci_cmd_ring, 4096);
    xhci_zbuf(xhci_evt_ring, 4096);
    xhci_zbuf(xhci_dcbaa, 4096);
    xhci_zbuf(xhci_erst, 64);
    *(volatile u64 *)(xhci_erst + 0) = (u64)xhci_evt_ring;
    *(volatile u32 *)(xhci_erst + 8) = 256;
    XW32(xhci_op, 0x38, slots < 8u ? slots : 8u);        /* CONFIG.MaxSlotsEn */
    XW64(xhci_op, 0x30, (u64)xhci_dcbaa);                /* DCBAAP */
    XW64(xhci_op, 0x18, (u64)xhci_cmd_ring | 1ull);      /* CRCR */
    XW32(xhci_rt, 0x20 + 0x08, 1u);                      /* ERSTSZ */
    XW64(xhci_rt, 0x20 + 0x10, (u64)xhci_erst);          /* ERSTBA */
    XW64(xhci_rt, 0x20 + 0x18, (u64)xhci_evt_ring);      /* ERDP */
    XW32(xhci_op, 0x00, XR32(xhci_op, 0x00) | 1u);       /* run */
    for (u32 i = 0; i < 2000000u; i++) {
        if ((XR32(xhci_op, 0x04) & 0x800u) == 0) break;
    }
    *max_ports = ports;
    return 1;
}

static u32 xhci_port_sc(u32 p) { return XR32(xhci_op, 0x400 + 0x10 * (p - 1)); }

static int xhci_port_reset(u32 p) {
    u32 off = 0x400 + 0x10 * (p - 1);
    u32 sc = XR32(xhci_op, off);
    if ((sc & 1u) == 0) return 0;
    XW32(xhci_op, off, sc | (1u << 4));
    for (u32 i = 0; i < 2000000u; i++) {
        if ((XR32(xhci_op, off) & (1u << 4)) == 0) break;
    }
    return 1;
}

static void xhci_slot_disable(u32 slot) {
    u32 comp = 0;
    if (slot != 0) xhci_cmd(0, 0, 0, 10u, slot, &comp);
}

/* Reset a root port and enumerate whatever is plugged into it: address the
 * device, read its descriptors and either arm its HID boot keyboard interrupt
 * endpoint or, for a USB hub, remember its slot for downstream traversal.
 * `route` is the non-zero path below the root port (0 = directly attached). */
static void xhci_attach(u32 root_port, u32 route, u32 speed, int as_hub) {
    xhci_dev_t *d = as_hub ? &xhci_hub_dev : &xhci_kbd_dev;
    d->root_port = root_port;
    d->route = route;
    d->speed = speed;
    d->dci = 0;
    d->ep0_idx = 0;
    d->ep0_cycle = 1;
    d->ep0_ring = as_hub ? xhci_hub_ep0_ring : xhci_ep0_ring;
    d->ctx = as_hub ? xhci_hub_ctx : xhci_kbd_ctx;
    xhci_zbuf(d->ep0_ring, 4096);
    xhci_zbuf(d->ctx, 1024);
    if (!as_hub) {
        xhci_zbuf(xhci_kbd_ring, 4096);
        xhci_kbd_idx = 0;
        xhci_kbd_cycle = 1;
        xhci_kbd_reports = 0;
        for (u32 i = 0; i < 6; i++) xhci_kbd_prev[i] = 0;
    }

    u32 comp = 0;
    if (!xhci_cmd(0, 0, 0, 9u, 0, &comp) || comp != 1u) {
        bloodos_serial_puts("[usb] enable slot failed\n");
        return;
    }
    d->slot = (xhci_last_dw3 >> 24) & 0xFFu;
    if (d->slot == 0) {
        bloodos_serial_puts("[usb] enable slot returned 0\n");
        return;
    }
    *(volatile u64 *)(xhci_dcbaa + d->slot * 8) = (u64)d->ctx;
    if (!xhci_address_device(d)) {
        bloodos_serial_puts("[usb] address device failed\n");
        xhci_slot_disable(d->slot);
        d->slot = 0;
        return;
    }
    if (!xhci_control(d, 0x80, 6, 0x0100, 0, 8, xhci_buf, 1)) {
        bloodos_serial_puts("[usb] device descriptor read failed\n");
        xhci_slot_disable(d->slot);
        d->slot = 0;
        return;
    }
    u32 mps = xhci_buf[7];
    if (mps != 8u && mps != 0u) xhci_update_ep0(d, mps);
    if (!xhci_control(d, 0x80, 6, 0x0100, 0, 18, xhci_buf, 1)) {
        bloodos_serial_puts("[usb] device descriptor read failed\n");
        xhci_slot_disable(d->slot);
        d->slot = 0;
        return;
    }
    if (xhci_buf[4] == 0x09u && !as_hub) {
        /* USB hub: the control ring has to be the hub's own from the start, so
         * drop this slot and enumerate the port again as a hub. */
        xhci_slot_disable(d->slot);
        d->slot = 0;
        xhci_attach(root_port, route, speed, 1);
        return;
    }
    if (as_hub) {
        u8 hd[16];
        xhci_zbuf(hd, 16);
        if (!xhci_control(d, 0xA0, 6, 0x2900, 0, 9, hd, 1)) {
            bloodos_serial_puts("[usb] hub descriptor read failed\n");
            xhci_slot_disable(d->slot);
            d->slot = 0;
            return;
        }
        u32 n = hd[2];
        if (n > 15u) n = 15u;
        xhci_hub_ports = n;
        for (u32 hp = 1; hp <= n; hp++) {
            xhci_control(d, 0x23, 3, 8, (u16)hp, 0, 0, 0);   /* SetPortFeature PORT_POWER */
        }
        xhci_hub_online = 1;
        xhci_hub_root = root_port;
        bloodos_serial_puts("[usb] hub online, downstream ports: ");
        char nb[4];
        if (n >= 10u) { nb[0] = (char)('0' + n / 10u); nb[1] = (char)('0' + n % 10u); nb[2] = 0; }
        else { nb[0] = (char)('0' + n); nb[1] = 0; }
        nb[3] = 0;
        bloodos_serial_puts(nb);
        bloodos_serial_puts("\n");
        return;
    }
    if (!xhci_control(d, 0x80, 6, 0x0200, 0, 9, xhci_buf, 1)) {
        bloodos_serial_puts("[usb] config descriptor read failed\n");
        xhci_slot_disable(d->slot);
        d->slot = 0;
        return;
    }
    u32 total = (u32)xhci_buf[2] | ((u32)xhci_buf[3] << 8);
    if (total > 512u) total = 512u;
    if (total < 9u) {
        bloodos_serial_puts("[usb] config descriptor too short\n");
        xhci_slot_disable(d->slot);
        d->slot = 0;
        return;
    }
    if (!xhci_control(d, 0x80, 6, 0x0200, 0, (u16)total, xhci_buf, 1)) {
        bloodos_serial_puts("[usb] config descriptor read failed\n");
        xhci_slot_disable(d->slot);
        d->slot = 0;
        return;
    }
    u32 off = 0, iface = 0, ep_addr = 0, ep_mps = 0, ep_interval = 0, is_kbd = 0, cfgval = xhci_buf[5];
    while (off + 2 <= total) {
        u32 len = xhci_buf[off];
        u32 ty = xhci_buf[off + 1];
        if (len == 0 || off + len > total) break;
        if (ty == 4u) {
            iface = xhci_buf[off + 2];
            is_kbd = (xhci_buf[off + 5] == 3u && xhci_buf[off + 6] == 1u && xhci_buf[off + 7] == 1u) ? 1u : 0u;
        } else if (ty == 5u && is_kbd) {
            if ((xhci_buf[off + 2] & 0x80u) != 0 && (xhci_buf[off + 3] & 3u) == 3u) {
                ep_addr = xhci_buf[off + 2];
                ep_mps = (u32)xhci_buf[off + 4] | ((u32)xhci_buf[off + 5] << 8);
                ep_interval = xhci_buf[off + 6];
            }
        }
        off += len;
    }
    if (ep_addr == 0) {
        bloodos_serial_puts("[usb] no HID boot keyboard interface\n");
        xhci_slot_disable(d->slot);
        d->slot = 0;
        return;
    }
    xhci_control(d, 0x00, 9, (u16)cfgval, 0, 0, 0, 0);        /* SET_CONFIGURATION */
    xhci_control(d, 0x21, 0x0A, 0, (u16)iface, 0, 0, 0);      /* SET_IDLE */
    xhci_control(d, 0x21, 0x0B, 0, (u16)iface, 0, 0, 0);      /* SET_PROTOCOL (boot) */

    d->dci = ((u32)(ep_addr & 0x0Fu) * 2u) + (((ep_addr & 0x80u) != 0) ? 1u : 0u);
    xhci_zbuf(xhci_in_ctx, 1024);
    XW32(xhci_in_ctx, 4, 1u | (1u << d->dci));
    volatile u32 *slot = (volatile u32 *)(xhci_in_ctx + xhci_cs);
    slot[0] = (d->route & 0xFFFFFu) | (d->speed << 20) | (d->dci << 27);
    slot[1] = d->root_port << 16;
    volatile u32 *ep = (volatile u32 *)(xhci_in_ctx + xhci_cs * (d->dci + 1));
    ep[0] = (ep_interval & 0xFFu) << 16;
    ep[1] = (3u << 1) | (7u << 3) | ((ep_mps & 0x7FFu) << 16);
    ep[2] = (u32)((u64)xhci_kbd_ring | 1ull);
    ep[3] = (u32)((u64)xhci_kbd_ring >> 32);
    ep[4] = 8;
    if (!xhci_cmd((u32)((u64)xhci_in_ctx & 0xFFFFFFFFull), (u32)((u64)xhci_in_ctx >> 32), 0, 12u, d->slot, &comp) || comp != 1u) {
        bloodos_serial_puts("[usb] configure endpoint failed\n");
        xhci_slot_disable(d->slot);
        d->slot = 0;
        return;
    }
    xhci_kbd_online = 1;
    xhci_kbd_arm();
    bloodos_serial_puts("[usb] xHCI keyboard online\n");
}

/* Poll the downstream ports of the enumerated hub: a connected port gets a
 * port reset and a device behind it is enumerated with a route string. */
static void xhci_hub_scan(void) {
    if (!xhci_hub_online || xhci_kbd_online) return;
    for (u32 p = 1; p <= xhci_hub_ports; p++) {
        u8 st[4];
        xhci_zbuf(st, 4);
        if (!xhci_control(&xhci_hub_dev, 0xA3, 0, 0, (u16)p, 4, st, 1)) { bloodos_serial_puts("[usb] hub status read failed\n"); return; }
        u32 s = (u32)st[0] | ((u32)st[1] << 8);
        if ((s & 1u) == 0) continue;
        xhci_control(&xhci_hub_dev, 0x23, 3, 4, (u16)p, 0, 0, 0);      /* SetPortFeature PORT_RESET */
        for (u32 i = 0; i < 200000u; i++) {
            u8 r[4];
            if (!xhci_control(&xhci_hub_dev, 0xA3, 0, 0, (u16)p, 4, r, 1)) break;
            if ((((u32)r[0] | ((u32)r[1] << 8)) & (1u << 4)) == 0) break;
        }
        u32 sb = (s >> 9) & 3u;
        u32 speed = (sb == 2u) ? 3u : (sb == 1u ? 2u : 1u);
        bloodos_serial_puts("[usb] device on hub port, enumerating\n");
        xhci_attach(xhci_hub_dev.root_port, p, speed, 0);
        if (xhci_kbd_online) {
            bloodos_serial_puts("[usb] keyboard behind hub\n");
            return;
        }
    }
}

/* Hot-plug: watch PORTSC connect status on the root ports. A disconnect drops
 * the keyboard and disables its slot; a reconnect re-enumerates the port. */
static void xhci_hotplug(void) {
    if (xhci_cap == 0 || xhci_ports == 0) return;
    if (xhci_kbd_online) {
        u32 rp = xhci_kbd_dev.root_port;
        u32 sc = xhci_port_sc(rp);
        if ((sc & (1u << 17)) != 0) XW32(xhci_op, 0x400 + 0x10 * (rp - 1), sc);   /* clear CSC */
        if ((sc & 1u) == 0) {
            xhci_kbd_online = 0;
            xhci_slot_disable(xhci_kbd_dev.slot);
            xhci_kbd_dev.slot = 0;
            bloodos_serial_puts("[usb] keyboard disconnected\n");
        }
        return;
    }
    if (xhci_hub_online) { xhci_hub_scan(); if (xhci_kbd_online) return; }
    for (u32 p = 1; p <= xhci_ports; p++) {
        if (xhci_hub_online && p == xhci_hub_root) continue;
        u32 sc = xhci_port_sc(p);
        if ((sc & 1u) == 0) continue;
        if ((sc & (1u << 17)) != 0) XW32(xhci_op, 0x400 + 0x10 * (p - 1), sc);
        bloodos_serial_puts("[usb] device connected, re-enumerating\n");
        xhci_attach(p, 0, (sc >> 10) & 0xFu, 0);
        if (xhci_kbd_online) break;
    }
}

static void xhci_kbd_poll(void) {
    if (xhci_cap == 0) return;
    xhci_hotplug();
    if (!xhci_kbd_online) return;
    u32 ty = 0, d0 = 0, d2 = 0, d3 = 0;
    while (xhci_event_poll(&ty, &d0, &d2, &d3)) {
        if (ty == 32 && ((d3 >> 24) & 0xFFu) == xhci_kbd_dev.slot &&
            ((d3 >> 16) & 0x1Fu) == xhci_kbd_dev.dci) {
            xhci_kbd_decode();
            xhci_kbd_arm();
        }
    }
}

static void xhci_kbd_boot(void) {
    u32 dev = 0xFFFFFFFFu;
    for (u32 d = 0; d < 32; d++) {
        if (pci_read32(0, (u8)d, 0, 0) == 0xFFFFFFFFu) continue;
        if ((pci_read32(0, (u8)d, 0, 8) >> 8) == 0x0C0330u) { dev = d; break; }
    }
    if (dev == 0xFFFFFFFFu) {
        bloodos_serial_puts("[usb] no xHCI controller\n");
        return;
    }
    pci_write32(0, (u8)dev, 0, 4, pci_read32(0, (u8)dev, 0, 4) | 0x6u);
    u64 bar = (u64)(pci_read32(0, (u8)dev, 0, 0x10) & ~0xFu) | ((u64)pci_read32(0, (u8)dev, 0, 0x14) << 32);
    mmio_map(bar, 1u << 21);
    xhci_cap = (volatile u8 *)bar;
    u32 ports = 0;
    if (!xhci_controller_init(&ports)) {
        bloodos_serial_puts("[usb] xHCI controller bring-up failed\n");
        return;
    }
    xhci_ports = ports;
    for (u32 p = 1; p <= ports; p++) {
        u32 sc = xhci_port_sc(p);
        if ((sc & 1u) != 0) {
            if (!xhci_port_reset(p)) continue;
            xhci_attach(p, 0, (xhci_port_sc(p) >> 10) & 0xFu, 0);
            if (xhci_kbd_online || xhci_hub_online) break;
        }
    }
    if (xhci_hub_online) xhci_hub_scan();
    if (!xhci_kbd_online) bloodos_serial_puts("[usb] no USB keyboard attached yet (hot-plug armed)\n");
}


/* --- e1000 network interface (polled) -------------------------------------- */
/* The boundary brings an Intel 82540EM up: PCI scan for class 0x020000, BAR0
 * MMIO, reset, MAC from the EEPROM, RX and TX descriptor rings. Sending and
 * receiving are pure polling from the shell; there is no TCP/IP stack. */

static spinlock_t net_lock = { 0 };
static void idt_set_gate(u8 vec, void (*handler)(void));
extern void isr_eth(void);
static volatile u8 *e1000_mmio = 0;
static u8 e1000_mac[6];
static int e1000_online = 0;
static u64 e1000_tx_count = 0, e1000_rx_count = 0;
static u8 e1000_rx_desc[8 * 16] __attribute__((aligned(16)));
static u8 e1000_tx_desc[8 * 16] __attribute__((aligned(16)));
static u8 e1000_rx_buf[8][2048] __attribute__((aligned(16)));
static u8 e1000_tx_buf[8][2048] __attribute__((aligned(16)));
static u32 e1000_rx_tail = 0;
static u32 e1000_tx_tail = 0;

#define E1000_W32(off, v) (*(volatile u32 *)(e1000_mmio + (off)) = (v))
#define E1000_R32(off) (*(volatile u32 *)(e1000_mmio + (off)))

static u16 e1000_eeprom(u32 addr) {
    E1000_W32(0x0014, 1u | (addr << 8));
    for (u32 i = 0; i < 100000u; i++) {
        u32 v = E1000_R32(0x0014);
        if ((v & 0x10u) != 0) return (u16)(v >> 16);
    }
    return 0;
}

static void net_puts(const char *text) { bloodos_serial_puts(text); }
static void net_puts_char(char c) {
    char b[2];
    b[0] = c;
    b[1] = 0;
    bloodos_serial_puts(b);
}


static void net_mac(const u8 *mac) {
    const char *hex = "0123456789abcdef";
    for (int i = 0; i < 6; i++) {
        serial_putc(hex[(mac[i] >> 4) & 0xF]);
        serial_putc(hex[mac[i] & 0xF]);
        if (i != 5) serial_putc(':');
    }
}

static void e1000_tx_setup(u32 i) {
    volatile u32 *d = (volatile u32 *)(e1000_tx_desc + i * 16);
    d[0] = (u32)((u64)e1000_tx_buf[i] & 0xFFFFFFFFull);
    d[1] = (u32)((u64)e1000_tx_buf[i] >> 32);
    d[2] = 0;
    d[3] = 0;
}

static int net_tx(const u8 *frame, u32 len) {
    if (!e1000_online || len > 2000) return 0;
    u32 i = e1000_tx_tail;
    for (u32 k = 0; k < len; k++) e1000_tx_buf[i][k] = frame[k];
    volatile u8 *d = (volatile u8 *)(e1000_tx_desc + i * 16);
    *(volatile u32 *)(d + 0) = (u32)((u64)e1000_tx_buf[i] & 0xFFFFFFFFull);
    *(volatile u32 *)(d + 4) = (u32)((u64)e1000_tx_buf[i] >> 32);
    *(volatile u16 *)(d + 8) = (u16)len;
    d[11] = 0x0B;   /* cmd: EOP | IFCS | RS */
    d[12] = 0;      /* status */
    __sync_synchronize();
    e1000_tx_tail = (i + 1) % 8;
    E1000_W32(0x3818, e1000_tx_tail);
    for (u32 spin = 0; spin < 2000000u; spin++) {
        /* the descriptor is done when the device marks DD or has advanced TDH */
        if ((d[12] & 1) != 0 || E1000_R32(0x3810) == e1000_tx_tail) {
            e1000_tx_count++;
            return 1;
        }
    }
    return 0;
}

/* Received frames land in this software queue: the e1000 receive interrupt
 * drains the descriptor ring into it, and net_rx pops from it. */
#define NET_RXQ 12
static u8 net_rxq[NET_RXQ][2048];
static volatile u32 net_rxq_len[NET_RXQ];
static volatile u32 net_rxq_head = 0, net_rxq_tail = 0;
static volatile u64 net_irq_count = 0;
static volatile u64 net_tx_irqs = 0;
static volatile u64 net_rx_dropped = 0;
static volatile u64 net_rx_polled = 0;

/* Move every completed descriptor from the ring into the software queue. Safe
 * from the interrupt handler and from net_rx (which masks interrupts). */
static void e1000_drain_rx(void) {
    if (!e1000_online) return;
    for (;;) {
        volatile u8 *d = (volatile u8 *)(e1000_rx_desc + e1000_rx_tail * 16);
        if ((d[12] & 1) == 0) break;
        u32 len = (u32)d[8] | ((u32)d[9] << 8);
        if (len > 2048) len = 2048;
        u32 next = (net_rxq_tail + 1) % NET_RXQ;
        if (next != net_rxq_head) {
            for (u32 i = 0; i < len; i++) net_rxq[net_rxq_tail][i] = e1000_rx_buf[e1000_rx_tail][i];
            net_rxq_len[net_rxq_tail] = len;
            net_rxq_tail = next;
        } else {
            net_rx_dropped++;
        }
        d[12] = 0;
        E1000_W32(0x2818, e1000_rx_tail);
        e1000_rx_tail = (e1000_rx_tail + 1) % 8;
        e1000_rx_count++;
    }
}

/* e1000 receive interrupt: acknowledge the controller, drain the ring and EOI
 * the PIC. */
static u8 net_irq_line = 0xFF;
void bloodos_eth_isr(void) {
    if (e1000_mmio != 0) {
        u32 cause = E1000_R32(0x00C0); /* ICR: clear the interrupt cause */
        if ((cause & 0x80u) != 0) e1000_drain_rx();
        if ((cause & 0x01u) != 0) net_tx_irqs++;
    }
    net_irq_count++;
    if (net_irq_line >= 8) outb(0xA0, 0x20);
    outb(0x20, 0x20);
}

/* Returns the length of the next received frame, 0 if none is pending. */
static u32 net_rx(u8 *out) {
    if (!e1000_online) return 0;
    u64 flags;
    spin_lock_irqsave(&net_lock, &flags);
    e1000_drain_rx(); /* safety net: pick up a frame if an IRQ was missed */
    if (net_rxq_head == net_rxq_tail) {
        spin_unlock_irqrestore(&net_lock, flags);
        return 0;
    }
    u32 len = net_rxq_len[net_rxq_head];
    for (u32 i = 0; i < len; i++) out[i] = net_rxq[net_rxq_head][i];
    net_rxq_head = (net_rxq_head + 1) % NET_RXQ;
    spin_unlock_irqrestore(&net_lock, flags);
    net_rx_polled++;
    return len;
}

static void net_boot(void) {
    u32 dev = 0xFFFFFFFFu;
    for (u32 d = 0; d < 32; d++) {
        if (pci_read32(0, (u8)d, 0, 0) == 0xFFFFFFFFu) continue;
        if ((pci_read32(0, (u8)d, 0, 8) >> 8) == 0x020000u) { dev = d; break; }
    }
    if (dev == 0xFFFFFFFFu) {
        net_puts("[net] no ethernet controller\n");
        return;
    }
    pci_write32(0, (u8)dev, 0, 4, pci_read32(0, (u8)dev, 0, 4) | 0x6u);
    u64 bar = (u64)(pci_read32(0, (u8)dev, 0, 0x10) & ~0xFu);
    if (!mmio_map(bar, 1u << 21)) {
        net_puts("[net] cannot map the controller BAR\n");
        return;
    }
    e1000_mmio = (volatile u8 *)bar;
    E1000_W32(0x0000, E1000_R32(0x0000) | (1u << 26));    /* CTRL.RST */
    for (u32 i = 0; i < 2000000u; i++) {
        if ((E1000_R32(0x0000) & (1u << 26)) == 0) break;
    }
    E1000_W32(0x00D8, 0xFFFFFFFFu);                        /* IMC: no interrupts */
    u16 a = e1000_eeprom(0), b = e1000_eeprom(1), c2 = e1000_eeprom(2);
    if (a == 0xFFFF && b == 0xFFFF && c2 == 0xFFFF) {
        net_puts("[net] controller has no EEPROM MAC\n");
        return;
    }
    e1000_mac[0] = (u8)(a & 0xFF);
    e1000_mac[1] = (u8)(a >> 8);
    e1000_mac[2] = (u8)(b & 0xFF);
    e1000_mac[3] = (u8)(b >> 8);
    e1000_mac[4] = (u8)(c2 & 0xFF);
    e1000_mac[5] = (u8)(c2 >> 8);
    E1000_W32(0x5400, (u32)e1000_mac[0] | ((u32)e1000_mac[1] << 8) | ((u32)e1000_mac[2] << 16) | ((u32)e1000_mac[3] << 24));
    E1000_W32(0x5404, (u32)e1000_mac[4] | ((u32)e1000_mac[5] << 8) | (1u << 31));

    xhci_zbuf(e1000_rx_desc, sizeof(e1000_rx_desc));
    xhci_zbuf(e1000_tx_desc, sizeof(e1000_tx_desc));
    for (u32 i = 0; i < 8; i++) {
        volatile u32 *d = (volatile u32 *)(e1000_rx_desc + i * 16);
        d[0] = (u32)((u64)e1000_rx_buf[i] & 0xFFFFFFFFull);
        d[1] = (u32)((u64)e1000_rx_buf[i] >> 32);
    }
    E1000_W32(0x2800, (u32)((u64)e1000_rx_desc & 0xFFFFFFFFull));
    E1000_W32(0x2804, (u32)((u64)e1000_rx_desc >> 32));
    E1000_W32(0x2808, 128);
    E1000_W32(0x2810, 0);
    E1000_W32(0x2818, 7);
    E1000_W32(0x0100, (1u << 1) | (1u << 15) | (1u << 26)); /* RCTL: EN | BAM | SECRC */

    for (u32 i = 0; i < 8; i++) e1000_tx_setup(i);
    E1000_W32(0x3800, (u32)((u64)e1000_tx_desc & 0xFFFFFFFFull));
    E1000_W32(0x3804, (u32)((u64)e1000_tx_desc >> 32));
    E1000_W32(0x3808, 128);
    E1000_W32(0x3810, 0);
    E1000_W32(0x3818, 0);
    E1000_W32(0x0400, (1u << 1) | (1u << 3) | (0x10u << 4) | (0x40u << 12)); /* TCTL: EN | PSP */
    e1000_online = 1;
    net_puts("[net] e1000 ");
    net_mac(e1000_mac);
    net_puts(" online\n");
    /* remember the controller's PCI interrupt line; net_irq_enable() wires it
     * up once the IDT has been built (it is wiped and rebuilt there). */
    u8 irq = (u8)(pci_read32(0, (u8)dev, 0, 0x3C) & 0xFFu);
    if (irq < 16u) net_irq_line = irq;
}

/* Wire up the e1000 receive interrupt: IDT gate, PIC mask and device mask. */
static void net_irq_enable(void) {
    if (!e1000_online || net_irq_line >= 16u) return;
    u8 irq = net_irq_line;
    idt_set_gate((u8)(0x20u + irq), isr_eth);
    if (irq >= 8u) {
        outb(0xA1, (u8)(inb(0xA1) & ~(1u << (irq - 8u))));
    } else {
        outb(0x21, (u8)(inb(0x21) & ~(1u << irq)));
    }
    (void)E1000_R32(0x00C0);
    E1000_W32(0x00D0, 0x85u); /* IMS: TXDW | RXT0 | LSC */
    net_puts("[net] e1000 irq ");
    net_puts_char((char)('0' + irq / 10u));
    net_puts_char((char)('0' + irq % 10u));
    net_puts(" enabled\n");
}

/* ARP request for 10.0.2.2, then poll for the reply. Returns the reply IP. */
static u64 net_arp_request(u64 *out_ip, u8 *out_mac) {
    if (!e1000_online) return 0;
    u8 frame[64];
    for (u32 i = 0; i < 64; i++) frame[i] = 0;
    for (u32 i = 0; i < 6; i++) frame[i] = 0xFF;
    for (u32 i = 0; i < 6; i++) frame[6 + i] = e1000_mac[i];
    frame[12] = 0x08;
    frame[13] = 0x06;
    frame[14] = 0x00; frame[15] = 0x01;   /* htype */
    frame[16] = 0x08; frame[17] = 0x00;   /* ptype */
    frame[18] = 6;
    frame[19] = 4;
    frame[20] = 0x00; frame[21] = 0x01;   /* request */
    for (u32 i = 0; i < 6; i++) frame[22 + i] = e1000_mac[i];
    frame[28] = 10; frame[29] = 0; frame[30] = 2; frame[31] = 15;
    frame[38] = 10; frame[39] = 0; frame[40] = 2; frame[41] = 2;
    if (!net_tx(frame, 60)) return 0;
    u8 rx[2048];
    for (u32 spin = 0; spin < 4000000u; spin++) {
        u32 len = net_rx(rx);
        if (len >= 42 && rx[12] == 0x08 && rx[13] == 0x06 && rx[20] == 0 && rx[21] == 2) {
            if (out_ip) *out_ip = (u64)rx[28] | ((u64)rx[29] << 8) | ((u64)rx[30] << 16) | ((u64)rx[31] << 24);
            if (out_mac) for (u32 i = 0; i < 6; i++) out_mac[i] = rx[22 + i];
            return 1;
        }
    }
    return 0;
}

static u64 net_arp_ip = 0;

u64 bloodos_net_arp(void) {
    u64 ip = 0;
    u8 mac[6];
    if (net_arp_request(&ip, mac)) {
        net_arp_ip = ip;
        return 1;
    }
    return 0;
}

u64 bloodos_net_arp_ip(void) { return net_arp_ip; }

u64 bloodos_net_mac(u64 idx) { return idx < 6 ? (u64)e1000_mac[idx] : 0; }
u64 bloodos_net_rx_count(void) { return e1000_rx_count; }
u64 bloodos_net_tx_count(void) { return e1000_tx_count; }
u64 bloodos_net_online(void) { return (u64)e1000_online; }

/* --- IPv4, UDP and a DHCP client on top of the polled e1000 ------------- */
/* The address block defaults to QEMU's user-mode network (10.0.2.15/24, gateway
 * 10.0.2.2) and is replaced by whatever DHCP hands out. Sending is one UDP
 * datagram at a time: Ethernet + IPv4 + UDP with both checksums. Receiving
 * polls the RX ring for a UDP datagram addressed to the port we ask for. */

static u32 net_ip = 0x0a00020fu;     /* 10.0.2.15 */
static u32 net_mask = 0xffffff00u;   /* 255.255.255.0 */
static u32 net_gw = 0x0a000202u;     /* 10.0.2.2 */
static u32 net_dns = 0x0a000203u;    /* 10.0.2.3 */
static int net_dhcp_ok = 0;
static u16 net_ident = 1;
static volatile u64 timer_ticks;
static const u8 net_bcast_mac[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

static void net_put16(u8 *p, u32 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static void net_put32(u8 *p, u32 v) {
    p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v;
}
static u32 net_ip4(const u8 *p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
}

static u32 net_sum(const u8 *d, u32 n, u32 sum) {
    for (u32 i = 0; i + 1 < n; i += 2) sum += ((u32)d[i] << 8) | d[i + 1];
    if ((n & 1u) != 0) sum += (u32)d[n - 1] << 8;
    while ((sum >> 16) != 0) sum = (sum & 0xFFFFu) + (sum >> 16);
    return sum;
}

static void net_ip_text(u32 ip) {
    char b[20];
    u32 o[4];
    o[0] = (ip >> 24) & 0xFFu; o[1] = (ip >> 16) & 0xFFu;
    o[2] = (ip >> 8) & 0xFFu; o[3] = ip & 0xFFu;
    u32 n = 0;
    for (u32 i = 0; i < 4; i++) {
        char tmp[4];
        u32 t = 0, v = o[i];
        if (v == 0) { tmp[t++] = '0'; }
        while (v > 0) { tmp[t++] = (char)('0' + (v % 10u)); v /= 10u; }
        while (t > 0) b[n++] = tmp[--t];
        if (i != 3) b[n++] = '.';
    }
    b[n] = 0;
    net_puts(b);
}

static int net_udp_send(u32 dst_ip, const u8 *dst_mac, u16 sport, u16 dport, const u8 *data, u32 len) {
    if (!e1000_online || len > 1400u) return 0;
    u8 frame[1514];
    u32 total = 14u + 20u + 8u + len;
    for (u32 i = 0; i < total; i++) frame[i] = 0;
    for (u32 i = 0; i < 6; i++) frame[i] = dst_mac[i];
    for (u32 i = 0; i < 6; i++) frame[6 + i] = e1000_mac[i];
    frame[12] = 0x08;
    frame[13] = 0x00;
    u8 *ip = frame + 14;
    ip[0] = 0x45;
    net_put16(ip + 2, 20u + 8u + len);
    net_put16(ip + 4, net_ident++);
    net_put16(ip + 6, 0x4000u);
    ip[8] = 64;
    ip[9] = 17;
    net_put32(ip + 12, net_ip);
    net_put32(ip + 16, dst_ip);
    net_put16(ip + 10, (u32)(~net_sum(ip, 20, 0) & 0xFFFFu));
    u8 *udp = ip + 20;
    net_put16(udp + 0, sport);
    net_put16(udp + 2, dport);
    net_put16(udp + 4, 8u + len);
    for (u32 i = 0; i < len; i++) udp[8 + i] = data[i];
    u8 pseudo[12];
    net_put32(pseudo, net_ip);
    net_put32(pseudo + 4, dst_ip);
    pseudo[8] = 0;
    pseudo[9] = 17;
    net_put16(pseudo + 10, 8u + len);
    u32 s = net_sum(pseudo, 12, 0);
    s = net_sum(udp, 8u + len, s);
    u16 ck = (u16)(~s & 0xFFFFu);
    if (ck == 0) ck = 0xFFFFu;
    net_put16(udp + 6, ck);
    return net_tx(frame, total < 60u ? 60u : total);
}

/* Poll the RX ring for a UDP datagram addressed to `dport`. */
static u32 net_udp_recv(u16 dport, u8 *data, u32 maxlen, u32 *src_ip, u16 *sport, u64 ticks) {
    u8 rx[2048];
    u64 start = timer_ticks;
    while (timer_ticks - start < ticks) {
        u32 len = net_rx(rx);
        if (len < 42u) continue;
        if (rx[12] != 0x08u || rx[13] != 0x00u) continue;
        u8 *ip = rx + 14;
        if ((ip[0] >> 4) != 4u || ip[9] != 17u) continue;
        u32 ihl = (u32)(ip[0] & 0x0Fu) * 4u;
        if (ihl < 20u || 14u + ihl + 8u > len) continue;
        u8 *udp = ip + ihl;
        if ((u16)((udp[2] << 8) | udp[3]) != dport) continue;
        u32 ulen = (u32)((udp[4] << 8) | udp[5]);
        if (ulen < 8u) continue;
        u32 dlen = ulen - 8u;
        if (dlen > maxlen) dlen = maxlen;
        for (u32 i = 0; i < dlen; i++) data[i] = udp[8 + i];
        if (src_ip) *src_ip = net_ip4(ip + 12);
        if (sport) *sport = (u16)((udp[0] << 8) | udp[1]);
        return dlen;
    }
    return 0;
}

static u32 dhcp_build(u8 *p, u32 xid, u8 msgtype, u32 req_ip, u32 server) {
    for (u32 i = 0; i < 320u; i++) p[i] = 0;
    p[0] = 1;      /* BOOTREQUEST */
    p[1] = 1;      /* ethernet */
    p[2] = 6;      /* hardware address length */
    p[3] = 0;
    net_put32(p + 4, xid);
    net_put16(p + 10, 0x8000u);   /* broadcast replies */
    for (u32 i = 0; i < 6; i++) p[28 + i] = e1000_mac[i];
    p[236] = 0x63; p[237] = 0x82; p[238] = 0x53; p[239] = 0x63;
    u32 o = 240;
    p[o++] = 53; p[o++] = 1; p[o++] = msgtype;
    if (req_ip != 0) {
        p[o++] = 50; p[o++] = 4;
        net_put32(p + o, req_ip);
        o += 4;
    }
    if (server != 0) {
        p[o++] = 54; p[o++] = 4;
        net_put32(p + o, server);
        o += 4;
    }
    p[o++] = 55; p[o++] = 3; p[o++] = 1; p[o++] = 3; p[o++] = 6;
    p[o++] = 255;
    return o;
}

static void dhcp_parse(const u8 *p, u32 len, u8 *msgtype, u32 *yiaddr, u32 *server, u32 *mask, u32 *gw, u32 *dns) {
    *msgtype = 0;
    *yiaddr = net_ip4(p + 16);
    *server = 0;
    *mask = 0;
    *gw = 0;
    *dns = 0;
    u32 o = 240;
    while (o + 2u <= len) {
        u8 code = p[o];
        if (code == 255u) break;
        if (code == 0) { o++; continue; }
        u8 l = p[o + 1];
        if (o + 2u + l > len) break;
        if (code == 53u && l >= 1u) *msgtype = p[o + 2];
        else if (code == 54u && l >= 4u) *server = net_ip4(p + o + 2);
        else if (code == 1u && l >= 4u) *mask = net_ip4(p + o + 2);
        else if (code == 3u && l >= 4u) *gw = net_ip4(p + o + 2);
        else if (code == 6u && l >= 4u) *dns = net_ip4(p + o + 2);
        o += 2u + l;
    }
}

static int dhcp_wait(u32 xid, u8 want, u8 *msgtype, u32 *yiaddr, u32 *server, u32 *mask, u32 *gw, u32 *dns) {
    u8 buf[512];
    for (u32 tries = 0; tries < 4u; tries++) {
        u32 n = net_udp_recv(68, buf, sizeof(buf), 0, 0, 400u);
        if (n < 240u) continue;
        if (net_ip4(buf + 4) != xid) continue;
        u8 mt = 0;
        u32 yi = 0, srv = 0, mk = 0, g = 0, dn = 0;
        dhcp_parse(buf, n, &mt, &yi, &srv, &mk, &g, &dn);
        if (mt != want) continue;
        *msgtype = mt;
        *yiaddr = yi;
        *server = srv;
        *mask = mk;
        *gw = g;
        *dns = dn;
        return 1;
    }
    return 0;
}

/* DHCP DISCOVER -> OFFER -> REQUEST -> ACK. Addresses land in the statics. */
static int net_dhcp_run(void) {
    if (!e1000_online) return 0;
    u32 xid = 0x424c0000u | (u32)(net_ident++);
    u8 pkt[320];
    u8 mt = 0;
    u32 yi = 0, srv = 0, mask = 0, gw = 0, dns = 0;
    u32 n = dhcp_build(pkt, xid, 1, 0, 0);
    if (!net_udp_send(0xFFFFFFFFu, net_bcast_mac, 68, 67, pkt, n)) return 0;
    if (!dhcp_wait(xid, 2, &mt, &yi, &srv, &mask, &gw, &dns)) return 0;
    net_puts("[net] dhcp offer ");
    net_ip_text(yi);
    net_puts("\n");
    n = dhcp_build(pkt, xid, 3, yi, srv);
    if (!net_udp_send(0xFFFFFFFFu, net_bcast_mac, 68, 67, pkt, n)) return 0;
    if (!dhcp_wait(xid, 5, &mt, &yi, &srv, &mask, &gw, &dns)) return 0;
    if (yi != 0) net_ip = yi;
    if (mask != 0) net_mask = mask;
    if (gw != 0) net_gw = gw;
    if (dns != 0) net_dns = dns;
    net_dhcp_ok = 1;
    net_puts("[net] dhcp ack ");
    net_ip_text(net_ip);
    net_puts(" mask ");
    net_ip_text(net_mask);
    net_puts(" gw ");
    net_ip_text(net_gw);
    net_puts(" dns ");
    net_ip_text(net_dns);
    net_puts("\n");
    return 1;
}

/* Resolve the gateway through the ARP cache (filling it on a miss). */
static int net_arp_resolve(u32 ip, u8 *out_mac);
static int net_gw_mac_ready(u8 *out_mac) { return net_arp_resolve(net_gw, out_mac); }

/* Send a DNS A query for example.com to the DHCP resolver and wait for the
 * reply: one UDP datagram out, one UDP datagram back. Returns the reply size. */
static u32 net_udp_dns_probe(void) {
    if (!e1000_online) return 0;
    u8 mac[6];
    if (!net_gw_mac_ready(mac)) {
        net_puts("[net] udp: no ARP answer for the gateway\n");
        return 0;
    }
    u8 q[64];
    for (u32 i = 0; i < 64u; i++) q[i] = 0;
    u16 id = net_ident++;
    net_put16(q + 0, id);
    net_put16(q + 2, 0x0100u);   /* recursion desired */
    net_put16(q + 4, 1);         /* one question */
    u32 o = 12;
    q[o++] = 7;
    const char *name = "example";
    for (u32 i = 0; i < 7; i++) q[o++] = (u8)name[i];
    q[o++] = 3;
    const char *tld = "com";
    for (u32 i = 0; i < 3; i++) q[o++] = (u8)tld[i];
    q[o++] = 0;
    net_put16(q + o, 1); o += 2;   /* QTYPE A */
    net_put16(q + o, 1); o += 2;   /* QCLASS IN */
    if (!net_udp_send(net_dns, mac, 40000 + (id & 0x3FFu), 53, q, o)) {
        net_puts("[net] udp: send failed\n");
        return 0;
    }
    net_puts("[net] udp: sent ");
    char nb[8];
    u32 t = 0, v = o;
    while (v > 0) { nb[t++] = (char)('0' + (v % 10u)); v /= 10u; }
    char ob[8];
    for (u32 i = 0; i < t; i++) ob[i] = nb[t - 1 - i];
    ob[t] = 0;
    net_puts(ob);
    net_puts(" bytes to ");
    net_ip_text(net_dns);
    net_puts(":53\n");
    u8 buf[600];
    u32 src = 0;
    u16 sp = 0;
    u32 n = net_udp_recv(40000 + (id & 0x3FFu), buf, sizeof(buf), &src, &sp, 600u);
    if (n == 0) {
        net_puts("[net] udp: no reply\n");
        return 0;
    }
    net_puts("[net] udp: reply ");
    u32 u = 0, w = n;
    char rb[8];
    if (w == 0) rb[u++] = '0';
    while (w > 0) { rb[u++] = (char)('0' + (w % 10u)); w /= 10u; }
    char rb2[8];
    for (u32 i = 0; i < u; i++) rb2[i] = rb[u - 1 - i];
    rb2[u] = 0;
    net_puts(rb2);
    net_puts(" bytes from ");
    net_ip_text(src);
    net_puts("\n");
    return (u32)n;
}

u64 bloodos_net_dhcp(void) { return (u64)net_dhcp_run(); }
u64 bloodos_net_ip(void) { return (u64)net_ip; }
u64 bloodos_net_mask(void) { return (u64)net_mask; }
u64 bloodos_net_gw(void) { return (u64)net_gw; }
u64 bloodos_net_dns(void) { return (u64)net_dns; }
u64 bloodos_net_dhcp_ok(void) { return (u64)net_dhcp_ok; }
u64 bloodos_net_udp_dns(void) { return (u64)net_udp_dns_probe(); }

/* --- TCP socket table ---------------------------------------------------- */
/* Up to TCP_SOCKS connections live in one table. A listener keeps a backlog:
 * an incoming SYN creates a child socket in SYN-RCVD state, which the accept
 * path hands out once the handshake completes. Out-of-order segments park in a
 * small per-socket reorder buffer until the gap fills, and an ICMP unreachable
 * that quotes one of our segments marks that socket failed. Everything is
 * polled from the shell. */

#define TCP_FIN 0x01u
#define TCP_SYN 0x02u
#define TCP_RST 0x04u
#define TCP_PSH 0x08u
#define TCP_ACK 0x10u
#define TCP_SOCKS 4
#define TCP_RX_MAX 1400
#define TCP_OOO_SLOTS 4
#define TCP_OOO_MAX 512

struct tcp_sock {
    int state;   /* 0 free, 1 syn sent, 2 established, 3 fin wait, 4 listen, 5 syn received */
    int err;     /* 0 none, 1 reset by the peer, 2 icmp unreachable */
    int parent;  /* listener slot for a backlog child, -1 otherwise */
    u32 peer;
    u16 lport, rport;
    u32 snd, rcv;
    u8 mac[6];
    u32 rx_len;
    u32 retransmits;
    u32 ooo_seq[TCP_OOO_SLOTS];
    u32 ooo_len[TCP_OOO_SLOTS];
    u8 rx[TCP_RX_MAX];
    u8 ooo[TCP_OOO_SLOTS][TCP_OOO_MAX];
};

static struct tcp_sock tcpq[TCP_SOCKS];
static int tcp_cur = 0;
static u16 tcp_port_next = 40000;
#define TP (tcpq[tcp_cur])

static void tcp_clear(struct tcp_sock *s) {
    s->state = 0;
    s->err = 0;
    s->parent = -1;
    s->peer = 0;
    s->lport = 0;
    s->rport = 0;
    s->snd = 0;
    s->rcv = 0;
    s->rx_len = 0;
    s->retransmits = 0;
    for (int i = 0; i < TCP_OOO_SLOTS; i++) {
        s->ooo_seq[i] = 0;
        s->ooo_len[i] = 0;
    }
}

static struct tcp_sock *tcp_alloc(void) {
    for (int i = 0; i < TCP_SOCKS; i++) {
        if (tcpq[i].state == 0) {
            tcp_clear(&tcpq[i]);
            return &tcpq[i];
        }
    }
    return 0;
}

static u16 tcp_next_port(void) {
    tcp_port_next = (u16)(tcp_port_next + 7);
    if (tcp_port_next < 40000u) tcp_port_next = 40000u;
    return tcp_port_next;
}

static int tcp_send_on(struct tcp_sock *s, u8 flags, const u8 *data, u32 len, u32 seq, u32 ack) {
    if (!e1000_online || len > 1400u) return 0;
    u8 frame[1514];
    u32 total = 14u + 20u + 20u + len;
    for (u32 i = 0; i < total; i++) frame[i] = 0;
    for (u32 i = 0; i < 6; i++) frame[i] = s->mac[i];
    for (u32 i = 0; i < 6; i++) frame[6 + i] = e1000_mac[i];
    frame[12] = 0x08;
    frame[13] = 0x00;
    u8 *ip = frame + 14;
    ip[0] = 0x45;
    net_put16(ip + 2, 20u + 20u + len);
    net_put16(ip + 4, net_ident++);
    net_put16(ip + 6, 0x4000u);
    ip[8] = 64;
    ip[9] = 6;
    net_put32(ip + 12, net_ip);
    net_put32(ip + 16, s->peer);
    net_put16(ip + 10, (u32)(~net_sum(ip, 20, 0) & 0xFFFFu));
    u8 *tcp = ip + 20;
    net_put16(tcp + 0, s->lport);
    net_put16(tcp + 2, s->rport);
    net_put32(tcp + 4, seq);
    net_put32(tcp + 8, ack);
    tcp[12] = 0x50;                 /* data offset 5 words */
    tcp[13] = flags;
    net_put16(tcp + 14, 8192);      /* window */
    for (u32 i = 0; i < len; i++) tcp[20 + i] = data[i];
    u8 pseudo[12];
    net_put32(pseudo, net_ip);
    net_put32(pseudo + 4, s->peer);
    pseudo[8] = 0;
    pseudo[9] = 6;
    net_put16(pseudo + 10, 20u + len);
    u32 sum = net_sum(pseudo, 12, 0);
    sum = net_sum(tcp, 20u + len, sum);
    net_put16(tcp + 16, (u32)(~sum & 0xFFFFu));
    return net_tx(frame, total < 60u ? 60u : total);
}

static int tcp_send_seg(u8 flags, const u8 *data, u32 len, u32 seq, u32 ack) {
    return tcp_send_on(&TP, flags, data, len, seq, ack);
}

static void tcp_deliver(struct tcp_sock *s, const u8 *payload, u32 plen) {
    u32 room = TCP_RX_MAX - s->rx_len;
    if (plen > room) plen = room;
    for (u32 i = 0; i < plen; i++) s->rx[s->rx_len + i] = payload[i];
    s->rx_len += plen;
    s->rcv += plen;
}

/* Pull segments that were waiting for a missing gap out of the reorder buffer. */
static void tcp_drain_ooo(struct tcp_sock *s) {
    for (;;) {
        int hit = -1;
        for (int i = 0; i < TCP_OOO_SLOTS; i++) {
            if (s->ooo_len[i] != 0 && s->ooo_seq[i] == s->rcv) {
                hit = i;
                break;
            }
        }
        if (hit < 0) return;
        tcp_deliver(s, s->ooo[hit], s->ooo_len[hit]);
        s->ooo_len[hit] = 0;
    }
}

static void tcp_buffer_ooo(struct tcp_sock *s, u32 seq, const u8 *payload, u32 plen) {
    for (int i = 0; i < TCP_OOO_SLOTS; i++) {
        if (s->ooo_len[i] != 0 && s->ooo_seq[i] == seq) return;   /* already have it */
    }
    for (int i = 0; i < TCP_OOO_SLOTS; i++) {
        if (s->ooo_len[i] == 0) {
            u32 n = plen > TCP_OOO_MAX ? TCP_OOO_MAX : plen;
            s->ooo_seq[i] = seq;
            s->ooo_len[i] = n;
            for (u32 k = 0; k < n; k++) s->ooo[i][k] = payload[k];
            return;
        }
    }
}

/* An ICMP destination-unreachable (type 3) or time-exceeded (type 11) quotes
 * the IPv4 header and the first 8 bytes of our segment: use that to fail the
 * matching socket instead of waiting for a timeout. */
static void tcp_icmp_error(const u8 *ip, u32 ihl, u32 len) {
    if (14u + ihl + 8u + 28u > len) return;
    const u8 *ic = ip + ihl;
    if (ic[0] != 3u && ic[0] != 11u) return;
    const u8 *q = ic + 8;
    if ((q[0] >> 4) != 4u || q[9] != 6u) return;
    u16 qsport = (u16)((q[20] << 8) | q[21]);
    u16 qdport = (u16)((q[22] << 8) | q[23]);
    u32 qdaddr = net_ip4(q + 16);
    for (int i = 0; i < TCP_SOCKS; i++) {
        struct tcp_sock *s = &tcpq[i];
        if (s->state == 0 || s->state == 4) continue;
        if (s->lport == qsport && s->rport == qdport && s->peer == qdaddr) {
            s->err = 2;
            s->state = 2;   /* let the waiters notice the error flag */
            return;
        }
    }
}

/* Read one frame; route TCP segments to the socket they belong to (an exact
 * 4-tuple match first, then the listener on the destination port) and return
 * the flags + 1 when the segment belonged to the current socket. */
static u32 tcp_poll_seg(void) {
    u8 rx[2048];
    u32 len = net_rx(rx);
    if (len < 42u) return 0;
    if (rx[12] != 0x08u || rx[13] != 0x00u) return 0;
    u8 *ip = rx + 14;
    if ((ip[0] >> 4) != 4u) return 0;
    u32 ihl = (u32)(ip[0] & 0x0Fu) * 4u;
    if (ihl < 20u || 14u + ihl > len) return 0;
    if (ip[9] == 1u) {
        tcp_icmp_error(ip, ihl, len);
        return 0;
    }
    if (ip[9] != 6u) return 0;
    if (14u + ihl + 20u > len) return 0;
    u8 *tcp = ip + ihl;
    u32 thl = (u32)(tcp[12] >> 4) * 4u;
    if (thl < 20u || 14u + ihl + thl > len) return 0;
    u16 lport = (u16)((tcp[2] << 8) | tcp[3]);
    u16 rport = (u16)((tcp[0] << 8) | tcp[1]);
    u32 peer = net_ip4(ip + 12);
    u32 seq = net_ip4(tcp + 4);
    u32 ack = net_ip4(tcp + 8);
    u8 flags = tcp[13];
    /* Ethernet pads short frames to 60 bytes, so the payload length has to come
     * from the IPv4 total length, not from the frame size. */
    u32 ip_total = ((u32)ip[2] << 8) | (u32)ip[3];
    if (ip_total < ihl + thl) return 0;
    u32 plen = ip_total - ihl - thl;
    if (plen > len - (14u + ihl + thl)) plen = len - (14u + ihl + thl);
    u8 *payload = tcp + thl;

    struct tcp_sock *s = 0;
    for (int i = 0; i < TCP_SOCKS; i++) {
        struct tcp_sock *c = &tcpq[i];
        if (c->state != 0 && c->state != 4 && c->lport == lport && c->rport == rport && c->peer == peer) {
            s = c;
            break;
        }
    }
    if (s == 0) {
        for (int i = 0; i < TCP_SOCKS; i++) {
            struct tcp_sock *c = &tcpq[i];
            if (c->state == 4 && c->lport == lport) {
                s = c;
                break;
            }
        }
    }
    if (s == 0) return 0;

    if (s->state == 4) {
        /* listening: a SYN opens a backlog child */
        if ((flags & (TCP_SYN | TCP_ACK | TCP_RST)) != TCP_SYN) return 0;
        struct tcp_sock *ch = tcp_alloc();
        if (ch == 0) return 0;
        ch->parent = (int)(s - tcpq);
        ch->lport = s->lport;
        ch->rport = rport;
        ch->peer = peer;
        for (u32 i = 0; i < 6; i++) ch->mac[i] = rx[6 + i];
        ch->rcv = seq + 1u;
        ch->snd = 0x30000000u + (u32)(timer_ticks * 2654435761u) + (u32)(ch - tcpq);
        ch->state = 5;
        tcp_send_on(ch, TCP_SYN | TCP_ACK, 0, 0, ch->snd, ch->rcv);
        ch->snd += 1u;
        return 0;
    }

    if ((flags & TCP_SYN) != 0) s->rcv = seq + 1u;   /* a SYN consumes one sequence number */
    if (s->state == 5 && (flags & TCP_ACK) != 0 && ack == s->snd) s->state = 2;
    if (s->state == 1 && (flags & (TCP_SYN | TCP_ACK)) == (TCP_SYN | TCP_ACK)) s->state = 2;
    if ((flags & TCP_RST) != 0) {
        s->err = 1;
        return s == &TP ? (u32)flags + 1u : 0;
    }
    if (plen > 0 && (flags & TCP_SYN) == 0) {
        if (seq == s->rcv) {
            tcp_deliver(s, payload, plen);
            tcp_drain_ooo(s);
        } else if ((i32)(seq - s->rcv) > 0) {
            tcp_buffer_ooo(s, seq, payload, plen);
        }
        tcp_send_on(s, TCP_ACK, 0, 0, s->snd, s->rcv);
    }
    if (ack > s->snd && (u32)(ack - s->snd) < 0x40000000u) s->snd = ack;
    return s == &TP ? (u32)flags + 1u : 0;
}

/* tcp_socket(): take a free table slot, pick a local port and an ISN. */
u64 bloodos_tcp_socket(void) {
    if (!e1000_online) return 0;
    struct tcp_sock *s = tcp_alloc();
    if (s == 0) return 0;
    s->lport = tcp_next_port();
    s->snd = 0x20000000u + (u32)(timer_ticks * 2654435761u);
    s->state = 1;
    tcp_cur = (int)(s - tcpq);
    return (u64)s->lport;
}

/* tcp_listen(port): wait for a peer to open a connection on this port. */

/* --- ARP cache and ICMP echo -------------------------------------------- */
/* A tiny fixed table caches resolved next hops so unicast traffic does not
 * re-ARP on every packet; net_arp_resolve fills it. ICMP echo sends a request
 * and waits for the matching reply, which is the ping QEMU's user-mode network
 * answers for its gateway. */

static int net_arp_resolve(u32 ip, u8 *out_mac);

#define ARP_CACHE_N 8
static u32 arp_cache_ip[ARP_CACHE_N];
static u8 arp_cache_mac[ARP_CACHE_N][6];
static u32 arp_cache_count = 0;
static u64 arp_cache_hits = 0;

static void arp_cache_add(u32 ip, const u8 *mac) {
    for (u32 i = 0; i < arp_cache_count; i++) {
        if (arp_cache_ip[i] == ip) {
            for (u32 k = 0; k < 6; k++) arp_cache_mac[i][k] = mac[k];
            return;
        }
    }
    if (arp_cache_count < ARP_CACHE_N) {
        arp_cache_ip[arp_cache_count] = ip;
        for (u32 k = 0; k < 6; k++) arp_cache_mac[arp_cache_count][k] = mac[k];
        arp_cache_count++;
    }
}

static int arp_cache_lookup(u32 ip, u8 *out_mac) {
    for (u32 i = 0; i < arp_cache_count; i++) {
        if (arp_cache_ip[i] == ip) {
            for (u32 k = 0; k < 6; k++) out_mac[k] = arp_cache_mac[i][k];
            arp_cache_hits++;
            return 1;
        }
    }
    return 0;
}

/* ARP for any IPv4 address, filling the cache from the reply. */
static int net_arp_resolve(u32 ip, u8 *out_mac) {
    if (arp_cache_lookup(ip, out_mac)) return 1;
    u8 frame[64];
    for (u32 i = 0; i < 64; i++) frame[i] = 0;
    for (u32 i = 0; i < 6; i++) frame[i] = 0xFF;
    for (u32 i = 0; i < 6; i++) frame[6 + i] = e1000_mac[i];
    frame[12] = 0x08; frame[13] = 0x06;
    frame[14] = 0x00; frame[15] = 0x01;
    frame[16] = 0x08; frame[17] = 0x00;
    frame[18] = 6; frame[19] = 4;
    frame[20] = 0x00; frame[21] = 0x01;
    for (u32 i = 0; i < 6; i++) frame[22 + i] = e1000_mac[i];
    net_put32(frame + 28, net_ip);
    net_put32(frame + 38, ip);
    if (!net_tx(frame, 60)) return 0;
    u8 rx[2048];
    for (u32 spin = 0; spin < 4000000u; spin++) {
        u32 len = net_rx(rx);
        if (len >= 42u && rx[12] == 0x08u && rx[13] == 0x06u && rx[20] == 0 && rx[21] == 2) {
            u32 sip = net_ip4(rx + 28);
            u8 mac[6];
            for (u32 i = 0; i < 6; i++) mac[i] = rx[22 + i];
            arp_cache_add(sip, mac);
            if (sip == ip) {
                for (u32 i = 0; i < 6; i++) out_mac[i] = mac[i];
                return 1;
            }
        }
    }
    return 0;
}

u64 bloodos_arp_cache_count(void) { return (u64)arp_cache_count; }
u64 bloodos_arp_cache_ip(u64 i) { return i < arp_cache_count ? (u64)arp_cache_ip[i] : 0; }
u64 bloodos_arp_cache_mac(u64 i, u64 k) {
    return (i < arp_cache_count && k < 6) ? (u64)arp_cache_mac[i][k] : 0;
}
u64 bloodos_arp_cache_hits(void) { return arp_cache_hits; }

/* ICMP echo request to `ip`, waiting up to `ticks` for the reply. */
static int net_icmp_ping(u32 ip) {
    if (!e1000_online) return 0;
    u8 mac[6];
    if (!net_arp_resolve(ip, mac)) {
        net_puts("[icmp] no ARP answer for ");
        net_ip_text(ip);
        net_puts("\n");
        return 0;
    }
    u8 frame[128];
    for (u32 i = 0; i < 128; i++) frame[i] = 0;
    for (u32 i = 0; i < 6; i++) frame[i] = mac[i];
    for (u32 i = 0; i < 6; i++) frame[6 + i] = e1000_mac[i];
    frame[12] = 0x08;
    frame[13] = 0x00;
    u16 id = (u16)(0x5100u + (net_ident++ & 0x3Fu));
    u8 *ip4 = frame + 14;
    ip4[0] = 0x45;
    net_put16(ip4 + 2, 20u + 8u + 16u);
    net_put16(ip4 + 4, net_ident++);
    net_put16(ip4 + 6, 0);
    ip4[8] = 64;
    ip4[9] = 1;                       /* ICMP */
    net_put32(ip4 + 12, net_ip);
    net_put32(ip4 + 16, ip);
    net_put16(ip4 + 10, (u32)(~net_sum(ip4, 20, 0) & 0xFFFFu));
    u8 *icmp = ip4 + 20;
    icmp[0] = 8;                      /* echo request */
    icmp[1] = 0;
    net_put16(icmp + 4, id);
    net_put16(icmp + 6, 1);
    const char *tag = "bloodOS ping";
    for (u32 i = 0; i < 12; i++) icmp[8 + i] = (u8)tag[i];
    net_put16(icmp + 2, (u32)(~net_sum(icmp, 24u, 0) & 0xFFFFu));
    u64 start = timer_ticks;
    if (!net_tx(frame, 14u + 20u + 24u)) return 0;
    u8 rx[2048];
    for (u32 spin = 0; spin < 6000000u; spin++) {
        u32 len = net_rx(rx);
        if (len < 42u) continue;
        if (rx[12] != 0x08u || rx[13] != 0x00u) continue;
        u8 *p = rx + 14;
        if (p[9] != 1u || (p[0] >> 4) != 4u) continue;
        u32 ihl = (u32)(p[0] & 0x0Fu) * 4u;
        if (14u + ihl + 8u > len) continue;
        u8 *ic = p + ihl;
        if (ic[0] != 0u || ic[1] != 0u) continue;                 /* echo reply */
        if ((u16)((ic[4] << 8) | ic[5]) != id) continue;
        net_puts("[icmp] echo reply from ");
        net_ip_text(net_ip4(p + 12));
        net_puts(" after ");
        { char nb[8]; u32 t = 0; u64 v = timer_ticks - start + 1;
          while (v > 0) { nb[t++] = (char)('0' + (v % 10u)); v /= 10u; }
          char ob[8]; for (u32 i = 0; i < t; i++) ob[i] = nb[t - 1 - i]; ob[t] = 0; net_puts(ob); }
        net_puts(" ticks\n");
        return 1;
    }
    net_puts("[icmp] no echo reply from ");
    net_ip_text(ip);
    net_puts("\n");
    return 0;
}

u64 bloodos_net_ping(u64 ip) { return (u64)net_icmp_ping((u32)ip); }

u64 bloodos_tcp_listen(u64 port) {
    if (!e1000_online || port == 0 || port > 65535u) return 0;
    struct tcp_sock *s = 0;
    for (int i = 0; i < TCP_SOCKS; i++) {
        if (tcpq[i].state == 4 && tcpq[i].lport == (u16)port) {
            s = &tcpq[i];
            break;
        }
    }
    if (s == 0) {
        s = tcp_alloc();
        if (s == 0) return 0;
        s->lport = (u16)port;
    }
    u8 mac[6];
    if (!net_gw_mac_ready(mac)) {
        net_puts("[tcp] no ARP answer for the gateway\n");
        tcp_clear(s);
        return 0;
    }
    s->state = 4;
    tcp_cur = (int)(s - tcpq);
    return 1;
}

/* tcp_accept(ticks): hand out the next completed backlog child. */
u64 bloodos_tcp_accept(u64 ticks) {
    if (TP.state != 4) return 0;
    int me = tcp_cur;
    u64 start = timer_ticks;
    while (timer_ticks - start < ticks) {
        tcp_poll_seg();
        for (int i = 0; i < TCP_SOCKS; i++) {
            struct tcp_sock *c = &tcpq[i];
            if (c->parent != me || c->state != 2) continue;
            tcp_cur = i;
            net_puts("[tcp] accepted a connection from ");
            net_ip_text(c->peer);
            net_puts("\n");
            return 1;
        }
    }
    return 0;
}

/* tcp_connect(ip, port): SYN, wait for SYN-ACK (retransmitting), send ACK. */
u64 bloodos_tcp_connect(u64 ip, u64 port) {
    if (!e1000_online || TP.lport == 0) return 0;
    if (!net_gw_mac_ready(TP.mac)) {
        net_puts("[tcp] no ARP answer for the gateway\n");
        return 0;
    }
    TP.peer = (u32)ip;
    TP.rport = (u16)port;
    TP.err = 0;
    for (u32 tries = 0; tries < 5u; tries++) {
        if (!tcp_send_seg(TCP_SYN, 0, 0, TP.snd, 0)) return 0;
        TP.state = 1;
        u64 start = timer_ticks;
        while (timer_ticks - start < 60u) {
            u32 f = tcp_poll_seg();
            if (TP.err != 0) return 0;
            if (f == 0) continue;
            u8 flags = (u8)(f - 1u);
            if ((flags & (TCP_SYN | TCP_ACK)) == (TCP_SYN | TCP_ACK)) {
                TP.state = 2;
                tcp_send_seg(TCP_ACK, 0, 0, TP.snd, TP.rcv);
                net_puts("[tcp] connected to ");
                net_ip_text(TP.peer);
                net_puts("\n");
                return 1;
            }
            if ((flags & TCP_RST) != 0) return 0;
        }
        TP.retransmits++;
    }
    return 0;
}

/* tcp_send(data, len): one segment, retransmitted until it is acknowledged. */
u64 bloodos_tcp_send(const u8 *data, u64 len) {
    if (TP.state != 2 || len == 0 || len > 1400u) return 0;
    for (u32 tries = 0; tries < 4u; tries++) {
        u32 before = TP.snd;
        if (!tcp_send_seg(TCP_PSH | TCP_ACK, data, (u32)len, before, TP.rcv)) return 0;
        u64 start = timer_ticks;
        while (timer_ticks - start < 60u) {
            u32 f = tcp_poll_seg();
            if (TP.snd >= before + (u32)len) return len;
            if (TP.err != 0) return 0;
            if (f != 0 && ((u8)(f - 1u) & TCP_RST) != 0) return 0;
        }
        TP.retransmits++;
        TP.snd = before;
    }
    return 0;
}

/* tcp_recv(ticks): poll until data has arrived or the wait runs out. */
u64 bloodos_tcp_recv(u64 ticks) {
    if (TP.state != 2) return 0;
    u64 start = timer_ticks;
    while (timer_ticks - start < ticks) {
        tcp_poll_seg();
        if (TP.rx_len > 0 || TP.err != 0) break;
    }
    return (u64)TP.rx_len;
}

u64 bloodos_tcp_recv_byte(u64 i) { return (u64)(i < TP.rx_len ? TP.rx[i] : 0u); }
u64 bloodos_tcp_recv_len(void) { return (u64)TP.rx_len; }
u64 bloodos_tcp_retransmits(void) { return (u64)TP.retransmits; }
u64 bloodos_tcp_last_error(void) { return (u64)TP.err; }

/* tcp_close(): FIN, wait for the peer's FIN or ACK, then release the slot. */
u64 bloodos_tcp_close(void) {
    if (TP.state != 2) return 0;
    tcp_send_seg(TCP_FIN | TCP_ACK, 0, 0, TP.snd, TP.rcv);
    TP.snd += 1u;
    TP.state = 3;
    u64 start = timer_ticks;
    while (timer_ticks - start < 40u) {
        u32 f = tcp_poll_seg();
        if (f != 0 && ((u8)(f - 1u) & TCP_FIN) != 0) {
            TP.rcv += 1u;
            tcp_send_seg(TCP_ACK, 0, 0, TP.snd, TP.rcv);
            break;
        }
    }
    int idx = tcp_cur;
    tcp_clear(&tcpq[idx]);
    return 1;
}

/* One line on `s`, retransmitted until the peer acknowledges it. */
static int tcp_send_line(struct tcp_sock *s, const u8 *data, u32 len) {
    for (u32 tries = 0; tries < 4u; tries++) {
        u32 before = s->snd;
        if (!tcp_send_on(s, TCP_PSH | TCP_ACK, data, len, before, s->rcv)) return 0;
        u64 start = timer_ticks;
        while (timer_ticks - start < 60u) {
            tcp_poll_seg();
            if (s->err != 0) return 0;
            if (s->snd >= before + len) return 1;
        }
        s->retransmits++;
        s->snd = before;
    }
    return 0;
}

static void tcp_puts_u32(u32 v) {
    char buf[12];
    u32 n = 0;
    if (v == 0) buf[n++] = '0';
    while (v > 0) {
        buf[n++] = (char)('0' + (v % 10u));
        v /= 10u;
    }
    char out[12];
    for (u32 i = 0; i < n; i++) out[i] = buf[n - 1 - i];
    out[n] = 0;
    net_puts(out);
}

/* tcp_multi(ip, port, n): open n sockets at once, send one line on each and
 * print the reply from each, then close them all. */
u64 bloodos_tcp_multi(u64 ip, u64 port, u64 n) {
    if (!e1000_online || n == 0 || n > TCP_SOCKS) return 0;
    int idx[TCP_SOCKS];
    u64 opened = 0;
    for (u64 k = 0; k < n; k++) {
        struct tcp_sock *s = tcp_alloc();
        if (s == 0) break;
        if (!net_gw_mac_ready(s->mac)) {
            tcp_clear(s);
            break;
        }
        s->lport = tcp_next_port();
        s->snd = 0x20000000u + (u32)(timer_ticks * 2654435761u) + (u32)(k * 7919u);
        s->peer = (u32)ip;
        s->rport = (u16)port;
        s->state = 1;
        idx[opened] = (int)(s - tcpq);
        int ok = 0;
        for (u32 tries = 0; tries < 5u && !ok; tries++) {
            tcp_send_on(s, TCP_SYN, 0, 0, s->snd, 0);
            u64 start = timer_ticks;
            while (timer_ticks - start < 60u) {
                tcp_poll_seg();
                if (s->err != 0) break;
                if (s->state == 2) {
                    ok = 1;
                    break;
                }
            }
            if (s->err != 0) break;
        }
        if (!ok || s->err != 0) {
            tcp_clear(s);
            break;
        }
        tcp_send_on(s, TCP_ACK, 0, 0, s->snd, s->rcv);
        opened++;
    }
    if (opened == 0) return 0;
    u8 line[8];
    for (u64 k = 0; k < opened; k++) {
        struct tcp_sock *s = &tcpq[idx[k]];
        for (u32 i = 0; i < 8; i++) line[i] = 0;
        line[0] = 's'; line[1] = 'o'; line[2] = 'c'; line[3] = 'k';
        line[4] = (u8)('0' + (int)k);
        line[5] = '\n';
        tcp_send_line(s, line, 6);
        s->rx_len = 0;   /* the echo of this line is all that matters */
    }
    u64 replied = 0;
    for (u64 k = 0; k < opened; k++) {
        struct tcp_sock *s = &tcpq[idx[k]];
        u64 start = timer_ticks;
        while (timer_ticks - start < 200u && s->rx_len == 0 && s->err == 0) tcp_poll_seg();
        net_puts("[tcp] multi socket ");
        tcp_puts_u32((u32)k);
        if (s->rx_len > 0) {
            replied++;
            net_puts(" reply ");
            for (u32 i = 0; i < s->rx_len && i < 24u; i++) {
                u8 ch = s->rx[i];
                net_puts_char((ch >= 32u && ch < 127u) ? (char)ch : '.');
            }
        } else {
            net_puts(s->err != 0 ? " error" : " no reply");
        }
        net_puts("\n");
    }
    for (u64 k = 0; k < opened; k++) {
        struct tcp_sock *s = &tcpq[idx[k]];
        if (s->state != 2) {
            tcp_clear(s);
            continue;
        }
        tcp_send_on(s, TCP_FIN | TCP_ACK, 0, 0, s->snd, s->rcv);
        s->snd += 1u;
        s->state = 3;
        u64 start = timer_ticks;
        while (timer_ticks - start < 40u) {
            tcp_poll_seg();
            if (s->state != 2) break;
        }
        tcp_clear(s);
    }
    return replied;
}

/* tcp_accept_backlog(ticks, n): serve up to n connections from the backlog of
 * the current listener, echoing one line back on each, and close them. */
u64 bloodos_tcp_accept_backlog(u64 ticks, u64 n) {
    if (!e1000_online || TP.state != 4 || n == 0 || n > TCP_SOCKS) return 0;
    int me = tcp_cur;
    u64 served = 0;
    u64 start = timer_ticks;
    while (served < n && timer_ticks - start < ticks) {
        tcp_poll_seg();
        for (int i = 0; i < TCP_SOCKS && served < n; i++) {
            struct tcp_sock *c = &tcpq[i];
            if (c->parent != me || c->state != 2) continue;
            u64 r0 = timer_ticks;
            while (c->rx_len == 0 && timer_ticks - r0 < 100u && c->err == 0) tcp_poll_seg();
            net_puts("[tcp] backlog connection ");
            tcp_puts_u32((u32)c->rport);
            net_puts(c->rx_len > 0 ? " echoed " : " empty");
            if (c->rx_len > 0) {
                for (u32 k = 0; k < c->rx_len && k < 24u; k++) {
                    u8 ch = c->rx[k];
                    net_puts_char((ch >= 32u && ch < 127u) ? (char)ch : '.');
                }
                tcp_send_line(c, c->rx, c->rx_len);
            }
            net_puts("\n");
            served++;
            if (c->state == 2) {
                tcp_send_on(c, TCP_FIN | TCP_ACK, 0, 0, c->snd, c->rcv);
                c->snd += 1u;
                c->state = 3;
                u64 f0 = timer_ticks;
                while (timer_ticks - f0 < 40u && c->state == 3) tcp_poll_seg();
            }
            tcp_clear(c);
        }
    }
    return served;
}

i64 bloodos_serial_getc(void) {
    xhci_kbd_poll();
    if (kbd_tail != kbd_head) {
        u8 ch = kbd_buf[kbd_tail];
        kbd_tail = (kbd_tail + 1) % 64;
        return (i64)ch;
    }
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
static struct idt_ptr idt_global;

extern void isr_timer(void);
extern void isr_ipi(void);
extern void isr_apitimer(void);
extern void isr_irq14(void);
extern void isr_kbd(void);
extern void isr_nvme(void);
extern u8 ap_trampoline[], ap_trampoline_end[];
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

/* --- ring 3 user mode: GDT/TSS, per-process address spaces, int 0x80 ----- */

#define SLOT_MAX 8
#define THREAD_STACK 16384
#define SCHED_QUANTUM 5
#define USER_VA_BASE 0x40000000ULL
#define USER_REGION_SIZE 0x200000ULL
#define CAP_CONSOLE 1ULL
#define CAP_VFS 2ULL
#define CAP_TICKS 4ULL
#define FD_MAX 8

struct fdentry {
    u64 kind; /* 0 unused, 1 console out, 2 console in, 3 kernel file */
    const char *data;
    u64 len;
    u64 off;
    const char *name;
    u64 hidx; /* hosted index for writable files, (u64)-1 for read-only */
};

struct thread {
    u64 rsp;
    u64 id;
    volatile u64 ticks;
    volatile u64 counter;
    volatile u64 state; /* 0 ready, 1 running, 2 exited */
    const char *name;
    u64 kind; /* 0 kernel thread, 1 user process */
    u64 cr3;
    u64 kstack_top;
    u64 caps;
    volatile u64 exit_code;
    u64 parent; /* pid of the forking process, 0 for processes started by the shell */
    u64 reaped;
    u64 *upt; /* page table mapping the 2 MiB user region at USER_VA_BASE */
    u64 owner; /* 0 = BSP scheduler, k = AP index that runs this slot */
    u64 cpu;   /* CPU that last ran this slot */
    struct fdentry fds[FD_MAX];
};

static struct thread threads[SLOT_MAX];
static u64 nthreads = 0;
static inline u64 cpu_index(void) {
    u64 i;
    __asm__ volatile("mov %%gs:16, %0" : "=r"(i));
    return i;
}
#define current_thread (cpus[cpu_index()].current)
static u64 next_thread_id = 1;
static int sched_enabled = 0;
static u64 sched_budget = 0;
static u8 thread_stacks[SLOT_MAX][THREAD_STACK] __attribute__((aligned(16)));

static void sched_pick(void);

#define GDT_TSS_BASE 5 /* first TSS descriptor slot: selector 0x28 + 16*cpu */
static u64 gdt[GDT_TSS_BASE + 2 * MAX_CPUS];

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

static struct tss64 tss[MAX_CPUS];

struct gdt_ptr {
    u16 limit;
    u64 base;
} __attribute__((packed));

struct syscall_frame {
    u64 r15, r14, r13, r12, r11, r10, r9, r8;
    u64 rbp, rdi, rsi, rdx, rcx, rbx, rax;
    u64 vector, errcode;
    u64 rip, cs, rflags, rsp, ss;
};

extern u64 pml4_table[512];
extern u64 pd_table[512];
static u64 kernel_cr3 = 0;


static inline void wrmsr(u32 msr, u64 val) {
    __asm__ volatile("wrmsr" : : "c"(msr), "a"((u32)val), "d"((u32)(val >> 32)));
}

static inline u64 rdmsr(u32 msr) {
    u32 lo, hi;
    __asm__ volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(msr));
    return ((u64)hi << 32) | lo;
}

extern void bloodos_syscall_entry(void);

static void syscall_msr_init(void) {
    /* EFER.SCE: enable the syscall/sysret instructions */
    wrmsr(0xC0000080, rdmsr(0xC0000080) | 0x1);
    /* STAR: kernel CS base 0x08 (syscall), user CS base 0x10 (sysret: CS=0x23, SS=0x1B) */
    wrmsr(0xC0000081, ((u64)0x10 << 48) | ((u64)0x08 << 32));
    wrmsr(0xC0000082, (u64)&bloodos_syscall_entry);
    /* SFMASK: clear IF and DF on entry */
    wrmsr(0xC0000084, 0x600);
    /* per-CPU GS: kernel mode sees cpu0 through GS, swapgs in user mode restores it */
    cpus[0].kstack_top = 0;
    cpus[0].user_rsp = 0;
    wrmsr(0xC0000101, (u64)&cpus[0]);  /* IA32_GS_BASE */
    wrmsr(0xC0000102, 0);           /* IA32_KERNEL_GS_BASE */
}

/* page-table pages for per-process address spaces (3 pages per process);
 * pt_owner records which slot owns a page so it can be reclaimed on exit. */
#define PT_PAGES 128
static u8 pt_pool[PT_PAGES * 4096] __attribute__((aligned(4096)));
static int pt_owner[PT_PAGES];

static void pt_init(void) {
    for (int i = 0; i < PT_PAGES; i++) pt_owner[i] = -1;
}

static u64 *pt_alloc(int owner) {
    u64 flags;
    spin_lock_irqsave(&ptable_lock, &flags);
    u64 *result = 0;
    for (int i = 0; i < PT_PAGES; i++) {
        if (pt_owner[i] != -1) continue;
        pt_owner[i] = owner;
        result = (u64 *)&pt_pool[(usize)i * 4096];
        break;
    }
    spin_unlock_irqrestore(&ptable_lock, flags);
    if (result != 0) mem_zero(result, 4096);
    return result;
}

static void pt_free_slot(int slot) {
    u64 flags;
    spin_lock_irqsave(&ptable_lock, &flags);
    for (int i = 0; i < PT_PAGES; i++) {
        if (pt_owner[i] == slot) pt_owner[i] = -1;
    }
    spin_unlock_irqrestore(&ptable_lock, flags);
}

/* user memory: a shared pool of 4 KiB pages (16 MiB) with refcounts so fork can
 * share pages copy-on-write; each process maps 512 pages at USER_VA_BASE via its PT */
#define PAGE_SIZE 4096
#define REGION_PAGES 512
#define POOL_PAGES (SLOT_MAX * REGION_PAGES)
#define PTE_COW 0x200ULL
static u8 user_pool[POOL_PAGES * PAGE_SIZE] __attribute__((aligned(PAGE_SIZE)));
static u16 page_refs[POOL_PAGES];
static u64 page_hint = 0;
static u8 proc_kstack[SLOT_MAX][THREAD_STACK] __attribute__((aligned(16)));
/* bytes kept free at the top of every user slot's kernel stack for ring-3
 * interrupt frames (hardware frame + 9 saved registers, well under 256) */
#define KSTACK_TOP_RESERVE 512



static u64 page_alloc(void) {
    u64 flags;
    spin_lock_irqsave(&page_lock, &flags);
    u64 pa = 0;
    for (u64 n = 0; n < POOL_PAGES; n++) {
        u64 i = (page_hint + n) % POOL_PAGES;
        if (page_refs[i] == 0) {
            page_refs[i] = 1;
            page_hint = i + 1;
            pa = (u64)&user_pool[i * PAGE_SIZE];
            break;
        }
    }
    spin_unlock_irqrestore(&page_lock, flags);
    if (pa != 0) mem_zero((void *)pa, PAGE_SIZE);
    return pa;
}

static void page_unref(u64 pa) {
    if (pa < (u64)&user_pool[0] || pa >= (u64)&user_pool[POOL_PAGES * PAGE_SIZE]) return;
    u64 i = (pa - (u64)&user_pool[0]) / PAGE_SIZE;
    u64 flags;
    spin_lock_irqsave(&page_lock, &flags);
    if (page_refs[i] > 0) page_refs[i]--;
    spin_unlock_irqrestore(&page_lock, flags);
}

static void page_incref(u64 pa) {
    if (pa < (u64)&user_pool[0] || pa >= (u64)&user_pool[POOL_PAGES * PAGE_SIZE]) return;
    u64 i = (pa - (u64)&user_pool[0]) / PAGE_SIZE;
    u64 flags;
    spin_lock_irqsave(&page_lock, &flags);
    page_refs[i]++;
    spin_unlock_irqrestore(&page_lock, flags);
}

static u64 page_refcount(u64 pa) {
    if (pa < (u64)&user_pool[0] || pa >= (u64)&user_pool[POOL_PAGES * PAGE_SIZE]) return 0;
    u64 i = (pa - (u64)&user_pool[0]) / PAGE_SIZE;
    return page_refs[i];
}

static int cow_fault(u64 slot, u64 va);
static u8 *user_page_writable(u64 slot, u64 va);

static inline void load_cr3(u64 cr3) {
    __asm__ volatile("mov %0, %%cr3" : : "r"(cr3) : "memory");
}

/* demo ring-3 blobs (assembled in boot.S, copied into user pages) */
extern u8 bloodos_ublob_hello_start[], bloodos_ublob_hello_end[];
extern u8 bloodos_ublob_fault_start[], bloodos_ublob_fault_end[];
extern u8 bloodos_ublob_spin_start[], bloodos_ublob_spin_end[];
extern u8 bloodos_ublob_peek_start[], bloodos_ublob_peek_end[];
extern u8 bloodos_ublob_file_start[], bloodos_ublob_file_end[];
extern u8 bloodos_ublob_nocap_start[], bloodos_ublob_nocap_end[];
extern u8 bloodos_ublob_read0_start[], bloodos_ublob_read0_end[];
extern u8 bloodos_ublob_fork_start[], bloodos_ublob_fork_end[];
extern u8 bloodos_ublob_exec_start[], bloodos_ublob_exec_end[];
extern u8 bloodos_ublob_sysq_start[], bloodos_ublob_sysq_end[];
extern u8 bloodos_ublob_waitfork_start[], bloodos_ublob_waitfork_end[];
extern u8 bloodos_ublob_fdops_start[], bloodos_ublob_fdops_end[];
extern u8 bloodos_ublob_loader_start[], bloodos_ublob_loader_end[];
extern u8 bloodos_ublob_cow_start[], bloodos_ublob_cow_end[];

struct ublob {
    const char *name;
    const u8 *start;
    const u8 *end;
    u64 caps;
};

static const struct ublob ublobs[] = {
    { "hello", bloodos_ublob_hello_start, bloodos_ublob_hello_end, CAP_CONSOLE | CAP_TICKS },
    { "fault", bloodos_ublob_fault_start, bloodos_ublob_fault_end, CAP_CONSOLE },
    { "spin", bloodos_ublob_spin_start, bloodos_ublob_spin_end, CAP_CONSOLE | CAP_TICKS },
    { "file", bloodos_ublob_file_start, bloodos_ublob_file_end, CAP_CONSOLE | CAP_VFS | CAP_TICKS },
    { "nocap", bloodos_ublob_nocap_start, bloodos_ublob_nocap_end, CAP_CONSOLE },
    { "peek", bloodos_ublob_peek_start, bloodos_ublob_peek_end, CAP_CONSOLE },
    { "read0", bloodos_ublob_read0_start, bloodos_ublob_read0_end, CAP_CONSOLE },
    { "fork", bloodos_ublob_fork_start, bloodos_ublob_fork_end, CAP_CONSOLE | CAP_TICKS },
    { "exec", bloodos_ublob_exec_start, bloodos_ublob_exec_end, CAP_CONSOLE | CAP_TICKS },
    { "sysq", bloodos_ublob_sysq_start, bloodos_ublob_sysq_end, CAP_CONSOLE | CAP_TICKS },
    { "waitfork", bloodos_ublob_waitfork_start, bloodos_ublob_waitfork_end, CAP_CONSOLE | CAP_TICKS },
    { "fdops", bloodos_ublob_fdops_start, bloodos_ublob_fdops_end, CAP_CONSOLE | CAP_VFS | CAP_TICKS },
    { "loader", bloodos_ublob_loader_start, bloodos_ublob_loader_end, CAP_CONSOLE | CAP_TICKS },
    { "cow", bloodos_ublob_cow_start, bloodos_ublob_cow_end, CAP_CONSOLE | CAP_TICKS },
};

#define UBLOB_COUNT (sizeof(ublobs) / sizeof(ublobs[0]))

/* small kernel-owned read-only files exposed through open()/read()/close() */
static const char kfile_motd[] = "bloodOS says hi from a kernel file\n";
static const char kfile_info[] = "bloodOS 0.1.0 kernel file\n";

struct kfile {
    const char *name;
    u64 name_len;
    const char *data;
    u64 len;
};

static const struct kfile kfiles[] = {
    { "motd", 4, kfile_motd, sizeof(kfile_motd) - 1 },
    { "info", 4, kfile_info, sizeof(kfile_info) - 1 },
};

/* files published from the Blood-owned VFS shell (and the embedded initrd) so
 * user open() sees them; hosted entries can also be created/written/unlinked */
#define HFILE_MAX 12
#define HFILE_DATA 8192
struct hfile {
    char name[24];
    u64 name_len;
    u8 used;
    u8 data[HFILE_DATA];
    u64 data_len;
};
static struct hfile hfiles[HFILE_MAX];
static u64 hfile_count = 0;

u64 bloodos_vfs_publish(const u8 *name, u64 name_len, const u8 *data, u64 data_len) {
    if (name_len == 0 || name_len > 24 || data_len > HFILE_DATA) return 0;
    u64 lockf;
    spin_lock_irqsave(&hfile_lock, &lockf);
    for (u64 i = 0; i < hfile_count; i++) {
        if (!hfiles[i].used || hfiles[i].name_len != name_len) continue;
        int match = 1;
        for (u64 j = 0; j < name_len; j++)
            if ((u8)hfiles[i].name[j] != name[j]) { match = 0; break; }
        if (!match) continue;
        hfiles[i].data_len = data_len;
        for (u64 j = 0; j < data_len; j++) hfiles[i].data[j] = data[j];
        spin_unlock_irqrestore(&hfile_lock, lockf);
        return 1;
    }
    if (hfile_count >= HFILE_MAX) {
        spin_unlock_irqrestore(&hfile_lock, lockf);
        return 0;
    }
    struct hfile *h = &hfiles[hfile_count++];
    h->used = 1;
    h->name_len = name_len;
    for (u64 j = 0; j < name_len; j++) h->name[j] = (char)name[j];
    h->data_len = data_len;
    for (u64 j = 0; j < data_len; j++) h->data[j] = data[j];
    spin_unlock_irqrestore(&hfile_lock, lockf);
    return 1;
}

/* read a hosted file into a kernel buffer (called from the Blood shell) */
u64 bloodos_vfs_host_read(const u8 *name, u64 name_len, u8 *out, u64 cap) {
    if (name_len == 0 || name_len > 23 || cap == 0) return (u64)-1;
    u64 lockf;
    spin_lock_irqsave(&hfile_lock, &lockf);
    u64 found = (u64)-1;
    for (u64 h = 0; h < hfile_count; h++) {
        if (!hfiles[h].used || hfiles[h].name_len != name_len) continue;
        int match = 1;
        for (u64 j = 0; j < name_len; j++)
            if ((u8)hfiles[h].name[j] != name[j]) { match = 0; break; }
        if (match) { found = h; break; }
    }
    u64 n = (u64)-1;
    if (found != (u64)-1) {
        n = hfiles[found].data_len;
        if (n > cap) n = cap;
        for (u64 j = 0; j < n; j++) out[j] = hfiles[found].data[j];
    }
    spin_unlock_irqrestore(&hfile_lock, lockf);
    return n;
}

/* name of hosted file #index (0 when exhausted) */
u64 bloodos_vfs_host_dir(u64 index, u8 *out, u64 cap) {
    u64 lockf;
    spin_lock_irqsave(&hfile_lock, &lockf);
    u64 count = 0;
    u64 n = 0;
    for (u64 h = 0; h < hfile_count; h++) {
        if (!hfiles[h].used) continue;
        if (count == index) {
            n = hfiles[h].name_len;
            if (n > cap) n = cap;
            for (u64 j = 0; j < n; j++) out[j] = (u8)hfiles[h].name[j];
            break;
        }
        count++;
    }
    spin_unlock_irqrestore(&hfile_lock, lockf);
    return n;
}

/* --- SMP: ACPI MADT parse, x2APIC INIT-SIPI-SIPI, per-CPU state ----------- */

static u64 smp_cpu_count = 1;
static volatile u64 cpu_online[MAX_CPUS];
static volatile u64 cpu_ticks[MAX_CPUS];
static volatile u64 cpu_ipis[MAX_CPUS];
static volatile u64 cpu_idle[MAX_CPUS];
static volatile u64 cpu_work[MAX_CPUS];
static volatile u64 cpu_current[MAX_CPUS]; /* 0 idle slot, 1 worker job running */
static volatile u64 cpu_user[MAX_CPUS];   /* user slots entered on this CPU */
static u64 ap_ctx_rsp[MAX_CPUS];          /* saved AP idle context while a user slot runs */
static volatile u64 ap_rr = 0;
static volatile u64 spawn_owner = 0; /* owner assigned to the next spawned slot */
#define NO_SLOT 0xFFFF
struct ap_job {
    void (*fn)(u64);
    u64 arg;
};
static struct ap_job cpu_rq[MAX_CPUS][32];
static volatile u64 cpu_rq_head[MAX_CPUS];
static volatile u64 cpu_rq_tail[MAX_CPUS];

static void ap_job_worker(u64 idx) {
    volatile u64 sink = idx;
    (void)sink;
}

static int cpu_enqueue(u64 idx, void (*fn)(u64), u64 arg) {
    if (idx == 0 || idx >= MAX_CPUS) return 0;
    u64 tail = cpu_rq_tail[idx];
    if (tail - cpu_rq_head[idx] >= 32) return 0;
    cpu_rq[idx][tail & 31].fn = fn;
    cpu_rq[idx][tail & 31].arg = arg;
    __asm__ volatile("" ::: "memory");
    cpu_rq_tail[idx] = tail + 1;
    return 1;
}

u64 bloodos_smp_work(u64 n) {
    u64 queued = 0;
    for (u64 k = 0; k < n; k++) {
        for (u64 attempt = 0; attempt < MAX_CPUS; attempt++) {
            u64 idx = 1 + ((k + attempt) % (smp_cpu_count > 1 ? smp_cpu_count - 1 : 1));
            if (cpu_online[idx] && cpu_enqueue(idx, ap_job_worker, idx)) { queued++; break; }
        }
    }
    return queued;
}
static u32 cpu_apic_ids[MAX_CPUS];
static u8 ap_stacks[MAX_CPUS][8192] __attribute__((aligned(16)));

static void smp_tlb_shootdown(void);
u64 bloodos_spawn_user(u64 prog);
void bloodos_context_switch(u64 *save_rsp, u64 new_rsp);
static u64 ap_next_slot(u64 cpu);
static void ap_run_slot(u64 cpu, u64 slot);
static u64 ap_ready_load(u64 cpu);

static int bytes_eq(const void *a, const char *b, u64 n) {
    const u8 *x = (const u8 *)a;
    for (u64 i = 0; i < n; i++) if (x[i] != (u8)b[i]) return 0;
    return 1;
}

struct rsdp {
    char sig[8];
    u8 checksum;
    char oem[6];
    u8 rev;
    u32 rsdt;
    u32 length;
    u64 xsdt;
    u8 ext;
    u8 res[3];
} __attribute__((packed));

static u64 acpi_collect_cpus(void) {
    u64 rsdp_addr = 0;
    for (u64 p = 0xE0000; p < 0x100000; p += 16) {
        if (bytes_eq((const void *)p, "RSD PTR ", 8)) { rsdp_addr = p; break; }
    }
    if (rsdp_addr == 0) return 0;
    const struct rsdp *r = (const struct rsdp *)rsdp_addr;
    u64 madt = 0;
    if (r->rev >= 2 && r->xsdt != 0) {
        const u8 *xsdt = (const u8 *)r->xsdt;
        u64 len = *(const u64 *)(xsdt + 4);
        for (u64 off = 36; off + 8 <= len && off < 4096; off += 8) {
            u64 t = *(const u64 *)(xsdt + off);
            if (bytes_eq((const void *)t, "APIC", 4)) { madt = t; break; }
        }
    } else if (r->rsdt != 0) {
        const u8 *rsdt = (const u8 *)(usize)r->rsdt;
        u32 len = *(const u32 *)(rsdt + 4);
        for (u64 off = 36; off + 4 <= len && off < 4096; off += 4) {
            u64 t = *(const u32 *)(rsdt + off);
            if (bytes_eq((const void *)(usize)t, "APIC", 4)) { madt = t; break; }
        }
    }
    if (madt == 0) return 0;
    const u8 *m = (const u8 *)madt;
    u32 mlen = *(const u32 *)(m + 4);
    u64 n = 0;
    u64 off = 44;
    while (off + 2 <= mlen && n < MAX_CPUS) {
        u8 type = m[off];
        u8 elen = m[off + 1];
        if (elen < 2) break;
        if (type == 0 && elen >= 8) {
            u32 flags = *(const u32 *)(m + off + 4);
            if (flags & 1) cpu_apic_ids[n++] = m[off + 3];
        } else if (type == 9 && elen >= 12) {
            u32 xid = *(const u32 *)(m + off + 4);
            u32 flags = *(const u32 *)(m + off + 8);
            if (flags & 1) cpu_apic_ids[n++] = xid;
        }
        off += elen;
    }
    return n;
}

static int x2apic_available(void) {
    u32 a, b, cc, d;
    __asm__ volatile("cpuid" : "=a"(a), "=b"(b), "=c"(cc), "=d"(d) : "a"(1));
    return (cc >> 21) & 1;
}

static void x2apic_init_local(void) {
    u64 base = rdmsr(0x1B);
    base |= (1ULL << 10) | (1ULL << 11);
    wrmsr(0x1B, base);
    wrmsr(0x80F, 0x1FF); /* SVR: software enable + spurious vector 0xFF */
}

static void x2apic_send_ipi(u32 dest, u32 low) {
    wrmsr(0x830, ((u64)dest << 32) | (u64)low);
    for (u64 i = 0; i < 1000000; i++) {
        if ((rdmsr(0x830) & (1ULL << 12)) == 0) break;
    }
}

static void ticks_delay(u64 n) {
    u64 s = timer_ticks;
    while (timer_ticks - s < n) __asm__ volatile("pause");
}

void bloodos_irq14_isr(void) {
    (void)inb(0x1F7);          /* clear the drive's interrupt request */
    outb(0xA0, 0x20);          /* slave PIC EOI */
    outb(0x20, 0x20);          /* master PIC EOI */
}

static u64 ap_next_slot(u64 cpu) {
    for (u64 i = 1; i < nthreads; i++) {
        if (threads[i].owner == cpu && threads[i].state == 0) return i;
    }
    return NO_SLOT;
}

static void ap_run_slot(u64 cpu, u64 slot) {
    struct thread *t = &threads[slot];
    t->state = 1;
    t->cpu = cpu;
    cpus[cpu].current = slot;
    cpus[cpu].kstack_top = t->kstack_top;
    tss[cpu].rsp0 = t->kstack_top;
    load_cr3(t->cr3);
    cpu_user[cpu]++;
    bloodos_context_switch(&ap_ctx_rsp[cpu], t->rsp);
    load_cr3(kernel_cr3);
    cpus[cpu].current = NO_SLOT;
    cpus[cpu].kstack_top = (u64)&ap_stacks[cpu][8192];
    tss[cpu].rsp0 = cpus[cpu].kstack_top;
}

u64 bloodos_smp_spawn(u64 prog) {
    if (smp_cpu_count < 2) return 0;
    /* least-loaded online AP, round robin on ties */
    u64 cpu = 0;
    u64 best = ~0ULL;
    for (u64 step = 0; step < smp_cpu_count - 1; step++) {
        u64 k = 1 + ((ap_rr + step) % (smp_cpu_count - 1));
        if (!cpu_online[k]) continue;
        u64 load = ap_ready_load(k);
        if (load < best) { best = load; cpu = k; }
    }
    ap_rr++;
    if (cpu == 0 || cpu >= MAX_CPUS) return 0;
    spawn_owner = cpu;
    u64 id = bloodos_spawn_user(prog);
    spawn_owner = 0;
    if (id == 0) return 0;
    return id;
}

u64 bloodos_cpu_user(u64 i) { return i < MAX_CPUS ? cpu_user[i] : 0; }

static u64 ap_ready_load(u64 cpu) {
    u64 n = 0;
    for (u64 i = 1; i < nthreads; i++) {
        if (threads[i].owner == cpu && threads[i].state == 0) n++;
    }
    return n;
}

u64 bloodos_cpu_ready(u64 cpu) {
    if (cpu >= MAX_CPUS) return 0;
    for (u64 i = 1; i < nthreads; i++) {
        if (threads[i].owner == cpu && threads[i].state == 0) return ap_ready_load(cpu);
    }
    return 0;
}

/* move ready user slots from an overloaded AP to an idle one */
u64 bloodos_smp_balance(void) {
    u64 moved = 0;
    if (smp_cpu_count < 2) return 0;
    for (u64 from = 1; from < smp_cpu_count; from++) {
        for (u64 to = 1; to < smp_cpu_count; to++) {
            if (from == to || !cpu_online[from] || !cpu_online[to]) continue;
            if (ap_ready_load(from) >= 2 && ap_ready_load(to) == 0) {
                for (u64 i = 1; i < nthreads; i++) {
                    if (threads[i].owner == from && threads[i].state == 0) {
                        threads[i].owner = to;
                        moved++;
                        break;
                    }
                }
            }
        }
    }
    return moved;
}
u64 bloodos_thread_cpu(u64 i) { return i < nthreads ? threads[i].cpu : 0; }

void bloodos_apitimer_isr(void) {
    u64 idx = 0;
    __asm__ volatile("mov %%gs:16, %0" : "=r"(idx));
    if (idx < MAX_CPUS) cpu_ticks[idx]++;
    wrmsr(0x80B, 0); /* x2APIC EOI */
}

void ap_main(u64 idx) {
    x2apic_init_local(); /* the AP's LAPIC is in xAPIC mode after INIT */
    if (idx < MAX_CPUS) {
        u16 sel = (u16)((GDT_TSS_BASE + 2 * idx) * 8);
        tss[idx].rsp0 = (u64)&ap_stacks[idx][8192];
        __asm__ volatile("ltr %0" : : "r"(sel)); /* per-CPU TSS: its own rsp0 */
        cpu_online[idx] = 1;
    }
    wrmsr(0x83E, 0x3);     /* LAPIC timer: divide by 16 */
    wrmsr(0x832, 0x20082); /* periodic timer, vector 0x82 */
    wrmsr(0x838, 0x100000); /* initial count */
    __asm__ volatile("sti");
    for (;;) {
        u64 slot = ap_next_slot(idx);
        if (slot != NO_SLOT) {
            ap_run_slot(idx, slot);
            continue;
        }
        u64 head = cpu_rq_head[idx];
        u64 tail = cpu_rq_tail[idx];
        if (head != tail) {
            struct ap_job j = cpu_rq[idx][head & 31];
            cpu_rq_head[idx] = head + 1;
            cpu_current[idx] = 1;
            j.fn(j.arg);
            cpu_work[idx]++;
            cpu_current[idx] = 0;
        } else {
            cpu_idle[idx]++;
            __asm__ volatile("pause");
        }
    }
}

void bloodos_ipi_isr(void) {
    u64 cr3;
    __asm__ volatile("mov %%cr3, %0" : "=r"(cr3));
    __asm__ volatile("mov %0, %%cr3" : : "r"(cr3) : "memory");
    wrmsr(0x80B, 0); /* x2APIC EOI */
    u64 idx = 0;
    __asm__ volatile("mov %%gs:16, %0" : "=r"(idx));
    if (idx < MAX_CPUS) cpu_ipis[idx]++;
}

static void smp_tlb_shootdown(void) {
    for (u64 i = 1; i < smp_cpu_count; i++) {
        if (cpu_online[i]) x2apic_send_ipi(cpu_apic_ids[i], 0x81);
    }
}

static void smp_init(void) {
    if (!x2apic_available()) {
        bloodos_serial_puts("[smp] x2APIC not available: single CPU only\n");
        return;
    }
    bloodos_serial_puts("[smp] x2apic supported, enabling\n");
    x2apic_init_local();
    bloodos_serial_puts("[smp] scanning ACPI\n");
    u64 n = acpi_collect_cpus();
    bloodos_serial_puts("[smp] madt cpu entries: ");
    serial_put_hex(n);
    bloodos_serial_puts("\n");
    if (n == 0) {
        bloodos_serial_puts("[smp] no MADT: single CPU only\n");
        return;
    }
    u32 bsp_apic = (u32)rdmsr(0x802);
    u64 bsp_at = (u64)-1;
    for (u64 i = 0; i < n; i++) if (cpu_apic_ids[i] == bsp_apic) { bsp_at = i; break; }
    if (bsp_at == (u64)-1) {
        bloodos_serial_puts("[smp] BSP APIC id not in MADT\n");
        return;
    }
    u32 tmp = cpu_apic_ids[0];
    cpu_apic_ids[0] = cpu_apic_ids[bsp_at];
    cpu_apic_ids[bsp_at] = tmp;
    smp_cpu_count = n;
    cpu_online[0] = 1;
    if (n == 1) {
        bloodos_serial_puts("[smp] 1 CPU online (BSP)\n");
        return;
    }
    u64 tramp_len = (u64)(ap_trampoline_end - ap_trampoline);
    mem_copy((void *)0x8000, ap_trampoline, tramp_len);
    /* kernel GDT copy + 10-byte lgdt pointer used once long mode is on */
    mem_copy((void *)0x8B00, (const void *)&gdt[0], sizeof(gdt));
    *(volatile u16 *)0x8AE0 = (u16)(sizeof(gdt) - 1);
    *(volatile u64 *)0x8AE2 = 0x8B00;
    /* temporary 32-bit GDT: 0x08 code32, 0x10 data, 0x18 code64 */
    *(volatile u64 *)0x8C00 = 0;
    *(volatile u64 *)0x8C08 = 0x00CF9A000000FFFFULL;
    *(volatile u64 *)0x8C10 = 0x00CF92000000FFFFULL;
    *(volatile u64 *)0x8C18 = 0x00AF9A000000FFFFULL;
    *(volatile u16 *)0x8E00 = 0x1F;
    *(volatile u32 *)0x8E02 = 0x8C00;
    for (u64 i = 1; i < n; i++) {
        *(volatile u64 *)0x8F00 = i;
        *(volatile u64 *)0x8F18 = idt_global.base;
        *(volatile u64 *)0x8F20 = idt_global.limit;
        *(volatile u64 *)0x8F28 = (u64)&pml4_table[0];
        *(volatile u64 *)0x8F30 = (u64)&ap_stacks[i][8192];
        *(volatile u64 *)0x8F38 = (u64)&cpus[i];
        *(volatile u64 *)0x8F40 = (u64)&ap_main;
        cpus[i].index = i;
        u32 apic = cpu_apic_ids[i];
        bloodos_serial_puts("[smp] starting AP apic ");
        serial_put_hex(apic);
        bloodos_serial_puts("\n");
        x2apic_send_ipi(apic, 0x00004500); /* INIT assert */
        bloodos_serial_puts("[smp] init sent\n");
        ticks_delay(2);
        x2apic_send_ipi(apic, 0x00000608); /* SIPI vector 0x08 -> 0x8000 */
        bloodos_serial_puts("[smp] sipi sent\n");
        ticks_delay(1);
        x2apic_send_ipi(apic, 0x00000608);
        for (u64 spin = 0; spin < 50 && !cpu_online[i]; spin++) ticks_delay(1);
    }
    u64 online = 1;
    for (u64 i = 1; i < n; i++) if (cpu_online[i]) online++;
    bloodos_serial_puts("[smp] CPUs online: ");
    serial_put_hex(online);
    bloodos_serial_puts("\n");
}

u64 bloodos_cpu_count(void) { return smp_cpu_count; }
u64 bloodos_cpu_online(u64 i) { return i < MAX_CPUS ? cpu_online[i] : 0; }
u64 bloodos_cpu_ticks(u64 i) { return i < MAX_CPUS ? cpu_ticks[i] : 0; }
u64 bloodos_cpu_ipis(u64 i) { return i < MAX_CPUS ? cpu_ipis[i] : 0; }
u64 bloodos_cpu_idle(u64 i) { return i < MAX_CPUS ? cpu_idle[i] : 0; }
u64 bloodos_cpu_work(u64 i) { return i < MAX_CPUS ? cpu_work[i] : 0; }
u64 bloodos_cpu_current(u64 i) { return i < MAX_CPUS ? cpu_current[i] : 0; }

/* --- polled ATA PIO on the primary channel: one sector per call ------------ */

static spinlock_t disk_lock = SPIN_INIT;

static int ata_wait(u8 want_drq) {
    for (u64 i = 0; i < 2000000; i++) {
        u8 st = inb(0x1F7);
        if (st & 0x80) continue;          /* busy */
        if (st & 0x01) return 1;          /* error */
        if (want_drq == 0) return 0;
        if (st & 0x08) return 0;          /* data request */
    }
    return 1;
}

static u64 disk_dev = 0;    /* 0 = auto, 1 = NVMe namespace 1, 2 = ATA primary master */

static u64 ata_identify_sectors(void) {
    if (ata_wait(0)) return 0;
    outb(0x1F6, 0xE0);
    outb(0x1F2, 0);
    outb(0x1F3, 0);
    outb(0x1F4, 0);
    outb(0x1F5, 0);
    outb(0x1F7, 0xEC);                   /* IDENTIFY DEVICE */
    for (int i = 0; i < 4; i++) (void)inb(0x3F6);
    if (ata_wait(1)) return 0;
    u16 w[256];
    for (u32 i = 0; i < 256; i++) w[i] = inw(0x1F0);
    return (u64)w[60] | ((u64)w[61] << 16);
}

u64 bloodos_disk_capacity(u64 dev) {
    if (dev == 1) return nvme_nsze;
    if (dev == 0) return ata_identify_sectors();
    return 0;
}

u64 bloodos_disk_select(u64 dev) {
    if (dev == 0) { disk_dev = 2; return 1; }
    if (dev == 1) {
        if (!nvme_online) return 0;
        disk_dev = 1;
        return 1;
    }
    return 0;
}

static int disk_use_nvme(void) {
    if (disk_dev == 1) return nvme_online;
    if (disk_dev == 2) return 0;
    return nvme_online;
}

u64 bloodos_disk_read(u64 lba, u8 *out, u64 cap) {
    if (out == 0 || cap < 512 || lba > 0x0FFFFFFFULL) return (u64)-1;
    u64 lockf;
    spin_lock_irqsave(&disk_lock, &lockf);
    u64 rc = 0;
    if (disk_use_nvme()) {
        rc = nvme_sector(0, lba, 0, out) ? 512 : (u64)-1;
        spin_unlock_irqrestore(&disk_lock, lockf);
        return rc;
    }
    if (ata_wait(0)) rc = (u64)-1;
    else {
    outb(0x1F6, (u8)(0xE0 | ((lba >> 24) & 0x0F)));
    outb(0x1F2, 1);
    outb(0x1F3, (u8)(lba & 0xFF));
    outb(0x1F4, (u8)((lba >> 8) & 0xFF));
    outb(0x1F5, (u8)((lba >> 16) & 0xFF));
    outb(0x1F7, 0x20);                    /* READ SECTORS */
    for (int i = 0; i < 4; i++) (void)inb(0x3F6);
    if (ata_wait(1)) rc = (u64)-1;
    else {
        for (u64 i = 0; i < 256; i++) {
            u16 w = inw(0x1F0);
            out[2 * i] = (u8)(w & 0xFF);
            out[2 * i + 1] = (u8)(w >> 8);
        }
        rc = 512;
    }
    }
    spin_unlock_irqrestore(&disk_lock, lockf);
    return rc;
}

u64 bloodos_disk_write(u64 lba, const u8 *in, u64 len) {
    if (in == 0 || len < 512 || lba > 0x0FFFFFFFULL) return (u64)-1;
    u64 lockf;
    spin_lock_irqsave(&disk_lock, &lockf);
    u64 rc = 0;
    if (disk_use_nvme()) {
        rc = nvme_sector(1, lba, in, 0) ? 512 : (u64)-1;
        spin_unlock_irqrestore(&disk_lock, lockf);
        return rc;
    }
    if (ata_wait(0)) rc = (u64)-1;
    else {
        outb(0x1F6, (u8)(0xE0 | ((lba >> 24) & 0x0F)));
        outb(0x1F2, 1);
        outb(0x1F3, (u8)(lba & 0xFF));
        outb(0x1F4, (u8)((lba >> 8) & 0xFF));
        outb(0x1F5, (u8)((lba >> 16) & 0xFF));
        outb(0x1F7, 0x30); /* WRITE SECTORS */
        for (int i = 0; i < 4; i++) (void)inb(0x3F6);
        if (ata_wait(1)) rc = (u64)-1;
        else {
            for (u64 i = 0; i < 256; i++) {
                u16 w = (u16)in[2 * i] | ((u16)in[2 * i + 1] << 8);
                outw(0x1F0, w);
            }
            for (int i = 0; i < 4; i++) (void)inb(0x3F6);
            if (ata_wait(0)) rc = (u64)-1;
            else {
                outb(0x1F7, 0xE7); /* cache flush */
                rc = ata_wait(0) ? (u64)-1 : 512;
            }
        }
    }
    spin_unlock_irqrestore(&disk_lock, lockf);
    return rc;
}

static void initrd_publish(void) {
    hfile_count = 0;
    for (u64 i = 0; i < HFILE_MAX; i++) hfiles[i].used = 0;
    bloodos_vfs_publish((const u8 *)"init.elf", 8, initrd_init_elf, initrd_init_elf_len);
}

static int user_ptr_ok(u64 p, u64 len) {
    u64 end = USER_VA_BASE + USER_REGION_SIZE;
    if (p < USER_VA_BASE || p > end) return 0;
    if (len > end - p) return 0;
    struct thread *t = &threads[current_thread];
    if (t->upt == 0) return 0;
    u64 first = (p - USER_VA_BASE) >> 12;
    u64 last = len == 0 ? first : ((p - USER_VA_BASE + len - 1) >> 12);
    for (u64 i = first; i <= last && i < REGION_PAGES; i++) {
        if ((t->upt[i] & 1) == 0) return 0;
    }
    return 1;
}

/* resolve a copy-on-write PTE for slot at va: allocate a private page when shared */
static int cow_fault(u64 slot, u64 va) {
    struct thread *t = &threads[slot];
    if (t->upt == 0) return 0;
    if (va < USER_VA_BASE || va >= USER_VA_BASE + USER_REGION_SIZE) return 0;
    u64 idx = (va - USER_VA_BASE) >> 12;
    u64 pte = t->upt[idx];
    if ((pte & 1) == 0) return 0;
    if ((pte & PTE_COW) == 0) return (pte & 2) != 0;
    u64 old_pa = pte & ~0xFFFULL;
    if (page_refcount(old_pa) > 1) {
        u64 np = page_alloc();
        if (np == 0) return 0;
        mem_copy((void *)np, (const void *)old_pa, PAGE_SIZE);
        page_unref(old_pa);
        t->upt[idx] = np | 0x7;
    } else {
        t->upt[idx] = old_pa | 0x7;
    }
    if (slot == current_thread) __asm__ volatile("invlpg (%0)" : : "r"(va) : "memory");
    smp_tlb_shootdown();
    return 1;
}

/* pointer to a kernel-writable copy of the page holding va (COW resolved) */
static u8 *user_page_writable(u64 slot, u64 va) {
    struct thread *t = &threads[slot];
    if (t->upt == 0) return 0;
    if (va < USER_VA_BASE || va >= USER_VA_BASE + USER_REGION_SIZE) return 0;
    u64 idx = (va - USER_VA_BASE) >> 12;
    u64 pte = t->upt[idx];
    if ((pte & 1) == 0) return 0;
    if ((pte & PTE_COW) != 0) {
        if (!cow_fault(slot, va)) return 0;
        pte = t->upt[idx];
    }
    return (u8 *)((pte & ~0xFFFULL) + (va & 0xFFF));
}

/* kernel copies into/out of a process region (used by syscalls and the loader) */
static int user_write(u64 slot, u64 va, const u8 *src, u64 len) {
    u64 done = 0;
    while (done < len) {
        u64 cur = va + done;
        u8 *p = user_page_writable(slot, cur);
        if (p == 0) return 0;
        u64 n = PAGE_SIZE - (cur & 0xFFF);
        if (n > len - done) n = len - done;
        mem_copy(p, src + done, n);
        done += n;
    }
    return 1;
}



/* replace a slot's whole user region with 512 fresh private pages */
static int user_reset_region(u64 slot) {
    struct thread *t = &threads[slot];
    if (t->upt == 0) return 0;
    for (u64 i = 0; i < REGION_PAGES; i++) {
        u64 pte = t->upt[i];
        if (pte & 1) page_unref(pte & ~0xFFFULL);
        u64 np = page_alloc();
        if (np == 0) return 0;
        t->upt[i] = np | 0x7;
    }
    if (slot == current_thread) load_cr3(threads[slot].cr3);
    return 1;
}

/* drop a process's user pages (refcounted) and its page-table pages */
static void free_user_mem(u64 slot) {
    struct thread *t = &threads[slot];
    if (t->upt != 0) {
        for (u64 i = 0; i < REGION_PAGES; i++) {
            u64 pte = t->upt[i];
            if (pte & 1) page_unref(pte & ~0xFFFULL);
            t->upt[i] = 0;
        }
        t->upt = 0;
    }
    pt_free_slot((int)slot);
    smp_tlb_shootdown();
}

static void user_init(void) {
    static const u64 kcode = 0x00AF9A000000FFFFULL;
    static const u64 kdata = 0x00CF92000000FFFFULL;
    static const u64 ucode = 0x00AFFA000000FFFFULL;
    static const u64 udata = 0x00CFF2000000FFFFULL;
    for (usize i = 0; i < sizeof(gdt) / sizeof(gdt[0]); i++) gdt[i] = 0;
    gdt[1] = kcode;
    gdt[2] = kdata;
    gdt[3] = udata;  /* 0x18: sysret loads SS = STAR[63:48]+8 */
    gdt[4] = ucode;  /* 0x20: sysret loads CS = STAR[63:48]+16 -> 0x23 */
    for (u64 cpu = 0; cpu < MAX_CPUS; cpu++) {
        for (usize i = 0; i < sizeof(struct tss64); i++) ((u8 *)&tss[cpu])[i] = 0;
        u64 base = (u64)&tss[cpu];
        gdt[GDT_TSS_BASE + 2 * cpu] = (u64)103 | ((base & 0xFFFFFFULL) << 16) | (0x89ULL << 40) | (((base >> 24) & 0xFFULL) << 56);
        gdt[GDT_TSS_BASE + 2 * cpu + 1] = base >> 32;
        tss[cpu].rsp0 = (u64)&proc_kstack[0][THREAD_STACK];
        tss[cpu].iomap_base = (u16)sizeof(struct tss64);
    }
    struct gdt_ptr gp;
    gp.limit = (u16)(sizeof(gdt) - 1);
    gp.base = (u64)&gdt[0];
    __asm__ volatile("lgdt %0" : : "m"(gp));
    u16 sel = (u16)((GDT_TSS_BASE) * 8);
    __asm__ volatile("ltr %0" : : "r"(sel));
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

extern void probe_start(void);
extern void probe_fixup(void);
extern u64 probe_active;

/* Kernel-mode probe (see boot.S bloodos_probe_read): a fault inside the probe
 * window is turned into a return to the fixup label instead of a panic. */
u64 bloodos_probe_read(u64 addr, u64 *out);

u64 bloodos_probe_kernel_read(u64 addr, u64 *out) { return bloodos_probe_read(addr, out); }

static u64 probe_ok = 0;

u64 bloodos_probe_value(u64 addr) {
    u64 v = 0;
    probe_ok = bloodos_probe_read(addr, &v);
    return v;
}

u64 bloodos_probe_ok(void) { return probe_ok; }

static void swlog_dump(void);
u64 bloodos_exception_handler(u64 vector, u64 errcode, u64 rip, u64 cs, u64 *frame) {
    u64 cr2 = 0;
    if (probe_active != 0 && cs != 3 && rip >= (u64)&probe_start && rip < (u64)&probe_fixup) {
        probe_active = 0;
        if (frame != 0) frame[17] = (u64)&probe_fixup;
        bloodos_serial_puts("PROBE: kernel fault recovered at ");
        serial_put_hex(rip);
        bloodos_serial_puts("\n");
        return 1;
    }
    if (vector == 14) __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
    outb(0x20, 0x20);
    if (vector == 14 && (errcode & 2) != 0 && (cs & 3) == 3) {
        if (cow_fault(current_thread, cr2)) return 1; /* copy-on-write resolved */
    }
    if ((cs & 3) == 3) {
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
        bloodos_serial_puts("  action: slot marked exited with status 139");
        bloodos_serial_puts("\n");
        struct thread *t = &threads[current_thread];
        t->exit_code = 139;
        t->state = 2;
        free_user_mem(current_thread);
        sched_pick();
        for (;;) __asm__ volatile("hlt");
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
    bloodos_serial_puts("  cpu:    ");
    serial_put_hex(cpu_index());
    bloodos_serial_puts(nl);
    bloodos_serial_puts("  slot:   ");
    serial_put_hex(cpus[cpu_index()].current);
    bloodos_serial_puts(nl);
    bloodos_serial_puts("  rsp:    ");
    serial_put_hex((u64)frame);
    bloodos_serial_puts(nl);
    bloodos_serial_puts("  cs:     ");
    serial_put_hex(cs);
    bloodos_serial_puts(nl);
    bloodos_serial_puts("  irsp:   ");
    serial_put_hex(frame ? frame[20] : 0);
    bloodos_serial_puts(nl);
    bloodos_serial_puts("  tsp:    ");
    serial_put_hex(threads[cpus[cpu_index()].current].rsp);
    bloodos_serial_puts(nl);
    for (u64 di = 0; frame != 0 && di < 8; di++) {
        bloodos_serial_puts("  d:      ");
        serial_put_hex(frame[22 + di]);
        bloodos_serial_puts(nl);
    }
    bloodos_serial_puts(nl);
    if (vector == 14) {
        bloodos_serial_puts("  cr2:    ");
        serial_put_hex(cr2);
        bloodos_serial_puts(nl);
    }
    swlog_dump();
    bloodos_serial_puts("  action: halting machine");
    bloodos_serial_puts(nl);
    bloodos_qemu_exit(0x11);
    return 0;
}

void bloodos_panic_trigger(void) {
    __asm__ volatile("ud2");
    for (;;) __asm__ volatile("hlt");
}

extern void bloodos_context_switch(u64 *save_rsp, u64 new_rsp);
extern void bloodos_thread_trampoline(void);
extern void bloodos_user_start(void);

static void mem_zero(void *p, usize n) {
    u8 *d = (u8 *)p;
    for (usize i = 0; i < n; i++) d[i] = 0;
}

static void mem_copy(void *dst, const void *src, usize n) {
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;
    for (usize i = 0; i < n; i++) d[i] = s[i];
}

void bloodos_thread_entry(u64 idx) {
    struct thread *t = &threads[idx];
    for (;;) {
        t->counter++;
        __asm__ volatile("pause");
    }
}

struct swlog_ent {
    u64 cpu;
    u64 prev;
    u64 cand;
    u64 rsp;
    u64 ticks;
};
static struct swlog_ent swlog[16];
static volatile u64 swlog_n = 0;

static void swlog_add(u64 prev, u64 cand, u64 rsp) {
    u64 i = swlog_n++ & 15;
    swlog[i].cpu = cpu_index();
    swlog[i].prev = prev;
    swlog[i].cand = cand;
    swlog[i].rsp = rsp;
    swlog[i].ticks = timer_ticks;
}

static void swlog_dump(void) {
    const char *nl = "\n";
    for (u64 k = 0; k < 8; k++) {
        u64 i = (swlog_n + 16 - 8 + k) & 15;
        bloodos_serial_puts("  sw: cpu ");
        serial_put_hex(swlog[i].cpu);
        bloodos_serial_puts(" prev ");
        serial_put_hex(swlog[i].prev);
        bloodos_serial_puts(" cand ");
        serial_put_hex(swlog[i].cand);
        bloodos_serial_puts(" rsp ");
        serial_put_hex(swlog[i].rsp);
        bloodos_serial_puts(nl);
    }
}

static void sched_pick(void) {
    u64 cpu = cpu_index();
    if (cpu != 0) {
        u64 prev = current_thread;
        u64 cand = NO_SLOT;
        for (u64 i = 1; i < nthreads; i++) {
            if (threads[i].owner == cpu && threads[i].state == 0) { cand = i; break; }
        }
        if (threads[prev].state == 1) threads[prev].state = 0;
        if (cand == NO_SLOT) {
            cpus[cpu].current = NO_SLOT;
            cpus[cpu].kstack_top = (u64)&ap_stacks[cpu][8192];
            tss[cpu].rsp0 = cpus[cpu].kstack_top;
            swlog_add(prev, 0xFFFE, ap_ctx_rsp[cpu]);
            bloodos_context_switch(&threads[prev].rsp, ap_ctx_rsp[cpu]);
        } else {
            swlog_add(prev, cand, threads[cand].rsp);
            threads[cand].state = 1;
            threads[cand].cpu = cpu;
            cpus[cpu].current = cand;
            cpus[cpu].kstack_top = threads[cand].kstack_top;
            tss[cpu].rsp0 = threads[cand].kstack_top;
            load_cr3(threads[cand].cr3);
            bloodos_context_switch(&threads[prev].rsp, threads[cand].rsp);
        }
        return;
    }
    u64 n = nthreads;
    u64 prev = current_thread;
    u64 cand = prev;
    for (u64 step = 1; step <= n; step++) {
        u64 i = (prev + step) % n;
        if (threads[i].state != 2 && threads[i].owner == 0) { cand = i; break; }
    }
    if (cand == prev) return;
    swlog_add(prev, cand, threads[cand].rsp);
    if (threads[prev].state == 1) threads[prev].state = 0;
    threads[cand].state = 1;
    threads[cand].cpu = 0;
    current_thread = cand;
    cpus[cpu_index()].kstack_top = threads[cand].kstack_top;
    if (threads[cand].kind == 1) {
        tss[cpu_index()].rsp0 = threads[cand].kstack_top;
        load_cr3(threads[cand].cr3);
    } else {
        /* a kernel thread never enters ring 3: point the TSS at the boot stack
         * so a stray ring-3 entry cannot land on a recycled slot's stack */
        tss[cpu_index()].rsp0 = (u64)&ap_stacks[0][8192];
        load_cr3(kernel_cr3);
    }
    bloodos_context_switch(&threads[prev].rsp, threads[cand].rsp);
}

static u64 pick_free_slot(void) {
    for (u64 i = 1; i < SLOT_MAX; i++) {
        if (i >= nthreads) return i;
        if (threads[i].state == 2) return i;
    }
    return SLOT_MAX;
}

extern void bloodos_user_start_fork(void);

static void threads_init(void) {
    wrmsr(0xC0000101, (u64)&cpus[0]); /* per-CPU GS must be live before current_thread */
    kernel_cr3 = (u64)&pml4_table[0];
    pt_init();
    mem_zero(&threads[0], sizeof(threads[0]));
    threads[0].id = 1;
    threads[0].name = "shell";
    threads[0].state = 1;
    threads[0].kind = 0;
    threads[0].cr3 = kernel_cr3;
    nthreads = 1;
    current_thread = 0;
    next_thread_id = 2;
    sched_enabled = 1;
}

static u64 syscall_dispatch(struct syscall_frame *f);

void bloodos_syscall_handler(struct syscall_frame *f) {
    f->rax = syscall_dispatch(f); /* the stub pops this rax back into the user context */
}

static u64 user_read_cstr(u64 va, char *out, u64 cap) {
    if (!user_ptr_ok(va, 1)) return 0;
    u64 n = 0;
    while (n + 1 < cap) {
        if (!user_ptr_ok(va + n, 1)) break;
        u8 ch = *(volatile u8 *)(va + n);
        if (ch == 0) break;
        out[n++] = (char)ch;
    }
    out[n] = 0;
    return n;
}

static int elf_load_image(const u8 *img, u64 img_len, u64 slot, u64 *entry_out) {
    if (img_len < sizeof(struct elf64_ehdr)) return 0;
    const struct elf64_ehdr *eh = (const struct elf64_ehdr *)img;
    if (eh->ident[0] != 0x7f || eh->ident[1] != 'E' || eh->ident[2] != 'L' || eh->ident[3] != 'F') return 0;
    if (eh->ident[4] != 2 || eh->machine != 62 || eh->type != 2) return 0;
    if (eh->entry < USER_VA_BASE || eh->entry >= USER_VA_BASE + USER_REGION_SIZE) return 0;
    if (eh->phnum == 0 || eh->phnum > 16) return 0;
    for (u16 i = 0; i < eh->phnum; i++) {
        u64 poff = eh->phoff + (u64)i * eh->phentsize;
        if (poff + sizeof(struct elf64_phdr) > img_len) return 0;
        const struct elf64_phdr *ph = (const struct elf64_phdr *)(img + poff);
        if (ph->type != 1) continue;
        if (ph->vaddr < USER_VA_BASE) return 0;
        if (ph->vaddr - USER_VA_BASE + ph->memsz > USER_REGION_SIZE) return 0;
        if (ph->offset + ph->filesz > img_len) return 0;
    }
    if (!user_reset_region(slot)) return 0;
    for (u16 i = 0; i < eh->phnum; i++) {
        const struct elf64_phdr *ph = (const struct elf64_phdr *)(img + eh->phoff + (u64)i * eh->phentsize);
        if (ph->type != 1) continue;
        if (!user_write(slot, ph->vaddr, img + ph->offset, ph->filesz)) return 0;
    }
    *entry_out = eh->entry;
    return 1;
}

static u64 do_exec(struct syscall_frame *f, struct thread *t) {
    u64 plen = f->rsi;
    if (plen == 0 || plen > 23) return (u64)-1;
    if (!user_ptr_ok(f->rdi, plen)) return (u64)-1;
    char name[24];
    for (u64 j = 0; j < plen; j++) name[j] = (char)((const u8 *)f->rdi)[j];
    name[plen] = 0;

    char args[4][32];
    char envs[4][32];
    u64 argc = 0, envc = 0;
    if (f->rdx != 0 && user_ptr_ok(f->rdx, 8)) {
        for (u64 i = 0; i < 4; i++) {
            if (!user_ptr_ok(f->rdx + i * 8, 8)) break;
            u64 sp = *(volatile u64 *)(f->rdx + i * 8);
            if (sp == 0) break;
            user_read_cstr(sp, args[argc], 32);
            argc++;
        }
    }
    if (f->rcx != 0 && user_ptr_ok(f->rcx, 8)) {
        for (u64 i = 0; i < 4; i++) {
            if (!user_ptr_ok(f->rcx + i * 8, 8)) break;
            u64 sp = *(volatile u64 *)(f->rcx + i * 8);
            if (sp == 0) break;
            user_read_cstr(sp, envs[envc], 32);
            envc++;
        }
    }

    u64 slot = current_thread;
    u64 entry = 0;
    const char *prog_name = 0;
    u64 prog_caps = t->caps;

    u64 hfound = (u64)-1;
    for (u64 h = 0; h < hfile_count; h++) {
        if (!hfiles[h].used || hfiles[h].name_len != plen) continue;
        int match = 1;
        for (u64 j = 0; j < plen; j++)
            if ((u8)hfiles[h].name[j] != (u8)name[j]) { match = 0; break; }
        if (match) { hfound = h; break; }
    }
    if (hfound != (u64)-1) {
        if (!elf_load_image(hfiles[hfound].data, hfiles[hfound].data_len, slot, &entry)) return (u64)-1;
        prog_name = hfiles[hfound].name;
        prog_caps = CAP_CONSOLE | CAP_TICKS | CAP_VFS;
    } else {
        u64 prog = UBLOB_COUNT;
        for (u64 k = 0; k < UBLOB_COUNT; k++) {
            const char *nm = ublobs[k].name;
            u64 nl = 0;
            while (nm[nl] != 0) nl++;
            if (nl != plen) continue;
            int match = 1;
            for (u64 j = 0; j < plen; j++)
                if (nm[j] != name[j]) { match = 0; break; }
            if (match) { prog = k; break; }
        }
        if (prog == UBLOB_COUNT) return (u64)-1;
        if (!user_reset_region(slot)) return (u64)-1;
        if (!user_write(slot, USER_VA_BASE, ublobs[prog].start, (u64)(ublobs[prog].end - ublobs[prog].start)))
            return (u64)-1;
        entry = USER_VA_BASE;
        prog_name = ublobs[prog].name;
        prog_caps = ublobs[prog].caps;
    }

    u8 sbuf[512];
    u64 slen = 0;
    u64 arg_off[4];
    u64 env_off[4];
    for (u64 i = 0; i < argc; i++) {
        arg_off[i] = slen;
        u64 len = 0;
        while (args[i][len] != 0) len++;
        for (u64 j = 0; j <= len; j++) sbuf[slen++] = (u8)args[i][j];
    }
    for (u64 i = 0; i < envc; i++) {
        env_off[i] = slen;
        u64 len = 0;
        while (envs[i][len] != 0) len++;
        for (u64 j = 0; j <= len; j++) sbuf[slen++] = (u8)envs[i][j];
    }
    slen = (slen + 7) & ~7ULL;
    u64 sbuf_base = USER_VA_BASE + USER_REGION_SIZE - 0x8000;
    u64 argv_off = slen;
    for (u64 i = 0; i < argc; i++) {
        u64 ptr = sbuf_base + arg_off[i];
        for (u64 b = 0; b < 8; b++) sbuf[slen++] = (u8)(ptr >> (8 * b));
    }
    for (u64 b = 0; b < 8; b++) sbuf[slen++] = 0;
    u64 envp_off = slen;
    for (u64 i = 0; i < envc; i++) {
        u64 ptr = sbuf_base + env_off[i];
        for (u64 b = 0; b < 8; b++) sbuf[slen++] = (u8)(ptr >> (8 * b));
    }
    for (u64 b = 0; b < 8; b++) sbuf[slen++] = 0;
    if (!user_write(slot, sbuf_base, sbuf, slen)) return (u64)-1;
    u64 argv_va = sbuf_base + argv_off;
    u64 envp_va = sbuf_base + envp_off;

    t->name = prog_name;
    t->caps = prog_caps;
    f->rax = 0; f->rbx = 0; f->rcx = 0; f->rdx = 0; f->rsi = 0; f->rdi = 0;
    f->rbp = 0; f->r8 = 0; f->r9 = 0; f->r10 = 0; f->r11 = 0;
    f->r12 = 0; f->r13 = 0; f->r14 = 0; f->r15 = 0;
    f->rip = entry;
    f->rsp = USER_VA_BASE + USER_REGION_SIZE - 16;
    f->rflags = 0x202;
    f->cs = 0x23;
    f->ss = 0x1B;
    f->rdi = argc;
    f->rsi = argv_va;
    f->rdx = envp_va;
    return 0;
}

static u64 syscall_dispatch(struct syscall_frame *f) {
    if ((f->cs & 3) != 3) return (u64)-1; /* syscalls are only accepted from ring 3 */
    struct thread *t = &threads[current_thread];
    switch (f->rax) {
    case 1: { /* write(fd, buf, len) */
        u64 fd = f->rdi;
        if (fd == 1 || fd == 2) {
            if ((t->caps & CAP_CONSOLE) == 0) return (u64)-1;
            if (f->rdx > 4096) return (u64)-1;
            if (!user_ptr_ok(f->rsi, f->rdx)) return (u64)-1;
            return bloodos_serial_write((const u8 *)f->rsi, f->rdx);
        }
        if (fd < 3 || fd >= FD_MAX) return (u64)-1;
        struct fdentry *e = &t->fds[fd];
        if (e->kind != 3 || e->hidx == (u64)-1) return (u64)-1;
        if (f->rdx > HFILE_DATA) return (u64)-1;
        if (!user_ptr_ok(f->rsi, f->rdx)) return (u64)-1;
        struct hfile *h = &hfiles[e->hidx];
        for (u64 j = 0; j < f->rdx; j++) h->data[j] = ((const u8 *)f->rsi)[j];
        h->data_len = f->rdx;
        e->data = (const char *)h->data;
        e->len = f->rdx;
        return f->rdx;
    }
    case 2: { /* exit(code) */
        t->exit_code = f->rdi & 0xFF;
        t->state = 2;
        free_user_mem(current_thread);
        sched_pick();
        for (;;) __asm__ volatile("hlt");
        return 0;
    }
    case 3: { /* ticks() */
        if ((t->caps & CAP_TICKS) == 0) return (u64)-1;
        return timer_ticks;
    }
    case 4: { /* read(fd, buf, len) */
        if (!user_ptr_ok(f->rsi, f->rdx)) return (u64)-1;
        u64 fd = f->rdi;
        if (fd == 0) {
            if ((t->caps & CAP_CONSOLE) == 0) return (u64)-1;
            u8 tmp[64];
            u64 n = 0;
            while (n < f->rdx && n < 64) {
                i64 c = bloodos_serial_getc();
                if (c < 0) break;
                tmp[n++] = (u8)c;
            }
            if (!user_write(current_thread, f->rsi, tmp, n)) return (u64)-1;
            return n;
        }
        if (fd >= FD_MAX) return (u64)-1;
        struct fdentry *e = &t->fds[fd];
        if (e->kind != 3) return (u64)-1;
        u64 avail = e->len - e->off;
        u64 n = f->rdx < avail ? f->rdx : avail;
        if (!user_write(current_thread, f->rsi, (const u8 *)e->data + e->off, n)) return (u64)-1;
        e->off += n;
        return n;
    }
    case 5: { /* open(path, path_len, flags); flags & 1 = O_CREAT */
        if ((t->caps & CAP_VFS) == 0) return (u64)-1;
        u64 plen = f->rsi;
        if (plen == 0 || plen > 23) return (u64)-1;
        if (!user_ptr_ok(f->rdi, plen)) return (u64)-1;
        const char *p = (const char *)f->rdi;
        u64 flags = f->rdx;
        u64 hidx = (u64)-1;
        for (u64 h = 0; h < hfile_count; h++) {
            if (!hfiles[h].used || hfiles[h].name_len != plen) continue;
            int match = 1;
            for (u64 j = 0; j < plen; j++)
                if ((u8)hfiles[h].name[j] != (u8)p[j]) { match = 0; break; }
            if (match) { hidx = h; break; }
        }
        const char *data = 0;
        u64 dlen = 0;
        const char *dname = 0;
        if (hidx != (u64)-1) {
            data = (const char *)hfiles[hidx].data;
            dlen = hfiles[hidx].data_len;
            dname = hfiles[hidx].name;
        } else {
            for (u64 k = 0; k < sizeof(kfiles) / sizeof(kfiles[0]); k++) {
                if (kfiles[k].name_len != plen) continue;
                int match = 1;
                for (u64 j = 0; j < plen; j++)
                    if (kfiles[k].name[j] != p[j]) { match = 0; break; }
                if (match) {
                    data = kfiles[k].data;
                    dlen = kfiles[k].len;
                    dname = kfiles[k].name;
                    break;
                }
            }
            if (data == 0) {
                if ((flags & 1) == 0) return (u64)-1;
                if (hfile_count >= HFILE_MAX) return (u64)-1;
                struct hfile *h = &hfiles[hfile_count];
                h->used = 1;
                h->name_len = plen;
                for (u64 j = 0; j < plen; j++) h->name[j] = p[j];
                h->data_len = 0;
                hidx = hfile_count;
                hfile_count++;
                data = (const char *)h->data;
                dlen = 0;
                dname = h->name;
            }
        }
        for (u64 fd = 3; fd < FD_MAX; fd++) {
            if (t->fds[fd].kind == 0) {
                t->fds[fd].kind = 3;
                t->fds[fd].data = data;
                t->fds[fd].len = dlen;
                t->fds[fd].off = 0;
                t->fds[fd].name = dname;
                t->fds[fd].hidx = hidx;
                return fd;
            }
        }
        return (u64)-1;
    }
    case 6: { /* close(fd) */
        u64 fd = f->rdi;
        if (fd < 3 || fd >= FD_MAX) return (u64)-1;
        if (t->fds[fd].kind != 3) return (u64)-1;
        t->fds[fd].kind = 0;
        return 0;
    }
    case 7: { /* fork(): clone the caller's address space into a new slot */
        if (t->kind != 1) return (u64)-1;
        u64 idx = pick_free_slot();
        if (idx == SLOT_MAX) return (u64)-1;
        free_user_mem(idx);
        u64 *pml4 = pt_alloc((int)idx);
        u64 *pdpt = pt_alloc((int)idx);
        u64 *pd = pt_alloc((int)idx);
        u64 *pt = pt_alloc((int)idx);
        if (!pml4 || !pdpt || !pd || !pt) {
            pt_free_slot((int)idx);
            return (u64)-1;
        }
        pml4[0] = (u64)pdpt | 0x7;
        pdpt[0] = (u64)pd_table | 0x3;
        pdpt[2] = (u64)fb_pd_table | 0x3;        /* MMIO windows stay mapped */
        pdpt[3] = (u64)(fb_pd_table + 512) | 0x3;
        pdpt[1] = (u64)pd | 0x7;
        pd[0] = (u64)pt | 0x7;
        /* copy-on-write: share every page, write-protect it in both processes */
        for (u64 i = 0; i < REGION_PAGES; i++) {
            u64 pte = t->upt[i];
            if ((pte & 1) == 0) {
                pt[i] = 0;
                continue;
            }
            u64 pa = pte & ~0xFFFULL;
            page_incref(pa);
            u64 cow_pte = (pte & ~0x2ULL) | PTE_COW;
            pt[i] = cow_pte;
            t->upt[i] = cow_pte;
        }
        load_cr3(t->cr3); /* flush the parent TLB so the write-protection applies */
        if (idx >= nthreads) nthreads = idx + 1;
        struct thread *ch = &threads[idx];
        mem_zero(ch, sizeof(*ch));
        ch->id = next_thread_id++;
        ch->state = 0;
        ch->name = t->name;
        ch->kind = 1;
        ch->cr3 = (u64)pml4;
        ch->upt = pt;
        ch->caps = t->caps;
        ch->parent = t->id;
        ch->kstack_top = (u64)&proc_kstack[idx][THREAD_STACK];
        for (u64 fd = 0; fd < FD_MAX; fd++) ch->fds[fd] = t->fds[fd];
        u64 *sp = (u64 *)ch->kstack_top;
        *--sp = f->ss;
        *--sp = f->rsp;
        *--sp = f->rflags;
        *--sp = f->cs;
        *--sp = f->rip;
        *--sp = (u64)bloodos_user_start_fork;
        *--sp = f->rbx;
        *--sp = f->rbp;
        *--sp = f->r12;
        *--sp = f->r13;
        *--sp = f->r14;
        *--sp = f->r15;
        ch->rsp = (u64)sp;
        return ch->id;
    }
    case 8: { /* exec(name, len, argv, envp): ELF from hosted VFS or a built-in blob */
        if (t->kind != 1) return (u64)-1;
        return do_exec(f, t);
    }
    case 9: { /* yield() */
        sched_pick();
        return 0;
    }
    case 10: { /* wait(pid, status_ptr): reap a child */
        if (t->kind != 1) return (u64)-1;
        u64 want = f->rdi;
        u64 status_va = f->rsi;
        if (status_va != 0 && !user_ptr_ok(status_va, 8)) return (u64)-1;
        for (u64 spins = 0; spins < 4000000; spins++) {
            for (u64 i = 1; i < nthreads; i++) {
                if (threads[i].kind != 1) continue;
                if (threads[i].state != 2) continue;
                if (threads[i].reaped) continue;
                if (threads[i].parent != t->id) continue;
                if (want != 0 && threads[i].id != want) continue;
                if (status_va != 0) {
                    u64 st = threads[i].exit_code;
                    u8 sb[8];
                    for (u64 b = 0; b < 8; b++) sb[b] = (u8)(st >> (8 * b));
                    if (!user_write(current_thread, status_va, sb, 8)) return (u64)-1;
                }
                threads[i].reaped = 1;
                return threads[i].id;
            }
            sched_pick();
        }
        return (u64)-1;
    }
    case 11: { /* readdir(index, buf, cap): next hosted VFS name */
        if ((t->caps & CAP_VFS) == 0) return (u64)-1;
        u64 want = f->rdi;
        u64 cap = f->rdx;
        if (cap == 0 || cap > 64) return (u64)-1;
        if (!user_ptr_ok(f->rsi, cap)) return (u64)-1;
        u64 count = 0;
        for (u64 h = 0; h < hfile_count; h++) {
            if (!hfiles[h].used) continue;
            if (count == want) {
                u64 n = hfiles[h].name_len;
                if (n > cap) n = cap;
                if (!user_write(current_thread, f->rsi, (const u8 *)hfiles[h].name, n)) return (u64)-1;
                return n;
            }
            count++;
        }
        return 0;
    }
    case 12: { /* unlink(path, len) */
        if ((t->caps & CAP_VFS) == 0) return (u64)-1;
        u64 plen = f->rsi;
        if (plen == 0 || plen > 23) return (u64)-1;
        if (!user_ptr_ok(f->rdi, plen)) return (u64)-1;
        const char *p = (const char *)f->rdi;
        for (u64 h = 0; h < hfile_count; h++) {
            if (!hfiles[h].used || hfiles[h].name_len != plen) continue;
            int match = 1;
            for (u64 j = 0; j < plen; j++)
                if ((u8)hfiles[h].name[j] != (u8)p[j]) { match = 0; break; }
            if (match) { hfiles[h].used = 0; return 0; }
        }
        return (u64)-1;
    }
    default:
        return (u64)-1;
    }
}

u64 bloodos_spawn_worker(void) {
    __asm__ volatile("cli");
    u64 idx = SLOT_MAX;
    for (u64 i = 1; i < SLOT_MAX; i++) {
        if (i >= nthreads) { idx = i; break; }
        if (threads[i].state == 2) { idx = i; break; }
    }
    if (idx == SLOT_MAX) {
        __asm__ volatile("sti");
        return 0;
    }
    if (idx >= nthreads) nthreads = idx + 1;
    struct thread *t = &threads[idx];
    mem_zero(t, sizeof(*t));
    t->id = next_thread_id++;
    t->state = 0;
    t->name = "worker";
    t->kind = 0;
    t->cr3 = kernel_cr3;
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

/* A slot that another CPU is still executing must never be recycled: its page
 * tables and user pages are about to be handed to a new process. */
static int slot_running_anywhere(u64 idx) {
    for (u64 c = 0; c < MAX_CPUS; c++) {
        if (cpus[c].current == idx) return 1;
    }
    return 0;
}

u64 bloodos_spawn_user(u64 prog) {
    if (prog >= UBLOB_COUNT) return 0;
    __asm__ volatile("cli");
    u64 idx = SLOT_MAX;
    for (u64 i = 1; i < SLOT_MAX; i++) {
        if (i >= nthreads) { idx = i; break; }
        if (threads[i].state == 2 && !slot_running_anywhere(i)) { idx = i; break; }
    }
    if (idx == SLOT_MAX) {
        __asm__ volatile("sti");
        return 0;
    }
    /* let a CPU that is just switching away from this slot finish unwinding */
    for (u64 spin = 0; spin < 1000000u && slot_running_anywhere(idx); spin++) {
        __asm__ volatile("pause");
    }
    if (slot_running_anywhere(idx)) {
        __asm__ volatile("sti");
        return 0;
    }
    free_user_mem(idx);
    u64 *pml4 = pt_alloc((int)idx);
    u64 *pdpt = pt_alloc((int)idx);
    u64 *pd = pt_alloc((int)idx);
    u64 *pt = pt_alloc((int)idx);
    if (!pml4 || !pdpt || !pd || !pt) {
        pt_free_slot((int)idx);
        __asm__ volatile("sti");
        return 0;
    }
    pml4[0] = (u64)pdpt | 0x7;      /* user bit so the user region below is reachable */
    pdpt[0] = (u64)pd_table | 0x3;  /* kernel identity map: supervisor only */
    pdpt[2] = (u64)fb_pd_table | 0x3;        /* MMIO windows stay mapped */
    pdpt[3] = (u64)(fb_pd_table + 512) | 0x3;
    pdpt[1] = (u64)pd | 0x7;        /* user region at 1 GiB */
    pd[0] = (u64)pt | 0x7;          /* 512 x 4 KiB pages => 2 MiB */
    for (u64 i = 0; i < REGION_PAGES; i++) {
        u64 np = page_alloc();
        if (np == 0) {
            for (u64 k = 0; k < i; k++) page_unref(pt[k] & ~0xFFFULL);
            pt_free_slot((int)idx);
            __asm__ volatile("sti");
            return 0;
        }
        pt[i] = np | 0x7;
    }
    if (idx >= nthreads) nthreads = idx + 1;
    struct thread *t = &threads[idx];
    mem_zero(t, sizeof(*t));
    t->upt = pt;
    u64 blob_len = (u64)(ublobs[prog].end - ublobs[prog].start);
    if (!user_write(idx, USER_VA_BASE, ublobs[prog].start, blob_len)) {
        free_user_mem(idx);
        __asm__ volatile("sti");
        return 0;
    }
    t->id = next_thread_id++;
    t->state = 0;
    t->name = ublobs[prog].name;
    t->kind = 1;
    t->cr3 = (u64)pml4;
    t->caps = ublobs[prog].caps;
    t->kstack_top = (u64)&proc_kstack[idx][THREAD_STACK];
    t->fds[0].kind = 2; /* stdin */
    t->fds[1].kind = 1; /* stdout */
    t->fds[2].kind = 1; /* stderr */
    /* The initial frame lives below the top of the kernel stack: a ring-3
     * interrupt pushes its hardware frame and saved registers into the top
     * KSTACK_TOP_RESERVE bytes, so it can never overwrite a slot's first frame
     * while that slot is being recycled. */
    u64 *sp = (u64 *)(t->kstack_top - KSTACK_TOP_RESERVE);
    *--sp = 0x1B;                                  /* ss: user data (GDT index 3) */
    *--sp = USER_VA_BASE + USER_REGION_SIZE - 16;  /* user rsp */
    *--sp = 0x202;                                 /* rflags: IF=1, preemptible */
    *--sp = 0x23;                                  /* cs: user code (GDT index 4) */
    *--sp = USER_VA_BASE;                          /* user rip */
    *--sp = (u64)bloodos_user_start;               /* ret target after switch */
    *--sp = 0; /* rbx */
    *--sp = 0; /* rbp */
    *--sp = 0; /* r12 */
    *--sp = 0; /* r13 */
    *--sp = 0; /* r14 */
    *--sp = 0; /* r15 */
    t->rsp = (u64)sp;
    t->owner = spawn_owner; /* AP hand-off, set before interrupts come back on */
    __asm__ volatile("sti");
    return t->id;
}

u64 bloodos_wait_pid(u64 pid) {
    for (u64 spins = 0; spins < 2000000; spins++) {
        for (u64 i = 0; i < nthreads; i++) {
            if (threads[i].id == pid && threads[i].state == 2) return 1;
        }
        sched_pick();
    }
    return 0;
}

u64 bloodos_kill_thread(u64 idx) {
    __asm__ volatile("cli");
    if (idx >= nthreads || idx == current_thread || threads[idx].state == 2) {
        __asm__ volatile("sti");
        return 0;
    }
    threads[idx].state = 2;
    if (threads[idx].kind == 1) free_user_mem(idx);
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
u64 bloodos_thread_kind(u64 idx) { return idx < nthreads ? threads[idx].kind : 0; }
u64 bloodos_thread_caps(u64 idx) { return idx < nthreads ? threads[idx].caps : 0; }
u64 bloodos_thread_exit_code(u64 idx) { return idx < nthreads ? threads[idx].exit_code : 0; }

void bloodos_timer_isr(void) {
    timer_ticks++;
    cpu_ticks[0]++; /* the PIT only delivers timer IRQs to the BSP */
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
    idt_set_gate(0x81, isr_ipi);               /* SMP TLB-shootdown IPI */
    idt_set_gate(0x82, isr_apitimer);          /* per-CPU LAPIC timer on the APs */
    idt_set_gate(0x2E, isr_irq14);             /* primary IDE IRQ: ack and ignore */
    idt_set_gate(0x21, isr_kbd);               /* PS/2 keyboard IRQ1 */
    idt_set_gate(0x83, isr_nvme);              /* NVMe MSI-X completion */
    net_irq_enable();                          /* e1000 receive interrupt */
    struct idt_ptr idtr;
    idtr.limit = (u16)(sizeof(idt) - 1);
    idtr.base = (u64)&idt[0];
    idt_global = idtr;
    __asm__ volatile("lidt %0" : : "m"(idtr));
    pic_remap();
    pit_init();
    __asm__ volatile("sti");
}

/* Called from the boot stub after the long-mode transition. */
void bloodos_boot_init(u64 multiboot_info, u64 multiboot_magic) {
    serial_init();
    bloodos_serial_write((const u8 *)"[boot] long mode, serial online\n", 32);
    fb_boot(multiboot_info, multiboot_magic);
    fb_report();
    nvme_boot();
    xhci_kbd_boot();
    net_boot();
    wrmsr(0xC0000101, (u64)&cpus[0]); /* per-CPU GS before the first timer IRQ */
    timer_init();
    nvme_msix_enable();
    threads_init();
    user_init();
    syscall_msr_init();
    initrd_publish();
    smp_init();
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

/* Blood 0.0.30's std.os queries uname(2) for host_arch_raw/host_cpu. The kernel
 * is freestanding, so answer with the Linux x86-64 utsname shape it expects. */
int uname(void *buf) {
    char *p = (char *)buf;
    if (!p) return -1;
    mem_zero(p, 390);
    mem_copy(p + 0, "Linux", 5);
    mem_copy(p + 65, "bloodos", 7);
    mem_copy(p + 130, "0.0.30", 6);
    mem_copy(p + 195, "bloodOS", 7);
    mem_copy(p + 260, "x86_64", 6);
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
