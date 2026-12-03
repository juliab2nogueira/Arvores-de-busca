#ifndef OFFSETS_H
#define OFFSETS_H

#include <stdbool.h>
#include <stdio.h>
#include <sys/types.h>

/* Coleção de offsets (posição em bytes do início do registro no arquivo de dados)
   associada a uma chave distinta. */
typedef struct {
    off_t *v;
    size_t n;
    size_t cap;
} OFFSETS;

void offsets_iniciar(OFFSETS *o);
bool offsets_adicionar(OFFSETS *o, off_t off);
void offsets_liberar(OFFSETS *o);
bool offsets_salvar(FILE *f, const OFFSETS *o);
bool offsets_carregar(FILE *f, OFFSETS *o);

#endif
