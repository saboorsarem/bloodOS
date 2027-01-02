/* In-tree UEFI loader for bloodOS.
 *
 * Built as a PE32+ EFI application (clang --target=x86_64-unknown-windows plus
 * lld, /subsystem:efi_application) and placed on the ESP as
 * /EFI/BOOT/BOOTX64.EFI. It reads /EFI/BOOT/KERNEL.ELF from the same volume,
 * copies its PT_LOAD segments to their linked physical addresses, builds a
 * minimal multiboot info block, exits boot services and drops to 32-bit
 * protected mode with paging off to enter the kernel's multiboot entry point
 * (companion file jump.S). */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef u64 EFI_STATUS;
typedef void *EFI_HANDLE;

#define EFI_SUCCESS 0

struct efi_table_header {
    u64 signature;
    u32 revision;
    u32 header_size;
    u32 crc32;
    u32 reserved;
};

struct efi_simple_text_output;
typedef EFI_STATUS (*efi_text_string)(struct efi_simple_text_output *self, u16 *string);

struct efi_simple_text_output {
    void *reset;
    efi_text_string output_string;
};

struct efi_guid {
    u32 d1;
    u16 d2;
    u16 d3;
    u8 d4[8];
};

struct efi_boot_services {
    struct efi_table_header hdr;
    void *raise_tpl;
    void *restore_tpl;
    EFI_STATUS (*allocate_pages)(u32 type, u32 memory_type, u64 pages, u64 *memory);
    void *free_pages;
    EFI_STATUS (*get_memory_map)(u64 *map_size, void *map, u64 *map_key, u64 *desc_size, u32 *desc_version);
    void *allocate_pool;
    void *free_pool;
    void *create_event;
    void *set_timer;
    void *wait_for_event;
    void *signal_event;
    void *close_event;
    void *check_event;
    void *install_protocol_interface;
    void *reinstall_protocol_interface;
    void *uninstall_protocol_interface;
    EFI_STATUS (*handle_protocol)(EFI_HANDLE handle, struct efi_guid *protocol, void **interface);
    void *reserved;
    void *register_protocol_notify;
    void *locate_handle;
    void *locate_device_path;
    void *install_configuration_table;
    void *load_image;
    void *start_image;
    void *exit;
    void *unload_image;
    EFI_STATUS (*exit_boot_services)(EFI_HANDLE image, u64 map_key);
};

struct efi_system_table {
    struct efi_table_header hdr;
    u16 *firmware_vendor;
    u32 firmware_revision;
    EFI_HANDLE console_in_handle;
    void *con_in;
    EFI_HANDLE console_out_handle;
    struct efi_simple_text_output *con_out;
    EFI_HANDLE standard_error_handle;
    struct efi_simple_text_output *std_err;
    void *runtime_services;
    struct efi_boot_services *boot_services;
    u64 number_of_table_entries;
    void *configuration_table;
};

struct efi_loaded_image {
    u32 revision;
    u32 pad;
    EFI_HANDLE parent_handle;
    struct efi_system_table *system_table;
    EFI_HANDLE device_handle;
    void *file_path;
};

struct efi_file;
struct efi_file {
    u64 revision;
    EFI_STATUS (*open)(struct efi_file *self, struct efi_file **new_handle, u16 *name, u64 mode, u64 attrs);
    EFI_STATUS (*close)(struct efi_file *self);
    void *delete_file;
    EFI_STATUS (*read)(struct efi_file *self, u64 *size, void *buffer);
    void *write;
    void *get_position;
    void *set_position;
    void *get_info;
    void *set_info;
    void *flush;
};

struct efi_simple_file_system {
    u64 revision;
    EFI_STATUS (*open_volume)(struct efi_simple_file_system *self, struct efi_file **root);
};

/* A volatile table of function pointers keeps a real .reloc directory in the
 * image: OVMF will not run a PE image that has none. */
static EFI_STATUS (*volatile console_sink)(struct efi_simple_text_output *, u16 *);

static EFI_STATUS print_line(struct efi_simple_text_output *out, u16 *text) {
    return console_sink(out, text);
}

static EFI_STATUS (*volatile printer_table[])(struct efi_simple_text_output *, u16 *) __attribute__((used)) = { print_line };

static struct efi_guid loaded_image_guid = { 0x5B1B31A1u, 0x9562, 0x11d2,
                                             { 0x8E, 0x3F, 0x00, 0xA0, 0xC9, 0x69, 0x72, 0x3B } };
static struct efi_guid simple_fs_guid = { 0x964e5b22u, 0x6459, 0x11d2,
                                          { 0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b } };

static struct efi_simple_text_output *con_out;

static void say(u16 *text) {
    if (con_out != 0) con_out->output_string(con_out, text);
}

static void halt(void) {
    for (;;) __asm__ volatile("hlt");
}

static void say_fail(u32 code) {
    u16 buf[40];
    const char *src = "bloodOS EFI loader failed: X\r\n";
    int i = 0;
    for (; src[i] != 0 && i < 38; i++) buf[i] = (u16)(unsigned char)src[i];
    buf[i] = 0;
    buf[i - 3] = (u16)('0' + (int)(code % 10));
    say(buf);
}

