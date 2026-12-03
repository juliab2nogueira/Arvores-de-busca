#ifndef ARVORE_H
#define ARVORE_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include "chave.h"
#include "offsets.h"
#include "arv_stats.h"

/* Interface única sobre os três TADs (abb, avl, rubro_negra). Cada árvore é um TAD independente
   (abb.c, avl.c, rubro_negra.c) com as mesmas operações; este módulo só despacha pelo tipo. */
typedef enum { ARV_ABB = 0, ARV_AVL = 1, ARV_RUBRO_NEGRA = 2 } ArvTipo;

typedef struct arvore ARVORE;

bool arvore_tipo_de_nome(const char *nome, ArvTipo *tipo);   /* "abb" | "avl" | "rubro_negra" */
const char *arvore_nome(ArvTipo tipo);

ARVORE *arvore_criar(ArvTipo tipo);
void arvore_apagar(ARVORE **a);
int arvore_inserir(ARVORE *a, const CHAVE *k, off_t offset);
const OFFSETS *arvore_buscar(ARVORE *a, const CHAVE *k);
long arvore_num_chaves(const ARVORE *a);
int arvore_altura(const ARVORE *a);          /* em arestas; vazia = -1 */
ARV_STATS arvore_stats(const ARVORE *a);
bool arvore_salvar(const ARVORE *a, FILE *f);
ARVORE *arvore_carregar(ArvTipo tipo, ChaveTipo tipo_chave, FILE *f, uint64_t n_nos);

#endif
