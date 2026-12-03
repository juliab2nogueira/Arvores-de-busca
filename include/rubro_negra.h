#ifndef RUBRO_NEGRA_H
#define RUBRO_NEGRA_H

#include "indice_item.h"
#include <stdbool.h>
#include <stdio.h>

typedef struct rb_ RUBRO_NEGRA;

RUBRO_NEGRA *rb_criar(TipoChave tipo);
void rb_apagar(RUBRO_NEGRA **rb);

bool rb_inserir(RUBRO_NEGRA *rb, ValorChave chave, long offset);
const long *rb_buscar(RUBRO_NEGRA *rb, ValorChave chave, int *qtd_offsets);

int rb_tamanho(const RUBRO_NEGRA *rb);
int rb_altura(const RUBRO_NEGRA *rb);
MetricasArvore rb_get_metricas(const RUBRO_NEGRA *rb);
void rb_resetar_metricas(RUBRO_NEGRA *rb);

void rb_salvar_nos(const RUBRO_NEGRA *rb, FILE *fp);
bool rb_carregar_nos(RUBRO_NEGRA *rb, FILE *fp);

#endif