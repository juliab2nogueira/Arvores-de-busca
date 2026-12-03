#ifndef RUBRO_NEGRA_H
#define RUBRO_NEGRA_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "chave.h"
#include "offsets.h"
#include "arv_stats.h"

/* TAD RUBRO_NEGRA: árvore rubro-negra (raiz preta, vermelho sem filho vermelho, mesma altura
   negra em todos os caminhos). Altura pública: arestas do maior caminho raiz->folha (vazia = -1). */
typedef struct rubro_negra RUBRO_NEGRA;

RUBRO_NEGRA *rb_criar(void);
void rb_apagar(RUBRO_NEGRA **a);
int rb_inserir(RUBRO_NEGRA *a, const CHAVE *k, off_t offset);   /* 0 = ok, -1 = erro de memória */
const OFFSETS *rb_buscar(RUBRO_NEGRA *a, const CHAVE *k);
long rb_num_chaves(const RUBRO_NEGRA *a);
int rb_altura(const RUBRO_NEGRA *a);
ARV_STATS rb_stats(const RUBRO_NEGRA *a);
bool rb_salvar(const RUBRO_NEGRA *a, FILE *f);
RUBRO_NEGRA *rb_carregar(FILE *f, ChaveTipo tipo, uint64_t n_nos);

#endif
