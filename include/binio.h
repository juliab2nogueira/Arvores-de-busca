#ifndef BINIO_H
#define BINIO_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Leitura/escrita binária portável (little-endian explícito) usada na persistência dos índices.
   Todas as funções devolvem false em caso de erro de E/S ou dado inválido. */
bool bin_w_u8(FILE *f, unsigned v);
bool bin_w_u32(FILE *f, uint32_t v);
bool bin_w_u64(FILE *f, uint64_t v);
bool bin_w_dbl(FILE *f, double v);
bool bin_w_str(FILE *f, const char *s);

bool bin_r_u8(FILE *f, unsigned *v);
bool bin_r_u32(FILE *f, uint32_t *v);
bool bin_r_u64(FILE *f, uint64_t *v);
bool bin_r_dbl(FILE *f, double *v);
bool bin_r_str(FILE *f, char **s);   /* aloca; o chamador libera com free() */

#endif
