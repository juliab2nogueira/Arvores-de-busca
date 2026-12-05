#ifndef AVL_H
#define AVL_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "chave.h"
#include "offsets.h"
#include "arv_stats.h"

//AVL arvore balanceada de busca balanceada pela altura 
typedef struct avl AVL;

AVL *avl_criar(void);
void avl_apagar(AVL **a);
int avl_inserir(AVL *a, const CHAVE *k, off_t offset);      /* 0 = ok, -1 = erro de memória */
const OFFSETS *avl_buscar(AVL *a, const CHAVE *k);
long avl_num_chaves(const AVL *a);
int avl_altura(const AVL *a);
ARV_STATS avl_stats(const AVL *a);
bool avl_salvar(const AVL *a, FILE *f);
AVL *avl_carregar(FILE *f, ChaveTipo tipo, uint64_t n_nos);

#endif
