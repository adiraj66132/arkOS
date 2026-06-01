/* ArkOS Kernel Linker Script */
/* Load at 1MB physical (standard for 32-bit kernels) */

ENTRY(_start)

SECTIONS {
    . = 0x100000;    /* 1 MiB */

    .multiboot ALIGN(4) : {
        *(.multiboot)
    }

    .text ALIGN(4096) : {
        *(.text)
    }

    .rodata ALIGN(4096) : {
        *(.rodata*)
    }

    .data ALIGN(4096) : {
        *(.data)
    }

    .bss ALIGN(4096) : {
        *(COMMON)
        *(.bss)
    }

    /* Discard debug info */
    /DISCARD/ : {
        *(.comment)
        *(.eh_frame)
        *(.note*)
    }
}
