#include "../include/keyboard.h"
#include <stdint.h>

/* PS/2 Keyboard I/O ports */
#define KBD_DATA_PORT   0x60
#define KBD_STATUS_PORT 0x64

/* Scancode set 1 -> ASCII map (US QWERTY) */
static const char scancode_map[128] = {
    0,    27,  '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=',
    '\b', '\t','q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']',
    '\n',  0,  'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';','\'','`',
    0,   '\\','z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/',  0,  '*',
    0,   ' ',  0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   '7', '8', '9', '-', '4', '5', '6', '+', '1', '2', '3', '0', '.',
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,    0,
};

static const char scancode_shift[128] = {
    0,    27,  '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+',
    '\b', '\t','Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}',
    '\n',  0,  'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0,    '|','Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?',  0,  '*',
    0,   ' ',  0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,   '7', '8', '9', '-', '4', '5', '6', '+', '1', '2', '3', '0', '.',
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,    0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,   0,
    0,    0,
};

static int shift_held = 0;
static int caps_lock  = 0;

static inline uint8_t inb(uint16_t port) {
    uint8_t val;
    __asm__ volatile ("inb %1, %0" : "=a"(val) : "Nd"(port));
    return val;
}

void keyboard_init(void) {
    /* Flush keyboard buffer */
    while (inb(KBD_STATUS_PORT) & 0x01)
        inb(KBD_DATA_PORT);
}

int keyboard_poll(char *out) {
    if (!(inb(KBD_STATUS_PORT) & 0x01))
        return 0;   /* no data */

    uint8_t sc = inb(KBD_DATA_PORT);

    /* Key release */
    if (sc & 0x80) {
        uint8_t rel = sc & 0x7F;
        if (rel == 0x2A || rel == 0x36) shift_held = 0;
        return 0;
    }

    /* Shift press */
    if (sc == 0x2A || sc == 0x36) { shift_held = 1; return 0; }
    /* Caps lock toggle */
    if (sc == 0x3A) { caps_lock ^= 1; return 0; }

    if (sc >= 128) return 0;

    char c;
    if (shift_held)
        c = scancode_shift[sc];
    else
        c = scancode_map[sc];

    if (c == 0) return 0;

    /* Apply caps lock to letters only */
    if (caps_lock && c >= 'a' && c <= 'z') c -= 32;
    if (caps_lock && c >= 'A' && c <= 'Z') c += 32;

    *out = c;
    return 1;
}

char keyboard_getchar(void) {
    char c;
    while (!keyboard_poll(&c));
    return c;
}
