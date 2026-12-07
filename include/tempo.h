#ifndef TEMPO_H
#define TEMPO_H

#include <time.h>

//devolve o tempo atual em milissegundos
static inline double agora_ms(void) {
    struct timespec ts; // guarda o tempo em duas partes: segundos e nanossegundos
    clock_gettime(CLOCK_MONOTONIC, &ts); // lê o relógio que só avança, sem ser afetado por ajuste de hora
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6; // converte tudo para milissegundos
}

#endif