/* The image is read into static storage: 2 MiB is enough for the kernel ELF. */
static u8 elf_image[2 * 1024 * 1024];

/* multiboot info handed to the kernel (zeroed: no framebuffer info, so the
 * kernel falls back to programming Bochs VBE itself) */
static u64 multiboot_info[32] __attribute__((aligned(16)));

extern void efi_jump_to_kernel(u64 entry, u64 mbi, u64 magic) __attribute__((noreturn));

static int load_kernel_file(struct efi_boot_services *bs, EFI_HANDLE image) {
    struct efi_loaded_image *li = 0;
    if (bs->handle_protocol(image, &loaded_image_guid, (void **)&li) != EFI_SUCCESS || li == 0) return 1;
    struct efi_simple_file_system *fs = 0;
    if (bs->handle_protocol(li->device_handle, &simple_fs_guid, (void **)&fs) != EFI_SUCCESS || fs == 0) return 2;
    struct efi_file *root = 0;
    if (fs->open_volume(fs, &root) != EFI_SUCCESS || root == 0) return 3;
    static u16 path[] = u"\\EFI\\BOOT\\KERNEL.ELF";
    struct efi_file *file = 0;
    if (root->open(root, &file, path, 1, 0) != EFI_SUCCESS || file == 0) return 4;
    u64 got = sizeof(elf_image);
    if (file->read(file, &got, elf_image) != EFI_SUCCESS) return 5;
    file->close(file);
    return got > 64 ? 0 : 6;
}

struct elf_seg {
    u64 paddr;
    u64 off;
    u64 filesz;
};
static struct elf_seg segs[16];
static int nsegs = 0;
static u64 elf_entry = 0;

/* Parse the ELF program headers. Only the initialised bytes are copied: the
 * kernel zeroes its own .bss on entry (rep stosb over __bss_start..__bss_end),
 * which matters because that .bss is ~28 MB and does not fit in the
 * conventional-memory hole the firmware leaves below 8 MiB. */
static int elf_parse(void) {
    if (elf_image[0] != 0x7f || elf_image[1] != 'E' || elf_image[2] != 'L' || elf_image[3] != 'F') return 0;
    elf_entry = *(u64 *)(elf_image + 24);
    u64 e_phoff = *(u64 *)(elf_image + 32);
    u16 e_phentsize = *(u16 *)(elf_image + 54);
    u16 e_phnum = *(u16 *)(elf_image + 56);
    nsegs = 0;
    for (u16 i = 0; i < e_phnum && nsegs < 16; i++) {
        u8 *ph = elf_image + e_phoff + (u64)i * e_phentsize;
        if (*(u32 *)ph != 1) continue;               /* PT_LOAD */
        segs[nsegs].off = *(u64 *)(ph + 8);
        segs[nsegs].paddr = *(u64 *)(ph + 24);
        segs[nsegs].filesz = *(u64 *)(ph + 32);
        nsegs++;
    }
    return nsegs > 0;
}

static void elf_copy(void) {
    for (int i = 0; i < nsegs; i++) {
        u8 *dst = (u8 *)segs[i].paddr;
        for (u64 k = 0; k < segs[i].filesz; k++) dst[k] = elf_image[segs[i].off + k];
    }
}

EFI_STATUS efi_main(EFI_HANDLE image_handle, struct efi_system_table *system_table) {
    if (system_table == 0 || system_table->con_out == 0) return 1;
    con_out = system_table->con_out;
    console_sink = printer_table[0] != 0 ? con_out->output_string : 0;
    static u16 msg_boot[] = u"bloodOS EFI loader starting\r\n";
    static u16 msg_elf[] = u"bloodOS EFI loader loaded the kernel ELF\r\n";
    static u16 msg_go[] = u"bloodOS EFI loader jumping to the kernel\r\n";
    say(msg_boot);
    struct efi_boot_services *bs = system_table->boot_services;
    int rc = load_kernel_file(bs, image_handle);
    if (rc != 0) {
        say_fail((u32)rc);
        halt();
    }
    if (!elf_parse()) {
        say_fail(8);
        halt();
    }
    /* the segments go to the addresses they were linked at (1 MiB upward),
     * which the firmware leaves free; the kernel's own .bss is zeroed by the
     * kernel stub after it has taken over */
    elf_copy();
    say(msg_elf);
    /* everything that talks to the firmware has to happen before the exit */
    say(msg_go);
    /* leave boot services with a fresh memory map key */
    u64 map_size = 0, map_key = 0, desc_size = 0;
    u32 desc_version = 0;
    static u8 map_buffer[16384];
    for (int tries = 0; tries < 4; tries++) {
        map_size = sizeof(map_buffer);
        if (bs->get_memory_map(&map_size, map_buffer, &map_key, &desc_size, &desc_version) != EFI_SUCCESS) continue;
        if (bs->exit_boot_services(image_handle, map_key) == EFI_SUCCESS) break;
    }
    efi_jump_to_kernel(elf_entry, (u64)multiboot_info, 0x2BADB002ULL);
}
