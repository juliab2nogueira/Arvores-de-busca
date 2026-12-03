#ifndef CHAVE_H
#define CHAVE_H

#include <stdbool.h>
#include <stdio.h>

/* TAD CHAVE: valor de uma coluna usado como chave de indexação. */
typedef enum {
    CHAVE_INT = 0,
    CHAVE_DOUBLE = 1,
    CHAVE_BOOL = 2,
    CHAVE_STRING = 3
} ChaveTipo;

typedef struct {
    ChaveTipo tipo;
    union {
        long long i;   /* CHAVE_INT e CHAVE_BOOL (0/1) */
        double d;      /* CHAVE_DOUBLE */
        char *s;       /* CHAVE_STRING (alocada) */
    } v;
} CHAVE;

const char *chave_tipo_nome(ChaveTipo t);

/* Converte texto na chave do tipo dado. Retorna false se o texto não for um valor válido
   do tipo (ex.: campo numérico vazio). Strings são copiadas (liberar com chave_liberar). */
bool chave_de_texto(ChaveTipo tipo, const char *texto, CHAVE *out);

int chave_comparar(const CHAVE *a, const CHAVE *b);          /* <0, 0, >0 */
bool chave_copiar(CHAVE *dst, const CHAVE *src);             /* cópia profunda */
void chave_liberar(CHAVE *k);

bool chave_salvar(FILE *f, const CHAVE *k);
bool chave_carregar(FILE *f, ChaveTipo tipo, CHAVE *k);

#endif
