#include "../include/terminal.h"
#include <stdarg.h>
#include <stdint.h>
#include <stddef.h>

#define VGA_WIDTH   80
#define VGA_HEIGHT  25
#define VGA_MEMORY  ((uint16_t*)0xB8000)

static size_t   term_row;
static size_t   term_col;
static uint8_t  term_color;
static uint16_t *term_buf;

static inline uint8_t make_color(uint8_t fg, uint8_t bg) {
    return fg | (bg << 4);
}

static inline uint16_t make_entry(char c, uint8_t color) {
    return (uint16_t)c | ((uint16_t)color << 8);
}

void terminal_init(void) {
    term_row   = 0;
    term_col   = 0;
    term_color = make_color(COLOR_LIGHT_GREY, COLOR_BLACK);
    term_buf   = VGA_MEMORY;
    terminal_clear();
}

void terminal_clear(void) {
    uint16_t blank = make_entry(' ', term_color);
    for (size_t y = 0; y < VGA_HEIGHT; y++)
        for (size_t x = 0; x < VGA_WIDTH; x++)
            term_buf[y * VGA_WIDTH + x] = blank;
    term_row = 0;
    term_col = 0;
}

void terminal_setcolor(uint8_t fg, uint8_t bg) {
    term_color = make_color(fg, bg);
}

void terminal_scroll(void) {
    /* Move all rows up by one */
    for (size_t y = 1; y < VGA_HEIGHT; y++)
        for (size_t x = 0; x < VGA_WIDTH; x++)
            term_buf[(y-1) * VGA_WIDTH + x] = term_buf[y * VGA_WIDTH + x];

    /* Clear last row */
    uint16_t blank = make_entry(' ', term_color);
    for (size_t x = 0; x < VGA_WIDTH; x++)
        term_buf[(VGA_HEIGHT-1) * VGA_WIDTH + x] = blank;

    term_row = VGA_HEIGHT - 1;
}

void terminal_putchar(char c) {
    if (c == '\n') {
        term_col = 0;
        if (++term_row == VGA_HEIGHT)
            terminal_scroll();
        return;
    }
    if (c == '\r') {
        term_col = 0;
        return;
    }
    if (c == '\b') {
        if (term_col > 0) {
            term_col--;
            term_buf[term_row * VGA_WIDTH + term_col] = make_entry(' ', term_color);
        }
        return;
    }
    if (c == '\t') {
        /* Tab = move to next 8-boundary */
        term_col = (term_col + 8) & ~7;
        if (term_col >= VGA_WIDTH) {
            term_col = 0;
            if (++term_row == VGA_HEIGHT)
                terminal_scroll();
        }
        return;
    }

    term_buf[term_row * VGA_WIDTH + term_col] = make_entry(c, term_color);
    if (++term_col == VGA_WIDTH) {
        term_col = 0;
        if (++term_row == VGA_HEIGHT)
            terminal_scroll();
    }
}

void terminal_write(const char *str) {
    while (*str)
        terminal_putchar(*str++);
}

void terminal_writeline(const char *str) {
    terminal_write(str);
    terminal_putchar('\n');
}

void terminal_write_color(const char *str, uint8_t fg, uint8_t bg) {
    uint8_t saved = term_color;
    terminal_setcolor(fg, bg);
    terminal_write(str);
    term_color = saved;
}

int terminal_get_row(void) { return (int)term_row; }
int terminal_get_col(void) { return (int)term_col; }

/* ---- kprintf lite ---- */
static void print_uint(unsigned long long n, int base, int pad, char padchar) {
    static const char digits[] = "0123456789abcdef";
    char buf[32];
    int  i = 0;
    if (n == 0) buf[i++] = '0';
    while (n > 0) { buf[i++] = digits[n % base]; n /= base; }
    /* padding */
    while (i < pad) buf[i++] = padchar;
    for (int j = i - 1; j >= 0; j--)
        terminal_putchar(buf[j]);
}

static void print_int(long long n) {
    if (n < 0) { terminal_putchar('-'); n = -n; }
    print_uint((unsigned long long)n, 10, 0, ' ');
}

void kprintf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    for (const char *p = fmt; *p; p++) {
        if (*p != '%') { terminal_putchar(*p); continue; }
        p++;
        int pad = 0; char padchar = ' ';
        if (*p == '0') { padchar = '0'; p++; }
        while (*p >= '0' && *p <= '9') { pad = pad * 10 + (*p - '0'); p++; }
        switch (*p) {
            case 'd': print_int(va_arg(ap, int));            break;
            case 'u': print_uint(va_arg(ap, unsigned), 10, pad, padchar); break;
            case 'x': print_uint(va_arg(ap, unsigned), 16, pad, padchar); break;
            case 'X': print_uint(va_arg(ap, unsigned), 16, pad, padchar); break;
            case 's': terminal_write(va_arg(ap, const char*)); break;
            case 'c': terminal_putchar((char)va_arg(ap, int)); break;
            case '%': terminal_putchar('%');                  break;
            default:  terminal_putchar('%'); terminal_putchar(*p); break;
        }
    }
    va_end(ap);
}
