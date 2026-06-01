#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <stdint.h>

void keyboard_init(void);
char keyboard_getchar(void);       /* Blocking read */
int  keyboard_poll(char *out);     /* Non-blocking, returns 1 if key ready */

#endif
