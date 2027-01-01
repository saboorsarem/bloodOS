/* Minimal in-tree UEFI loader for bloodOS.
 *
 * Built as a PE32+ EFI application (clang --target=x86_64-unknown-windows plus
 * lld-link /subsystem:efi_application) and meant to be placed on the ESP as
 * /EFI/BOOT/BOOTX64.EFI. It prints through the firmware's ConOut protocol and
 * then halts, so the OVMF boot path can be verified before the ELF loader is
 * built on top of it. */

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
typedef u64 EFI_STATUS;
typedef void *EFI_HANDLE;

struct efi_table_header {
    u64 signature;
    u32 revision;
    u32 header_size;
    u32 crc32;
    u32 reserved;
};

struct efi_simple_text_output;
typedef EFI_STATUS (*efi_text_string)(struct efi_simple_text_output *self, u16 *string);
typedef EFI_STATUS (*efi_text_clear)(struct efi_simple_text_output *self);

struct efi_simple_text_output {
    void *reset;
    efi_text_string output_string;
    void *test_string;
    void *query_mode;
    void *set_mode;
    void *set_attribute;
    efi_text_clear clear_screen;
    void *set_cursor_position;
    void *enable_cursor;
    void *mode;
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
    void *boot_services;
    u64 number_of_table_entries;
    void *configuration_table;
};

/* A volatile table of function pointers keeps a real .reloc directory in the
 * image: OVMF will not run a PE image that has none. */
static EFI_STATUS (*volatile console_sink)(struct efi_simple_text_output *, u16 *);

static EFI_STATUS print_line(struct efi_simple_text_output *out, u16 *text) {
    return console_sink(out, text);
}

static EFI_STATUS (*volatile printer_table[])(struct efi_simple_text_output *, u16 *) __attribute__((used)) = { print_line };

static u16 msg_boot[] = u"bloodOS EFI loader here\r\n";
static u16 msg_bye[] = u"bloodOS EFI loader returning\r\n";

EFI_STATUS efi_main(EFI_HANDLE image_handle, struct efi_system_table *system_table) {
    (void)image_handle;
    if (system_table == 0 || system_table->con_out == 0) return 1;
    console_sink = printer_table[0] != 0 ? system_table->con_out->output_string : 0;
    console_sink(system_table->con_out, msg_boot);
    console_sink(system_table->con_out, msg_bye);
    for (;;) __asm__ volatile("hlt");
}
