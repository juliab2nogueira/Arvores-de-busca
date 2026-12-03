#ifndef ABB_H
#define ABB_H

#include "indice_item.h"
#include <stdbool.h>
#include <stdio.h>

typedef struct abb_ ABB;

ABB *abb_criar(TipoChave tipo);
void abb_apagar(ABB **t);

bool abb_inserir(ABB *t, ValorChave chave, long offset);
const long *abb_buscar(ABB *t, ValorChave chave, int *qtd_offsets);

int abb_tamanho(const ABB *t);
int abb_altura(const ABB *t);
MetricasArvore abb_get_metricas(const ABB *t);
void abb_resetar_metricas(ABB *t);

void abb_salvar_nos(const ABB *t, FILE *fp);
bool abb_carregar_nos(ABB *t, FILE *fp);

#endif