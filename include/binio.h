#ifndef BINIO_H
#define BINIO_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

//funções que gravam e leem números e textos no arquivo de índice
//gravam um valor no arquivo(escrita)
bool bin_w_u8(FILE *f, unsigned v);//int
bool bin_w_u32(FILE *f, uint32_t v);//int
bool bin_w_u64(FILE *f, uint64_t v);//int
bool bin_w_dbl(FILE *f, double v);//double
bool bin_w_str(FILE *f, const char *s);//string

//lê um valor do arquivo(leitura)
bool bin_r_u8(FILE *f, unsigned *v);//int
bool bin_r_u32(FILE *f, uint32_t *v);//int
bool bin_r_u64(FILE *f, uint64_t *v);//int
bool bin_r_dbl(FILE *f, double *v);//double
bool bin_r_str(FILE *f, char **s);//aloca memória para o texto lido, quem chamou precisa liberar

#endif
