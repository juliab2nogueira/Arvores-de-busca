#ifndef ARVORE_INDICE_H
#define ARVORE_INDICE_H

#include "indice_item.h"
#include <stdbool.h>

typedef enum {
    TIPO_ABB,
    TIPO_AVL,
    TIPO_RUBRO_NEGRA
} TipoArvore;

typedef struct arvore_indice_ ARVORE_INDICE;

ARVORE_INDICE *arvore_criar(TipoArvore tipo_arv, TipoChave tipo_chave, const char *coluna);
void arvore_apagar(ARVORE_INDICE **arv);

bool arvore_inserir(ARVORE_INDICE *arv, ValorChave chave, long offset);
const long *arvore_buscar(ARVORE_INDICE *arv, ValorChave chave, int *qtd_offsets);

TipoArvore arvore_get_tipo(const ARVORE_INDICE *arv);
TipoChave arvore_get_tipo_chave(const ARVORE_INDICE *arv);
const char *arvore_get_coluna(const ARVORE_INDICE *arv);
int arvore_tamanho(const ARVORE_INDICE *arv);
int arvore_altura(const ARVORE_INDICE *arv);
MetricasArvore arvore_get_metricas(const ARVORE_INDICE *arv);

/* Persistência com metadados de validação do dataset */
bool arvore_salvar_arquivo(const ARVORE_INDICE *arv, const char *caminho_idx, long tamanho_dataset);
ARVORE_INDICE *arvore_carregar_arquivo(const char *caminho_idx, long tamanho_dataset_atual);

#endif