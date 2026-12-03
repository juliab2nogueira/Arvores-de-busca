#ifndef INDICE_ITEM_H
#define INDICE_ITEM_H

#include <stdbool.h>
#include <stdio.h>

typedef enum {
    CHAVE_INT,
    CHAVE_DOUBLE,
    CHAVE_STRING
} TipoChave;

typedef union {
    int i;
    double d;
    char *s;
} ValorChave;

typedef struct registro_indice_ REGISTRO_INDICE;

typedef struct {
    long long comparacoes_insercao;
    long long comparacoes_busca;
    long long rotacoes;
    long long recoloracoes;
} MetricasArvore;

REGISTRO_INDICE *reg_criar(TipoChave tipo, ValorChave chave, long offset);
void reg_apagar(REGISTRO_INDICE **reg);
bool reg_adicionar_offset(REGISTRO_INDICE *reg, long offset);

int reg_comparar_chave(const REGISTRO_INDICE *reg, TipoChave tipo, ValorChave chave);
int reg_comparar_regs(const REGISTRO_INDICE *a, const REGISTRO_INDICE *b);

TipoChave reg_get_tipo(const REGISTRO_INDICE *reg);
ValorChave reg_get_chave(const REGISTRO_INDICE *reg);
const long *reg_get_offsets(const REGISTRO_INDICE *reg, int *qtd);

/* Auxiliares de serialização de chave/offsets */
void reg_salvar_dados(FILE *fp, const REGISTRO_INDICE *reg);
REGISTRO_INDICE *reg_carregar_dados(FILE *fp, TipoChave tipo);

#endif