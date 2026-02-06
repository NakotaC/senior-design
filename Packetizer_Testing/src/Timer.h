#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

/*
 * Fake Timer interface for desktop build
 * Does NOTHING — exists only to satisfy compiler
 */

static inline void timer_init(void) {
    printf("[TIMER INIT]\n");
}

static inline void timer_waitMillis(uint32_t ms) {
    printf("[TIMER WAIT %u ms]\n", ms);
    (void)ms;
}

static inline void timer_waitMicros(uint32_t us) {
    // no-op
    printf("[TIMER WAIT %u us]\n", us);
    (void)us;
}

#endif
