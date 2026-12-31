/* Kernel link layout: loaded at the 1 MiB multiboot convention. */
ENTRY(_start)

SECTIONS
{
    . = 1M;

    .boot :
    {
        *(.multiboot)
    }

    .text : ALIGN(4096)
    {
        *(.text*)
        *(.aptramp*)
    }

    .rodata : ALIGN(4096)
    {
        *(.rodata*)
    }

    .userblobs : ALIGN(4096)
    {
        __userblobs_start = .;
        *(.userblobs*)
        __userblobs_end = .;
    }

    .data : ALIGN(4096)
    {
        *(.data*)
    }

    .bss : ALIGN(4096)
    {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        __bss_end = .;
    }

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
        *(.debug*)
    }
}
