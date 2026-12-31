/* bloodOS userland link layout: everything loads inside the process user region
 * mapped at 0x40000000 (2 MiB) by the kernel. */
ENTRY(_start)

SECTIONS
{
    . = 0x40000000;

    .text :
    {
        *(.text*)
    }

    .rodata :
    {
        *(.rodata*)
    }

    .data :
    {
        *(.data*)
    }

    .bss :
    {
        *(.bss*)
        *(COMMON)
    }

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
        *(.debug*)
    }
}
