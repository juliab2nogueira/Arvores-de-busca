#ifndef OFFSETS_H
#define OFFSETS_H

#include <stdbool.h>
#include <stdio.h>
#include <sys/types.h>

//lista de offsets de uma chave -- a posição (em bytes) onde começa cada registro que tem essa chave
typedef struct {
    off_t *v; //vetor com os offsets guardados
    size_t n; //quantos offsets já estão no vetor
    size_t cap; // quantos cabem no vetor antes de precisar aumentar
} OFFSETS;

// Deixa a lista vazia pronta para uso
void offsets_iniciar(OFFSETS *o);
// Acrescenta um offset ao final da lista
bool offsets_adicionar(OFFSETS *o, off_t off);
//libera a memória da lista
void offsets_liberar(OFFSETS *o);
//grava a lista no arquivo de índice
bool offsets_salvar(FILE *f, const OFFSETS *o);
//lê a lista do arquivo de índice
bool offsets_carregar(FILE *f, OFFSETS *o);

#endif