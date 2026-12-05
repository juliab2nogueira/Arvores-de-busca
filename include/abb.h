#ifndef ABB_H
#define ABB_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "chave.h"
#include "offsets.h"
#include "arv_stats.h"

//ABB = Árvore Binária de Busca (não balanceada) - Altura número de arestas do maior caminho raiz->folha (árvore vazia = -1)
typedef struct abb ABB;

ABB *abb_criar(void);
void abb_apagar(ABB **a);
int abb_inserir(ABB *a, const CHAVE *k, off_t offset);
const OFFSETS *abb_buscar(ABB *a, const CHAVE *k);
long abb_num_chaves(const ABB *a);
int abb_altura(const ABB *a);
ARV_STATS abb_stats(const ABB *a);
bool abb_salvar(const ABB *a, FILE *f);
ABB *abb_carregar(FILE *f, ChaveTipo tipo, uint64_t n_nos);

#endif
