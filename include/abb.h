#ifndef ABB_H
#define ABB_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "chave.h"
#include "offsets.h"
#include "arv_stats.h"

/* TAD ABB: árvore binária de busca sem balanceamento. Um nó por chave distinta,
   com a coleção de offsets dos registros que têm essa chave.
   Altura: número de arestas do maior caminho raiz->folha (árvore vazia = -1). */
typedef struct abb ABB;

ABB *abb_criar(void);
void abb_apagar(ABB **a);
int abb_inserir(ABB *a, const CHAVE *k, off_t offset);      /* 0 = ok, -1 = erro de memória */
const OFFSETS *abb_buscar(ABB *a, const CHAVE *k);           /* NULL se não existe */
long abb_num_chaves(const ABB *a);
int abb_altura(const ABB *a);
ARV_STATS abb_stats(const ABB *a);
bool abb_salvar(const ABB *a, FILE *f);                      /* nós em pré-ordem + flags de filhos */
ABB *abb_carregar(FILE *f, ChaveTipo tipo, uint64_t n_nos);

#endif
