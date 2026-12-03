#ifndef AVL_H
#define AVL_H

#include "indice_item.h"
#include <stdbool.h>
#include <stdio.h>

typedef struct avl_ AVL;

AVL *avl_criar(TipoChave tipo);
void avl_apagar(AVL **avl);

bool avl_inserir(AVL *avl, ValorChave chave, long offset);
const long *avl_buscar(AVL *avl, ValorChave chave, int *qtd_offsets);

int avl_tamanho(const AVL *avl);
int avl_altura(const AVL *avl);
MetricasArvore avl_get_metricas(const AVL *avl);
void avl_resetar_metricas(AVL *avl);

void avl_salvar_nos(const AVL *avl, FILE *fp);
bool avl_carregar_nos(AVL *avl, FILE *fp);

#endif