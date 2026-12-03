#ifndef ESTRUTURA_H
#define ESTRUTURA_H

#include "indice_item.h"
#include <stdbool.h>
#include <stddef.h>

typedef struct estrutura ESTRUTURA;

/* Cria a árvore a partir do nome ("abb", "avl", "rubro_negra") */
ESTRUTURA *est_criar(const char *nome_arvore, TipoChave tipo_chave, const char *coluna);
void est_apagar(ESTRUTURA **e);

/* Operações principais de indexação e busca */
bool est_inserir(ESTRUTURA *e, ValorChave chave, long offset);
const long *est_buscar(ESTRUTURA *e, ValorChave chave, int *qtd_offsets);

/* Metadados e métricas exigidas pelo Projeto 2 */
const char *est_nome_tipo(const ESTRUTURA *e);
TipoChave est_tipo_chave(const ESTRUTURA *e);
const char *est_coluna(const ESTRUTURA *e);
int est_tamanho(const ESTRUTURA *e); /* DISTINCT_KEYS */
int est_altura(const ESTRUTURA *e);  /* TREE_HEIGHT */
MetricasArvore est_metricas(const ESTRUTURA *e);
void est_resetar_metricas(ESTRUTURA *e);

/* Persistência e carregamento fiel da árvore em disco */
bool est_salvar_indice(const ESTRUTURA *e, const char *caminho_idx, long tamanho_dataset);
ESTRUTURA *est_carregar_indice(const char *caminho_idx, long tamanho_dataset_atual);

#endif