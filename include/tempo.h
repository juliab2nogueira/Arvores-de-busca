#ifndef TEMPO_H
#define TEMPO_H

#include <time.h>

/* Relógio monotônico em milissegundos (exige _POSIX_C_SOURCE 200809L antes dos includes). */
static inline double agora_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

#endif
