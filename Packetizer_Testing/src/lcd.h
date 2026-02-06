#ifndef LCD_H
#define LCD_H

#include <stdint.h>
#include <stdio.h>

/*
 * Fake LCD interface for desktop build
 * Redirects LCD output to stdout
 */

static inline void lcd_init(void) {
    // no-op
    printf("[LCD INIT]\n");
}

static inline void lcd_clear(void) {
    // no-op
    printf("[LCD CLEAR]\n");
}

static inline void lcd_printf(const char *fmt, ...) {
    // no-op
    printf("[LCD PRINTF] ");
}

static inline void lcd_putc(char c) {
    // no-op
    printf("[LCD PUTC] %c\n", c);
}

#endif
