#include "../include/terminal.h"
#include "../include/keyboard.h"
#include "../include/fs.h"
#include "../include/shell.h"
#include <stdint.h>
#include <stddef.h>

/* Multiboot magic */
#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002

void kernel_main(uint32_t magic, uint32_t mb_info_addr) {
    (void)mb_info_addr;

    /* 1. Init VGA terminal */
    terminal_init();
    terminal_clear();

    /* 2. Init keyboard */
    keyboard_init();

    /* 3. Init in-memory filesystem */
    fs_init();

    /* 4. Verify multiboot */
    if (magic != MULTIBOOT_BOOTLOADER_MAGIC) {
        terminal_setcolor(COLOR_LIGHT_RED, COLOR_BLACK);
        terminal_writeline("[WARN] Not loaded by a Multiboot bootloader!");
        terminal_setcolor(COLOR_LIGHT_GREY, COLOR_BLACK);
    }

    /* 5. Run the shell — never returns */
    shell_run();

    /* Should never reach here */
    __asm__ volatile ("cli; hlt");
}
